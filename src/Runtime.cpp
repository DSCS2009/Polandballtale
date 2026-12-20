#include "Runtime.h"
#include "Game.h"
#include <SDL3_ttf/SDL_ttf.h>
#include <filesystem>
#include <ctime>

void Runtime::start(Mode mode) {
    const bool hidden = mode == Mode::Smoke || mode == Mode::Test || mode == Mode::DisplayTest;
    const bool headless = hidden && mode != Mode::DisplayTest;
    const auto* base = SDL_GetBasePath();
    check(base, "Executable path");
    std::filesystem::current_path(std::filesystem::u8path(base));
    if (headless) SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
    if (mode != Mode::Play) SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
    srand(hidden ? 42 : static_cast<unsigned>(std::time(nullptr)));
    check(SDL_Init(SDL_INIT_VIDEO), "Video");
    sdl = true;
    check(TTF_Init(), "Fonts");
    ttf = true;
    screen = SDL_CreateWindow(u8"波兰球传说 beta1.0    设计者：MOTB晨曦    开发者：DSCS2009    回合 1",
                              800, 600, SDL_WINDOW_RESIZABLE | (hidden ? SDL_WINDOW_HIDDEN : 0));
    check(screen, "Window");
    renderer = SDL_CreateRenderer(screen, headless ? "software" : nullptr);
    check(renderer, "Renderer");
    loadGraphics();
    if (mode == Mode::Smoke) initSound(true);
    if (mode == Mode::Play) {
        try {
            initSound(false);
        } catch (const std::exception& e) {
            SDL_Log("Continuing without audio: %s", e.what());
            freeSound();
        }
    }
    if (!hidden) initSave();
    playSound("snd_b");
}
Runtime::~Runtime() {
    freeSound();
    freeGraphics();
    if (renderer) SDL_DestroyRenderer(renderer);
    if (screen) SDL_DestroyWindow(screen);
    if (ttf) TTF_Quit();
    if (sdl) SDL_Quit();
}
