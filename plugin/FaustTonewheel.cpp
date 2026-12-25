#include "FaustTonewheel.h"
#include "IPlug_include_in_plug_src.h"
#if IPLUG_EDITOR
#include "OrganView.h"
#endif

FaustTonewheel::FaustTonewheel(const InstanceInfo &info) : iplug::Plugin(info, MakeConfig(int(model().controls.size()), 1)), moved(model().controls.size()) {
    for (int i = 0; i < NParams(); ++i) {
        const auto &c = organ.controls[std::size_t(i)];
        auto &p = *GetParam(i);
        const char *name = c.name.c_str(), *part = c.part.c_str(), *unit = c.unit.c_str();
        if (!c.menu.empty()) {
            p.InitEnum(name, int(c.first), int(c.menu.size()), "", 0, part);
            for (const auto &[text, x] : c.menu) p.SetDisplayText(x, text.c_str());
        }
        else if (c.lowest == 0 && c.highest == 1 && c.step == 1) p.InitBool(name, c.first > 0, "", 0, part);
        else if (c.step == 1) p.InitInt(name, int(c.first), int(c.lowest), int(c.highest), unit, 0, part);
        else p.InitDouble(name, c.first, c.lowest, c.highest, c.step, unit, 0, part);
    }
#if IPLUG_EDITOR
    mMakeGraphicsFunc = [&] { return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT)); };
    mLayoutFunc = [&](IGraphics *g) { layoutOrgan(*g, *this); };
#endif
}

#if IPLUG_DSP
void FaustTonewheel::OnReset() {
    organ.prepare(GetSampleRate());
    eventCount = 0;
}

void FaustTonewheel::ProcessMidiMsg(const IMidiMsg &msg) {
    if (eventCount < int(events.size())) events[std::size_t(eventCount++)] = msg;
    else display.panic = true;
}

void FaustTonewheel::ProcessBlock(sample **, sample **out, int frames) {
    for (int i = 0; i < NParams(); ++i) if (const double x = GetParam(i)->Value(); x != organ.value(i)) organ.set(i, x);
    if (display.panic.exchange(false)) { organ.allOff(); eventCount = 0; }
    int cursor = 0;
    for (int e = 0; e < eventCount; ++e) {
        const auto &m = events[std::size_t(e)];
        const int at = std::clamp(m.mOffset, cursor, frames);
        organ.render(out[0] + cursor, out[1] + cursor, at - cursor);
        cursor = at;
        organ.midi(m.mStatus, m.mData1 & 127, m.mData2 & 127);
        if (m.StatusMsg() == IMidiMsg::kProgramChange && m.mData1 < fausttonewheel::programs.size()) display.program = m.mData1 + 1;
    }
    organ.render(out[0] + cursor, out[1] + cursor, frames - cursor);
    if (eventCount) for (int i = 0; i < NParams(); ++i) if (std::exchange(organ.moved[std::size_t(i)], char(0))) {
        GetParam(i)->Set(organ.value(i));
        moved[std::size_t(i)] = true;
    }
    eventCount = 0;

    using O = fausttonewheel::Organ;
    for (int m = 0; m < O::manuals; ++m) for (int n = 0; n < O::notes; ++n) display.down[m][n] = organ.down(m, n);
    for (int r = 0; r < 2; ++r) display.turn[r] = float(organ.turn(r));
    float peak = display.peak.load() * .9f;
    for (int i = 0; i < frames; ++i) peak = std::max({peak, float(std::abs(out[0][i])), float(std::abs(out[1][i]))});
    display.peak = peak;
}

void FaustTonewheel::OnIdle() {                          // not on the audio thread: tells the host what MIDI moved
    for (int i = 0; i < NParams(); ++i) if (moved[std::size_t(i)].exchange(false)) {
        BeginInformHostOfParamChangeFromUI(i);
        SendParameterValueFromUI(i, GetParam(i)->GetNormalized());
        EndInformHostOfParamChangeFromUI(i);
    }
}
#endif
