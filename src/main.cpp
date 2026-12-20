#include "Game.h"
#include "Runtime.h"
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <cstdio>
#include <stdexcept>

namespace {
struct Pacer {
    SDL_DisplayID display = 0;
    bool synced = false;
    double rate = maxRenderHz;
    Uint64 deadline = 0;
    void refresh() {
        display = SDL_GetDisplayForWindow(screen);
        const auto* mode = SDL_GetCurrentDisplayMode(display);
        const double hz = mode ? mode->refresh_rate : 0;
        rate = renderRate(hz);
        synced = SDL_SetRenderVSync(renderer, 1);
        deadline = SDL_GetTicksNS();
        std::printf("Display %.3f Hz, render limit %.3f FPS, VSync %s, logic %d Hz\n", hz, rate,
                    synced ? "on" : "unavailable", logicHz);
    }
    void wait() {
        // Pace against an absolute timeline. Present may have already waited
        // for a refresh, especially on a 60 Hz or 120 Hz display.
        const auto interval = Uint64(std::llround(1e9 / rate));
        deadline += interval;
        const auto now = SDL_GetTicksNS();
        if (deadline > now)
            SDL_DelayPrecise(deadline - now);
        else if (now - deadline > interval)
            deadline = now;
    }
};

void run(bool displayTest) {
    FixedClock clock;
    Pacer pacer;
    pacer.refresh();
    Uint64 last = SDL_GetTicksNS(), sample = last;
    int frames = 0, measured = 0;
    UpdateScreen();
    ++tick;
    while (!quit) {
        const Uint64 now = SDL_GetTicksNS();
        const int steps = clock.advance(now - last);
        last = now;
        for (int i = 0; i < steps && !quit; ++i) {
            UpdateScreen();
            ++tick;
        }
        if (quit) break;
        renderFrame(clock.alpha(), measured);
        if (now - sample >= 1000000000ULL) {
            measured = int(std::lround(frames * 1e9 / (now - sample)));
            if (displayTest) std::printf("Measured %d FPS after %d ticks\n", measured, tick);
            sample = now;
            frames = 0;
            const auto* mode = SDL_GetCurrentDisplayMode(pacer.display);
            if (pacer.display != SDL_GetDisplayForWindow(screen) ||
                (mode && renderRate(mode->refresh_rate) != pacer.rate))
                pacer.refresh();
        }
        ++frames;
        if (displayTest && tick >= logicHz * 3 + 3) break;
        pacer.wait();
    }
}
} // namespace

int main(int argc, char** argv) {
    Mode mode = Mode::Play;
    for (int i = 1; i < argc; ++i) {
        const string flag = argv[i];
        if (flag == "--mute")
            mode = Mode::Mute;
        else if (flag == "--smoke-test")
            mode = Mode::Smoke;
        else if (flag == "--display-test")
            mode = Mode::DisplayTest;
        else {
            std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 2;
        }
    }
    try {
        Runtime app;
        app.start(mode);
        std::printf("Polandballtale %s | SDL %d | image %d | ttf %d | mixer %d\n", GAME_VERSION,
                    SDL_GetVersion(), IMG_Version(), TTF_Version(), MIX_Version());
        if (mode == Mode::Smoke) {
            if (!checkOfflineAudio()) throw std::runtime_error("Offline mixing failed");
            for (tick = 0; tick < 120; ++tick) {
                UpdateScreen();
                renderFrame(0.0, 120);
                renderFrame(0.5, 120);
            }
            std::puts("Smoke test passed: 120 logic ticks, 240 renders, offline audio");
        } else
            run(mode == Mode::DisplayTest);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Polandballtale: %s\n", e.what());
        return 1;
    }
    return 0;
}
