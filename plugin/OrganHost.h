// The organ around its Faust program: the keyboards, their split, the controllers and the programs.
// web/organ-engine.js is the same in JavaScript. No allocation after the constructor.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#define FAUSTFLOAT double
#include "../generated/organ_dsp.h"
#include "programs.h"

namespace fausttonewheel {

// What the Faust program says of a control. `zone` is null for those of the host.
struct Control {
    std::string part, name, unit;                        // the group of the setup that it is in, or ""; its label
    double first = 0, lowest = 0, highest = 1, step = 1;
    std::vector<std::pair<std::string, double>> menu;
    FAUSTFLOAT *zone = nullptr;
};

struct Reader final : UI {
    std::vector<Control> controls;
    std::map<std::string, FAUSTFLOAT *> others;          // the keys and the bargraphs, by their label
    void openTabBox(const char *n) override { groups.push_back(n); }
    void openHorizontalBox(const char *n) override { groups.push_back(n); }
    void openVerticalBox(const char *n) override { groups.push_back(n); }
    void closeBox() override { groups.pop_back(); }
    void addButton(const char *n, FAUSTFLOAT *z) override { others[n] = z; }
    void addCheckButton(const char *n, FAUSTFLOAT *z) override { add(n, z, 0, 0, 1, 1); }
    void addVerticalSlider(const char *n, FAUSTFLOAT *z, FAUSTFLOAT a, FAUSTFLOAT b, FAUSTFLOAT c, FAUSTFLOAT d) override { add(n, z, a, b, c, d); }
    void addHorizontalSlider(const char *n, FAUSTFLOAT *z, FAUSTFLOAT a, FAUSTFLOAT b, FAUSTFLOAT c, FAUSTFLOAT d) override { add(n, z, a, b, c, d); }
    void addNumEntry(const char *n, FAUSTFLOAT *z, FAUSTFLOAT a, FAUSTFLOAT b, FAUSTFLOAT c, FAUSTFLOAT d) override { add(n, z, a, b, c, d); }
    void addHorizontalBargraph(const char *n, FAUSTFLOAT *z, FAUSTFLOAT, FAUSTFLOAT) override { others[n] = z; }
    void addVerticalBargraph(const char *n, FAUSTFLOAT *z, FAUSTFLOAT, FAUSTFLOAT) override { others[n] = z; }
    void addSoundfile(const char *, const char *, Soundfile **) override {}
    void declare(FAUSTFLOAT *z, const char *key, const char *value) override {
        if (!std::strcmp(key, "unit")) units[z] = value;
        if (!std::strcmp(key, "style")) styles[z] = value;
    }

private:
    std::vector<std::string> groups;
    std::map<FAUSTFLOAT *, std::string> units, styles;
    void add(const char *name, FAUSTFLOAT *zone, double first, double lowest, double highest, double step) {
        Control c;
        for (std::size_t i = 0; i + 1 < groups.size(); ++i) if (groups[i] == "Setup") c.part = groups[i + 1];
        c.name = name; c.unit = units[zone]; c.first = first; c.lowest = lowest; c.highest = highest; c.step = step; c.zone = zone;
        // menu{'Slow':0;'Fast':1}
        const std::string &style = styles[zone];
        for (std::size_t a = style.find('\''); a != std::string::npos; a = style.find('\'', a)) {
            const std::size_t b = style.find('\'', a + 1);
            c.menu.push_back({style.substr(a + 1, b - a - 1), std::atof(style.c_str() + b + 2)});
            a = b + 1;
        }
        controls.push_back(std::move(c));
    }
};

class Organ {
public:
    static constexpr int manuals = 3, keys = 154, notes = 128;
    static constexpr int count[manuals] = {61, 61, 32}, lowest[manuals] = {36, 36, 24}, first[manuals] = {0, 61, 122};

