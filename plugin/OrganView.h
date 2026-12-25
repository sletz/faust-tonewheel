// The interface: the speaker from above, the drawbars, the knobs, the two manuals and the pedals. The same as the page
// (web/app.js). One control draws everything from the parameters, at each frame: it follows the host, MIDI and the programs.
#pragma once
#include "FaustTonewheel.h"
#include "IControls.h"

using namespace iplug;
using namespace igraphics;

namespace look {
const IColor night{255, 23, 18, 14}, wood{255, 43, 30, 21}, well{255, 29, 21, 16}, edge{255, 81, 59, 41}, brass{255, 200, 165, 102}, paper{255, 243, 234, 217},
    glow{255, 227, 155, 46}, quiet{255, 171, 150, 124}, ink{255, 27, 22, 19}, pressed{255, 242, 198, 121}, pressedBlack{255, 184, 121, 29}, felt{255, 106, 42, 34},
    brown{255, 123, 74, 43}, ivory{255, 239, 230, 213}, ebony{255, 20, 16, 13}, pedal{255, 194, 153, 109}, cap{255, 16, 12, 9}, rim{255, 109, 83, 59};
constexpr float margin = 14, top = 52, consoleBottom = 366, left = 28, rotorsRight = 256, side = 270;
inline IText label(float size, const IColor &color, EAlign align = EAlign::Center) { return IText(size, color, "Roboto-Regular", align, EVAlign::Middle); }
}

class OrganView final : public IControl {
public:
    using O = fausttonewheel::Organ;
    OrganView(const IRECT &r, FaustTonewheel &p) : IControl(r), plug(p) {
        const auto &controls = FaustTonewheel::model().controls;
        for (const auto &c : controls) if (!c.part.empty() && std::find(parts.begin(), parts.end(), c.part) == parts.end()) parts.push_back(c.part);
        addPrograms(menu, "Registrations", {{1, 26}, {100, 110}});
        addPrograms(menu, "Upper manual", {{82, 99}});
        addPrograms(menu, "Lower manual", {{64, 81}});
        addPrograms(menu, "Pedals", {{61, 63}});
        addPrograms(menu, "Settings", {{27, 60}});
    }
    bool IsDirty() override { return true; }             // the rotors turn by themselves

