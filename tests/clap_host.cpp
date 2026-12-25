// The CLAP plugin as a host sees it: loaded, given notes, a program and controllers, that its parameters have to follow, then closed.
//   clap_host FaustTonewheel.clap/Contents/MacOS/FaustTonewheel [bundle path]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <tuple>
#include <vector>
#include "clap/clap.h"

static const void *extension(const clap_host_t *, const char *) { return nullptr; }
static void nothing(const clap_host_t *) {}
struct Events { std::vector<clap_event_midi_t> list; };

int main(int argc, char **argv) {
    void *library = dlopen(argv[1], RTLD_NOW);
    if (!library) return std::fprintf(stderr, "%s\n", dlerror()), 1;
    const auto *entry = static_cast<const clap_plugin_entry_t *>(dlsym(library, "clap_entry"));
    if (!entry || !entry->init(argc > 2 ? argv[2] : argv[1])) return std::fprintf(stderr, "no entry\n"), 1;
    const auto *factory = static_cast<const clap_plugin_factory_t *>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    const auto *about = factory->get_plugin_descriptor(factory, 0);
    clap_host_t host{CLAP_VERSION, nullptr, "test", "Grame", "", "1", extension, nothing, nothing, nothing};
    const auto *plugin = factory->create_plugin(factory, &host, about->id);
    if (!plugin || !plugin->init(plugin)) return std::fprintf(stderr, "no plugin\n"), 1;
    const auto *params = static_cast<const clap_plugin_params_t *>(plugin->get_extension(plugin, CLAP_EXT_PARAMS));
    int failures = params ? 0 : 1;
    std::printf("%s %s, %u parameters\n", about->name, about->version, params ? params->count(plugin) : 0);
    for (const double rate : {44100., 48000., 96000.}) {
        const int block = 441, blocks = int(3 * rate / block);
        plugin->activate(plugin, rate, 1, block);
        plugin->start_processing(plugin);
        std::vector<float> left(block), right(block);
        double loud = 0, after = 0, apart = 0;
        for (int b = 0; b < blocks; ++b) {
            Events events;
            const auto midi = [&](int at, int status, int a, int c) {
                clap_event_midi_t e{};
                e.header = {sizeof e, std::uint32_t(at), CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_MIDI, 0};
                e.data[0] = std::uint8_t(status); e.data[1] = std::uint8_t(a); e.data[2] = std::uint8_t(c);
                events.list.push_back(e);
            };
            if (b == 2) { midi(10, 0x90, 60, 100); midi(200, 0x90, 64, 80); }
            if (b == blocks / 3) { midi(0, 0x80, 60, 0); midi(1, 0x80, 64, 0); }
            clap_input_events_t in{&events, [](const clap_input_events_t *l) { return std::uint32_t(static_cast<Events *>(l->ctx)->list.size()); },
                [](const clap_input_events_t *l, std::uint32_t i) -> const clap_event_header_t * { return &static_cast<Events *>(l->ctx)->list[i].header; }};
            clap_output_events_t out{nullptr, [](const clap_output_events_t *, const clap_event_header_t *) { return true; }};
            float *channels[] = {left.data(), right.data()};
            clap_audio_buffer_t buffer{channels, nullptr, 2, 0, 0};
            clap_process_t process{b * std::int64_t(block), std::uint32_t(block), nullptr, nullptr, &buffer, 0, 1, &in, &out};
            plugin->process(plugin, &process);
            for (int i = 0; i < block; ++i) {
                const double x = std::abs(left[std::size_t(i)]);
                if (!std::isfinite(x)) ++failures;
                (b < blocks / 3 ? loud : b > 2 * blocks / 3 ? after : apart) = std::max(b < blocks / 3 ? loud : b > 2 * blocks / 3 ? after : apart, x);
                if (!std::isfinite(right[std::size_t(i)])) ++failures;
            }
        }
        plugin->stop_processing(plugin);
        plugin->deactivate(plugin);
        std::printf("%.0f Hz: two notes peak at %.4f, a second after their release %.1e\n", rate, loud, after);
        failures += loud < .05 || loud > 1 || after > 1e-3;
    }
    // The program 108 pulls all the drawbars of the upper manual, sets the chorus and turns the rotors; a controller pushes a drawbar in
    plugin->activate(plugin, 48000, 1, 512);
    plugin->start_processing(plugin);
    {
        std::vector<clap_event_midi_t> list;
        for (const auto &[status, a, c] : {std::tuple{0xc0, 107, 0}, {0xb0, 75, 127}, {0xb1, 72, 0}, {0xb0, 11, 0}}) {
            clap_event_midi_t e{};
            e.header = {sizeof e, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_MIDI, 0};
            e.data[0] = std::uint8_t(status); e.data[1] = std::uint8_t(a); e.data[2] = std::uint8_t(c);
            list.push_back(e);
        }
        Events events{list};
        clap_input_events_t in{&events, [](const clap_input_events_t *l) { return std::uint32_t(static_cast<Events *>(l->ctx)->list.size()); },
            [](const clap_input_events_t *l, std::uint32_t i) -> const clap_event_header_t * { return &static_cast<Events *>(l->ctx)->list[i].header; }};
        clap_output_events_t out{nullptr, [](const clap_output_events_t *, const clap_event_header_t *) { return true; }};
        std::vector<float> left(512), right(512);
        float *channels[] = {left.data(), right.data()};
        clap_audio_buffer_t buffer{channels, nullptr, 2, 0, 0};
        clap_process_t process{0, 512, nullptr, nullptr, &buffer, 0, 1, &in, &out};
        plugin->process(plugin, &process);
        for (const auto &[name, wanted] : {std::pair{"Upper 1", 8.}, {"Upper 4", 7.}, {"Upper 6", 0.}, {"Upper 7", 6.}, {"Lower 3", 8.}, {"Vibrato", 5.}, {"Horn", 2.}, {"Drum", 2.}, {"Swell", 0.}, {"Pedal 1", 7.}}) {
            double value = -1;
            for (std::uint32_t i = 0; i < params->count(plugin); ++i) {
                clap_param_info_t info;
                if (params->get_info(plugin, i, &info) && !std::strcmp(info.name, name)) params->get_value(plugin, info.id, &value);
            }
            if (std::abs(value - wanted) > 1e-6) { std::printf("%s is %g and not %g\n", name, value, wanted); ++failures; }
        }
        std::printf("a program and three controllers moved the parameters\n");
    }
    plugin->stop_processing(plugin);
    plugin->deactivate(plugin);
    plugin->destroy(plugin);
    entry->deinit();
    std::printf(failures ? "FAILED\n" : "ok\n");
    return failures ? 1 : 0;
}