    Organ() : program(std::make_unique<organ_dsp>()) {
        Reader reader;
        program->buildUserInterface(&reader);
        controls = std::move(reader.controls);
        const auto host = [this](const char *name, const char *unit, double a, double b, double step) {
            Control c;
            c.name = name; c.unit = unit; c.lowest = a; c.highest = b; c.step = step;
            controls.push_back(std::move(c));
        };
        host("Split", "", 0, 3, 1);
        controls.back().menu = {{"None", 0}, {"Lower - Upper", 1}, {"Pedals - Lower - Upper", 2}, {"Pedals - Upper", 3}};
        host("Transpose", "", -24, 24, 1);
        host("Volume", "dB", -24, 12, .1);
        for (std::size_t i = 0; i < controls.size(); ++i) places[controls[i].name] = int(i);
        for (int m = 0; m < manuals; ++m) for (int k = 0; k < count[m]; ++k) buttons[std::size_t(first[m] + k)] = reader.others.at("ulp"[m] + std::to_string(k));
        angles = {reader.others.at("Horn Angle"), reader.others.at("Drum Angle")};
        split = place("Split"); transpose = place("Transpose"); volume = place("Volume"); horn = place("Horn"); drum = place("Drum");
        swell = place("Swell"); reverb = place("Reverb"); overdrive = place("Overdrive"); character = place("Character");
        percussion = place("Percussion"); soft = place("Soft"); fast = place("Fast"); second = place("Second");
        vibrato = place("Vibrato"); vibratoUpper = place("Vibrato Upper"); vibratoLower = place("Vibrato Lower");
        bars = {place("Upper 1"), place("Lower 1"), place("Pedal 1")};
        for (const auto &p : programs) {
            auto &list = changes.emplace_back();
            for (const auto &[name, value] : p.changes) list.push_back({place(name), value});
        }
        values.resize(controls.size());
        moved.assign(controls.size(), false);
        prepare(48000);
    }
    int place(const std::string &name) const { return places.at(name); }

    // Not from the audio thread. The controls come back to their first place, and all the keys go up.
    void prepare(double rate) {
        program->init(int(rate));
        for (std::size_t i = 0; i < controls.size(); ++i) values[i] = controls[i].first;
        pressed.fill(0);
        for (auto &h : held) h.fill(-1);
        gain = 1;
    }
    double value(int control) const { return values[std::size_t(control)]; }
    void set(int control, double x) {
        values[std::size_t(control)] = x;
        if (auto *zone = controls[std::size_t(control)].zone) *zone = x;
    }
    // The same, from a controller or a program: the host and the interface have to follow (`moved`).
    void change(int control, double x) { set(control, x); moved[std::size_t(control)] = true; }

    // The key of a note, 0 to 153, or -1. channel: 0 for the upper manual, 1 for the lower one, 2 for the pedals
    int key(int channel, int note) const {
        // What the keyboard of the upper manual plays: under the first note the pedals, an octave lower, then under the
        // second one the lower manual. Not split, or upper and lower, or the three of them, or upper and pedals.
        static constexpr int splits[4][2] = {{0, 0}, {0, 58}, {48, 66}, {54, 54}};
        const auto &s = splits[std::clamp(int(value(split)), 0, 3)];
        const bool other = channel == 0 && note < std::max(s[0], s[1]);
        const int manual = other ? (note < s[0] ? 2 : 1) : channel, k = note - (other && manual == 2 ? 12 : 0) + int(value(transpose)) - lowest[manual];
        return k >= 0 && k < count[manual] ? first[manual] + k : -1;
    }
    void noteOn(int channel, int note, int velocity = 100) {
        if (velocity <= 0) { noteOff(channel, note); return; }
        if (channel >= manuals || held[std::size_t(channel)][std::size_t(note)] >= 0) return;
        const int k = key(channel, note);
        if (k < 0) return;
        held[std::size_t(channel)][std::size_t(note)] = k;
        if (++pressed[std::size_t(k)] == 1) *buttons[std::size_t(k)] = 1;
    }
    void noteOff(int channel, int note) {
        if (channel >= manuals) return;
        const int k = std::exchange(held[std::size_t(channel)][std::size_t(note)], -1);
        if (k >= 0 && --pressed[std::size_t(k)] == 0) *buttons[std::size_t(k)] = 0;
    }
    void allOff() { for (int c = 0; c < manuals; ++c) for (int n = 0; n < notes; ++n) noteOff(c, n); }
    bool down(int channel, int note) const { return held[std::size_t(channel)][std::size_t(note)] >= 0; }