    void Draw(IGraphics &g) override {
        using namespace look;
        hits.clear();
        keys.clear();
        const float right = mRECT.R - margin, inner = right - margin;
        g.FillRect(night, mRECT);
        g.DrawText(label(22, paper, EAlign::Near), "Faust Tonewheel", {margin, 8, 210, 42});
        g.DrawText(label(12, quiet, EAlign::Near), "version " PLUG_VERSION_STR, {180, 11, 300, 43});
        button(g, {right - 76, 9, right, 41}, "GitHub", false, [this] { GetUI()->OpenURL(PLUG_URL_STR); });
        button(g, {right - 150, 9, right - 84, 41}, "Panic", false, [this] { plug.display.panic = true; });
        button(g, {right - 224, 9, right - 158, 41}, "Inside", inside, [this] { inside = !inside; });
        g.FillRoundRect(wood, {margin, top, right, consoleBottom + 4}, 12);
        g.DrawRoundRect(edge, {margin, top, right, consoleBottom + 4}, 12);
        rotors(g, {left, top + 12, rotorsRight, 176});
        choice(g, {left, 182, rotorsRight, 212}, "Horn", {"Stop", "Slow", "Fast"}, {"Horn", "Drum"});

        // The programs, the split and the transposition
        const IRECT line{side, top + 12, inner, top + 44};
        const int p = plug.display.program;
        button(g, {line.L, line.T, line.L + 32, line.B}, "<", false, [this] { step(-1); });
        const IRECT name{line.L + 38, line.T, line.L + 380, line.B};
        button(g, name, p ? (std::to_string(p) + "  " + fausttonewheel::programs[std::size_t(p - 1)].name).c_str() : "Programs...", false, [this, name] { chosen = -1; GetUI()->CreatePopupMenu(*this, menu, name); });
        button(g, {name.R + 6, line.T, name.R + 38, line.B}, ">", false, [this] { step(1); });
        g.DrawText(label(13, quiet, EAlign::Far), "Split", {name.R + 48, line.T, name.R + 94, line.B});
        list(g, {name.R + 102, line.T, name.R + 280, line.B}, "Split");
        g.DrawText(label(13, quiet, EAlign::Far), "Transpose", {inner - 124, line.T, inner - 56, line.B});
        const IRECT shift{inner - 48, line.T, inner, line.B};
        g.FillRoundRect(well, shift, 6);
        g.DrawRoundRect(edge, shift, 6);
        g.DrawText(label(14, paper), number(at("Transpose")).c_str(), shift);
        hits.push_back({shift, at("Transpose"), 200, nullptr});

        group(g, "Percussion", {side, 114, side + 176, 212});
        toggle(g, {side + 10, 126, side + 85, 160}, "Percussion", "Off", "On");
        toggle(g, {side + 91, 126, side + 166, 160}, "Soft", "Normal", "Soft");
        toggle(g, {side + 10, 168, side + 85, 202}, "Fast", "Slow", "Fast");
        toggle(g, {side + 91, 168, side + 166, 202}, "Second", "Third", "Second");
        group(g, "Vibrato and chorus", {side + 186, 114, side + 438, 212});
        toggle(g, {side + 196, 126, side + 258, 160}, "Vibrato Upper", "Upper", "Upper");
        toggle(g, {side + 264, 126, side + 326, 160}, "Vibrato Lower", "Lower", "Lower");
        choice(g, {side + 196, 168, side + 428, 202}, "Vibrato", {"V1", "C1", "V2", "C2", "V3", "C3"}, {"Vibrato"});
        group(g, "Amplifier", {side + 448, 114, inner, 212});
        const float slot = (inner - side - 448 - 16 - 88) / 4;
        float x = side + 456;
        knob(g, {x, 122, x + slot, 208}, at("Swell"), "Swell");
        toggle(g, {x + slot + 2, 145, x + slot + 86, 179}, "Overdrive", "Overdrive", "Overdrive");
        x += slot + 88;
        for (const char *n : {"Character", "Reverb", "Volume"}) { knob(g, {x, 122, x + slot, 208}, at(n), n); x += slot; }

        const float width = (inner - left - 24) / 3;
        drawbars(g, "Upper manual", {left, 222, left + width, consoleBottom - 6}, "Upper 1");
        drawbars(g, "Pedals", {left + width + 12, 222, left + 2 * width + 12, consoleBottom - 6}, "Pedal 1");
        drawbars(g, "Lower manual", {left + 2 * width + 24, 222, inner, consoleBottom - 6}, "Lower 1");
        manual(g, {margin, consoleBottom + 2, right, 460}, 0);
        manual(g, {margin, 465, right, 555}, 1);
        if (inside) setup(g, {margin, 562, right, mRECT.B - 8});
        else manual(g, {margin + .17f * (right - margin), 566, right - .17f * (right - margin), mRECT.B - margin}, 2);
    }

