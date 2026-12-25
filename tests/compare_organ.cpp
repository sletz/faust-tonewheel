// The engine of the plugin against the JSFX, on the passage of tests/web_parity.mjs.
//   compare_organ jsfx.f64 WORST_DB RATE FRAMES FRAME:STATUS:D1:D2...      the arguments of tests/render_jsfx.cpp
#include <chrono>
#include <cstdio>
#include "../plugin/OrganHost.h"

int main(int argc, char **argv) {
    const double worst = std::atof(argv[2]);
    const int rate = std::atoi(argv[3]), frames = std::atoi(argv[4]), block = 128;
    std::vector<double> theirs(2 * std::size_t(frames), 0.), left(std::size_t(frames), 0.), right(left);
    std::FILE *f = std::fopen(argv[1], "rb");
    if (!f || std::fread(theirs.data(), 8, theirs.size(), f) != theirs.size()) return std::fprintf(stderr, "cannot read %s\n", argv[1]), 2;
    std::fclose(f);
    fausttonewheel::Organ organ;
    organ.prepare(rate);
    const auto start = std::chrono::steady_clock::now();
    int next = 5;
    for (int t = 0; t < frames; t += block) {
        for (int at, status, a, b; next < argc && std::sscanf(argv[next], "%d:%d:%d:%d", &at, &status, &a, &b) == 4 && at <= t; ++next) organ.midi(status, a, b);
        organ.render(left.data() + t, right.data() + t, block);
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    double gap = 0, peak = 0, difference = 0, energy = 0;
    for (std::size_t i = std::size_t(rate / 4) * 2; i < theirs.size(); ++i) {      // the gain of the original comes down from 1 when it opens
        const double x = theirs[i], d = x - (i % 2 ? right : left)[i / 2];
        gap = std::max(gap, std::abs(d)); peak = std::max(peak, std::abs(x)); difference += d * d; energy += x * x;
    }
    const double db = 20 * std::log10(gap / peak);
    std::printf("the plugin against the JSFX: worst difference %.1f dB under the peak (rms %.1f dB), %.1f %% of real time\n", db, 10 * std::log10(difference / energy), 100 * seconds * rate / frames);
    return db <= worst ? 0 : 1;
}