    // One of the programs, from 1 to 110: it changes some controls, and leaves the others where they are.
    void select(int p) { each(p, random, [this](int control, double x) { change(control, x); }); }
    template <class Change> void each(int p, unsigned &seed, Change &&to) const {
        if (p < 1 || p > int(changes.size())) return;
        for (const auto &[control, x] : changes[std::size_t(p - 1)]) {
            if (x < 0) seed = unsigned(seed * 48271ull % 2147483647ull);
            to(control, x < 0 ? double(seed % 9) : x);
        }
    }

    // The controllers of the original. The drawbars are out at 0, as the ones of most keyboards send them.
    void controller(int channel, int cc, int x) {
        if (channel >= manuals) return;
        const double on = x > 63;
        const auto rotors = [this](double speed) { change(horn, speed); change(drum, speed); };
        if (cc >= 70 && cc <= 78) { change(bars[std::size_t(channel)] + cc - 70, std::round((127 - x) * 8 / 127.)); return; }
        switch (cc) {
        case 7: case 11: change(swell, x / 127.); return;
        case 1: rotors(x < 43 ? 1 : x < 86 ? 0 : 2); return;
        case 64: if (x > 63) rotors(value(horn) == 1 ? 2 : 1); return;
        case 65: change(overdrive, on); return;
        case 66: if (channel > 0) change(percussion, on); return;
        case 120: case 123: allOff(); return;
        default: break;
        }
        if (channel > 0) return;
        switch (cc) {
        case 80: change(percussion, on); break;
        case 81: change(soft, on); break;
        case 82: change(fast, on); break;
        case 83: change(second, on); break;
        case 92: change(vibrato, x / 23); break;
        case 31: change(vibratoUpper, on); break;
        case 30: change(vibratoLower, on); break;
        case 95: change(vibratoUpper, x >> 6); change(vibratoLower, x >> 5 & 1); break;
        case 91: change(reverb, x / 127.); break;
        case 93: change(character, x); break;
        default: break;
        }
    }
    void midi(int status, int a, int b) {
        const int channel = status & 15;
        switch (status & 0xf0) {
        case 0x90: noteOn(channel, a, b); break;
        case 0x80: noteOff(channel, a); break;
        case 0xb0: controller(channel, a, b); break;
        case 0xc0: select(a + 1); break;
        default: break;
        }
    }

    template <class Sample> void render(Sample *left, Sample *right, int frames) {
        for (int done = 0; done < frames; done += block) {
            const int n = std::min(block, frames - done);
            FAUSTFLOAT *to[] = {made[0], made[1]};
            program->compute(n, nullptr, to);
            const double goal = std::pow(10., value(volume) / 20), step = (goal - gain) / n;
            for (int i = 0; i < n; ++i) {
                gain += step;
                left[done + i] = Sample(made[0][i] * gain);
                right[done + i] = Sample(made[1][i] * gain);
            }
            gain = goal;
        }
    }
    double turn(int rotor) const { return *angles[std::size_t(rotor)]; }    // of the horn, of the drum: from 0 to 1

    std::vector<Control> controls;
    std::vector<char> moved;                             // by change()

private:
    static constexpr int block = 256;
    std::unique_ptr<organ_dsp> program;
    std::map<std::string, int> places;
    std::vector<double> values;
    std::vector<std::vector<std::pair<int, double>>> changes;
    std::array<FAUSTFLOAT *, keys> buttons{};
    std::array<FAUSTFLOAT *, 2> angles{};
    std::array<int, keys> pressed{};                     // by how many notes
    std::array<std::array<int, notes>, manuals> held{};  // the key of each note that is down, or -1
    std::array<int, manuals> bars{};
    int split, transpose, volume, horn, drum, swell, reverb, overdrive, character, percussion, soft, fast, second, vibrato, vibratoUpper, vibratoLower;
    double made[2][block]{}, gain = 1;
    unsigned random = 1;
};

} // namespace fausttonewheel