    void OnMouseDown(float x, float y, const IMouseMod &) override {
        if (press(x, y)) return;
        for (const auto &h : hits) if (h.rect.Contains(x, y)) {
            if (h.action) { const auto action = h.action; action(); }
            else { dragged = h.param; travel = h.travel; from = plug.GetParam(dragged)->GetNormalized(); moved = 0; plug.BeginInformHostOfParamChangeFromUI(dragged); }
            return;
        }
    }
    void OnMouseDrag(float x, float y, float, float dY, const IMouseMod &mod) override {
        if (dragged >= 0) {
            moved -= dY / (travel * (mod.S ? 5 : 1));
            plug.SendParameterValueFromUI(dragged, stepped(dragged, from + moved));
        } else if (held >= 0) press(x, y);
    }
    void OnMouseUp(float, float, const IMouseMod &) override {
        lift();
        if (dragged >= 0) plug.EndInformHostOfParamChangeFromUI(std::exchange(dragged, -1));
    }
    void OnMouseDblClick(float x, float y, const IMouseMod &mod) override {
        for (const auto &h : hits) if (!h.action && h.rect.Contains(x, y)) { choose(h.param, plug.GetParam(h.param)->GetDefault()); return; }
        OnMouseDown(x, y, mod);
    }
    void OnMouseWheel(float x, float y, const IMouseMod &, float d) override {
        for (const auto &h : hits) if (!h.action && h.rect.Contains(x, y)) {
            const auto &p = *plug.GetParam(h.param);
            const double notch = std::max(p.GetStep() / p.GetRange(), .01), next = stepped(h.param, p.GetNormalized() + (d > 0 ? notch : -notch) * (h.travel < 0 ? -1 : 1));
            choose(h.param, p.FromNormalized(next));
            return;
        }
    }
    void OnPopupMenuSelection(IPopupMenu *selected, int) override {
        auto *item = selected ? selected->GetChosenItem() : nullptr;
        if (!item) return;
        if (chosen >= 0) choose(chosen, item->GetTag()); else if (item->GetTag() > 0) program(item->GetTag());
    }

private:
    struct Hit { IRECT rect; int param; float travel; std::function<void()> action; };   // a slider, or a button when it has an action
    struct Key { IRECT rect; int manual, note; bool black; };
    FaustTonewheel &plug;
    std::vector<Hit> hits;
    std::vector<Key> keys;
    std::vector<std::string> parts;                      // of the setup
    std::vector<int> order;                              // of the programs in the menu
    IPopupMenu menu, values;
    int held = -1, heldManual = 0, dragged = -1, chosen = -1, part = 0;
    float travel = 1, before[2]{};
    double from = 0, moved = 0;
    unsigned random = 1;
    bool inside = false;

    static int at(const std::string &name) { return FaustTonewheel::model().place(name); }
    static const fausttonewheel::Control &control(int param) { return FaustTonewheel::model().controls[std::size_t(param)]; }
    double value(int param) const { return plug.GetParam(param)->Value(); }
    static bool black(int note) { const int k = note % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }

    // ---- The keys
    void send(bool on, int manual, int note) {
        IMidiMsg m;
        if (on) m.MakeNoteOnMsg(note, 100, 0, manual); else m.MakeNoteOffMsg(note, 0, manual);
        plug.SendMidiMsgFromUI(m);
    }
    void lift() { if (held >= 0) send(false, heldManual, std::exchange(held, -1)); }
    bool press(float x, float y) {
        const Key *found = nullptr;
        for (const auto &k : keys) if (k.rect.Contains(x, y) && (!found || k.black)) found = &k;
        if (!found) { lift(); return false; }
        if (held != found->note || heldManual != found->manual) {
            lift();
            held = found->note;
            heldManual = found->manual;
            send(true, heldManual, held);
        }
        return true;
    }
    void manual(IGraphics &g, IRECT r, int m) {
        using namespace look;
        const int low = O::lowest[m], high = low + O::count[m] - 1;
        int whites = 0;
        for (int n = low; n <= high; ++n) whites += !black(n);
        const float w = r.W() / float(whites);
        for (int pass = 0; pass < 2; ++pass) {
            int position = 0;
            for (int n = low; n <= high; ++n) {
                const bool b = black(n), down = plug.display.down[m][n];
                if (b == (pass == 1)) {
                    const IRECT k = b ? IRECT(r.L + position * w - .3f * w, r.T, r.L + position * w + .3f * w, r.T + .62f * r.H())
                                      : IRECT(r.L + position * w + .5f, r.T, r.L + (position + 1) * w - .5f, r.B);
                    g.FillRoundRect(down ? (b ? pressedBlack : pressed) : b ? ink : m == 2 ? pedal : paper, k, m == 2 ? 5 : 3);
                    keys.push_back({k, m, n, b});
                }
                position += !b;
            }
        }
        g.FillRect(m == 2 ? edge : felt, {r.L, r.T - 5, r.R, r.T});
    }

