#pragma once
#include "IPlug_include_in_plug_hdr.h"
#include "OrganHost.h"
#include <atomic>

// The parameters are the controls of the organ, in its order: those of the Faust program, then the split, the transposition and the volume.
class FaustTonewheel final : public iplug::Plugin {
public:
    // What the audio thread shows to the interface, and the only thing that it asks for besides MIDI.
    struct Display {
        std::atomic<bool> down[fausttonewheel::Organ::manuals][fausttonewheel::Organ::notes]{};
        std::atomic<float> turn[2]{}, peak{0};
        std::atomic<int> program{0};                     // the last one, from 1, or 0
        std::atomic<bool> panic{false};
    };

    explicit FaustTonewheel(const iplug::InstanceInfo &info);
#if IPLUG_DSP
    void ProcessBlock(iplug::sample **in, iplug::sample **out, int frames) override;
    void ProcessMidiMsg(const iplug::IMidiMsg &msg) override;
    void OnReset() override;
    void OnIdle() override;
#endif
    // The description of the controls, that does not change
    static const fausttonewheel::Organ &model() { static const fausttonewheel::Organ organ; return organ; }
    Display display;

private:
    fausttonewheel::Organ organ;
    std::vector<std::atomic<bool>> moved;                // by a controller or a program: the host does not know yet
    std::array<iplug::IMidiMsg, 2048> events{};
    int eventCount = 0;
};