    // ---- The parameters
    void choose(int param, double x) {
        plug.BeginInformHostOfParamChangeFromUI(param);
        plug.SendParameterValueFromUI(param, plug.GetParam(param)->ToNormalized(x));
        plug.EndInformHostOfParamChangeFromUI(param);
    }
    double stepped(int param, double normalized) const {
        const auto &p = *plug.GetParam(param);
        const double x = p.FromNormalized(std::clamp(normalized, 0., 1.)), step = control(param).step;
        return p.ToNormalized(std::clamp(p.GetMin() + std::round((x - p.GetMin()) / step) * step, p.GetMin(), p.GetMax()));
    }
    std::string number(int param) const {
        const auto &c = control(param);
        const double x = value(param), size = std::abs(x);
        if (c.name == "Swell" || c.name == "Reverb") return std::to_string(int(std::lround(100 * x))) + " %";
        const int fine = c.step >= 1 ? 0 : int(-std::floor(std::log10(c.step))), digits = size >= 100 ? 0 : size >= 10 ? std::min(1, fine) : std::min(3, fine);
        char text[40];
        std::snprintf(text, sizeof text, "%.*f%s%s", digits, x, c.unit.empty() ? "" : " ", c.unit.c_str());
        return text;
    }
    void program(int p) {
        plug.display.program = p;
        FaustTonewheel::model().each(p, random, [this](int param, double x) { choose(param, x); });
    }
    void step(int by) {
        const auto here = std::find(order.begin(), order.end(), plug.display.program.load());
        const int n = int(order.size()), i = here == order.end() ? (by > 0 ? 0 : n - 1) : (int(here - order.begin()) + by + n) % n;
        program(order[std::size_t(i)]);
    }
    void addPrograms(IPopupMenu &to, const char *title, std::initializer_list<std::pair<int, int>> ranges) {
        auto *sub = new IPopupMenu();
        for (const auto &[a, b] : ranges) for (int p = a; p <= b; ++p) {
            order.push_back(p);
            sub->AddItem(new IPopupMenu::Item((std::to_string(p) + "  " + fausttonewheel::programs[std::size_t(p - 1)].name).c_str(), IPopupMenu::Item::kNoFlags, p));
        }
        to.AddItem(title, sub);
    }

    // ---- What the panels are made of
    void button(IGraphics &g, IRECT r, const char *text, bool on, std::function<void()> action) {
        using namespace look;
        g.FillRoundRect(on ? glow : well, r, 6);
        g.DrawRoundRect(on ? glow : edge, r, 6);
        g.DrawText(label(14, on ? night : paper), text, r);
        hits.push_back({r, -1, 0, std::move(action)});
    }
    void toggle(IGraphics &g, IRECT r, const char *name, const char *off, const char *on) {
        const int param = at(name);
        const bool up = value(param) > 0;
        button(g, r, up ? on : off, up, [this, param, up] { choose(param, !up); });
    }
    void choice(IGraphics &g, IRECT r, const char *name, std::initializer_list<const char *> texts, std::initializer_list<const char *> names) {
        const float w = r.W() / float(texts.size());
        int i = 0;
        for (const char *text : texts) {
            const std::vector<std::string> all(names.begin(), names.end());
            button(g, {r.L + i * w, r.T, r.L + (i + 1) * w - 2, r.B}, text, int(value(at(name))) == i, [this, all, i] { for (const auto &n : all) choose(at(n), i); });
            ++i;
        }
    }
    void list(IGraphics &g, IRECT r, const std::string &name) {
        const int param = at(name);
        const auto &items = control(param).menu;
        button(g, r, items[std::size_t(value(param))].first.c_str(), false, [this, r, param] {
            chosen = param;
            values.Clear();
            for (const auto &[text, x] : control(param).menu) values.AddItem(new IPopupMenu::Item(text.c_str(), x == value(param) ? IPopupMenu::Item::kChecked : IPopupMenu::Item::kNoFlags, int(x)));
            GetUI()->CreatePopupMenu(*this, values, r);
        });
    }
    void group(IGraphics &g, const char *name, IRECT r) {
        using namespace look;
        g.DrawRoundRect(edge, r, 8);
        const float w = 8 + 5.0f * float(std::strlen(name));
        g.FillRect(wood, {r.L + 10, r.T - 6, r.L + 14 + w, r.T + 6});
        g.DrawText(label(12, quiet, EAlign::Near), name, {r.L + 14, r.T - 8, r.L + 160, r.T + 8});
    }
    void knob(IGraphics &g, IRECT r, int param, const char *name) {
        using namespace look;
        const auto &p = *plug.GetParam(param);
        const float x = r.MW(), y = r.T + 28, turn = 270 * float(p.GetNormalized()) - 135, zero = 270 * float(p.ToNormalized(std::clamp(0., p.GetMin(), p.GetMax()))) - 135;
        g.DrawArc(edge, x, y, 20, -135, 135, nullptr, 3);
        g.DrawArc(glow, x, y, 20, std::min(turn, zero), std::max(turn, zero), nullptr, 3);
        g.FillCircle(cap, x, y, 15);
        g.DrawCircle(rim, x, y, 15);
        const float a = turn * float(PI) / 180;
        g.DrawLine(paper, x + 6 * std::sin(a), y - 6 * std::cos(a), x + 13 * std::sin(a), y - 13 * std::cos(a), nullptr, 2);
        g.DrawText(label(12.5f, paper), name, {r.L, y + 24, r.R, y + 40});
        g.DrawText(label(12, quiet), number(param).c_str(), {r.L, y + 38, r.R, y + 54});
        hits.push_back({r, param, 160, nullptr});
    }
    void drawbars(IGraphics &g, const char *name, IRECT r, const std::string &first) {
        using namespace look;
        static constexpr const char *feet[] = {"16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'"};
        static const IColor colors[] = {brown, brown, ivory, ivory, ebony, ivory, ebony, ebony, ivory};
        g.FillRoundRect(well, r, 8);
        g.DrawRoundRect(edge, r, 8);
        g.DrawText(label(12, quiet, EAlign::Near), name, {r.L + 14, r.T + 1, r.L + 160, r.T + 16});
        const float w = (r.W() - 20) / 9;
        for (int b = 0; b < 9; ++b) {
            const int param = at(first) + b;
            const float x = r.L + 10 + (b + .5f) * w, out = r.T + 24 + 8.f * float(value(param));
            g.FillRect(rim, {x - 5, r.T + 17, x + 5, out + 4});
            g.FillRect(brass, {x - 1.5f, r.T + 17, x + 1.5f, out + 4});
            const IRECT c{x - .44f * w, out, x + .44f * w, out + 28};
            g.FillRoundRect(colors[b], c, 5);
            if (b == 4 || b == 6 || b == 7) g.DrawRoundRect(edge, c, 5);
            g.DrawText(label(14, b == 2 || b == 3 || b == 5 || b == 8 ? ink : paper), std::to_string(int(value(param))).c_str(), c);
            g.DrawText(label(10.5f, quiet), feet[b], {x - .5f * w, r.B - 17, x + .5f * w, r.B - 2});
            hits.push_back({{x - .5f * w, r.T + 14, x + .5f * w, r.B}, param, -64, nullptr});
        }
    }
    void setup(IGraphics &g, IRECT r) {
        const float w = r.W() / float(parts.size());
        for (std::size_t i = 0; i < parts.size(); ++i) button(g, {r.L + i * w, r.T, r.L + (i + 1) * w - 3, r.T + 28}, parts[i].c_str(), int(i) == part, [this, i] { part = int(i); });
        std::vector<int> shown;
        for (int i = 0; i < plug.NParams(); ++i) if (control(i).part == parts[std::size_t(part)]) shown.push_back(i);
        const float each = std::min(118.f, r.W() / float(shown.size()));
        float x = r.L;
        for (const int i : shown) {
            std::string name = control(i).name;
            for (const auto &[a, b] : {std::pair{"Filter 1", "Drum"}, {"Filter 2", "Horn A"}, {"Filter 3", "Horn B"}}) if (name.rfind(a, 0) == 0) name = b + name.substr(8);
            if (control(i).menu.empty()) knob(g, {x, r.T + 31, x + each, r.B}, i, name.c_str());
            else {
                list(g, {x + 3, r.T + 46, x + each - 3, r.T + 76}, control(i).name);
                g.DrawText(look::label(12.5f, look::paper), name.c_str(), {x, r.T + 83, x + each, r.T + 99});
            }
            x += each;
        }
    }

    // The horn and its counterweight, the drum and its mouth, between the microphones, with what the eye keeps of them when they turn
    void rotors(IGraphics &g, IRECT r) {
        using namespace look;
        g.FillRoundRect(well, r, 8);
        const float size = std::min(r.H() * .36f, r.W() * .155f), y = r.T + r.H() * .47f;
        for (int i = 0; i < 2; ++i) {
            const float x = r.L + r.W() * (i ? .745f : .255f), turn = plug.display.turn[i], gone = turn - before[i] + (turn < before[i] ? 1.f : 0.f);
            const int ghosts = 1 + std::min(9, int(std::lround(gone * 40)));
            g.FillCircle(cap, x, y, 1.16f * size);
            g.DrawCircle(edge, x, y, 1.16f * size);
            for (const int s : {-1, 1}) g.FillCircle(quiet, x + s * 1.36f * size, y, 3.5f);
            for (int k = ghosts; k > 0; --k) {
                const IBlend blend(EBlend::Default, k == 1 ? (ghosts > 2 ? .55f : 1.f) : .7f / float(ghosts));
                g.PathTransformSave();
                g.PathTransformTranslate(x, y);
                g.PathTransformRotate(360 * (turn - gone * float(k - 1) / float(ghosts)));
                if (i == 0) {
                    g.PathClear();
                    g.PathMoveTo(-.12f * size, -.1f * size);
                    g.PathQuadraticBezierTo(.55f * size, -.14f * size, size, -.42f * size);
                    g.PathLineTo(size, .42f * size);
                    g.PathQuadraticBezierTo(.55f * size, .14f * size, -.12f * size, .1f * size);
                    g.PathClose();
                    g.PathFill(brass, IFillOptions(), &blend);
                    g.FillEllipse(glow, {.91f * size, -.42f * size, 1.09f * size, .42f * size}, &blend);
                    g.FillRect(rim, {-.95f * size, -.09f * size, -.1f * size, .09f * size}, &blend);
                } else {
                    g.FillArc(brown, 0, 0, size, 126, 414, &blend);
                    g.DrawArc(glow, 0, 0, .97f * size, 54, 126, &blend, 4);
                }
                g.PathTransformRestore();
            }
            before[i] = turn;
            g.FillCircle(night, x, y, .13f * size);
            g.DrawText(label(12, quiet), i ? "Drum" : "Horn", {x - 40, r.B - 20, x + 40, r.B - 5});
        }
        const float peak = plug.display.peak, db = std::clamp(1.f + std::log10(peak + 1e-9f) / 3.f, 0.f, 1.f);
        g.FillRect(peak > .98f ? COLOR_RED : glow, {r.L, r.B - 3, r.L + db * r.W(), r.B});   // the level of the output, over 60 dB
    }
};

inline void layoutOrgan(IGraphics &g, FaustTonewheel &plug) {
    g.LoadFont("Roboto-Regular", ROBOTO_FN);
    g.AttachCornerResizer(EUIResizerMode::Scale, false);
    g.AttachPanelBackground(look::night);
    g.EnableMouseOver(true);
    g.AttachControl(new OrganView({0, 0, PLUG_WIDTH, PLUG_HEIGHT}, plug));
}
