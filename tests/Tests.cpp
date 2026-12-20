#include "Game.h"
#include "Runtime.h"
#include "Save.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace {
void expect(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}
bool near(double a, double b) { return std::abs(a - b) < 1e-6; }

void testPhysics() {
    const Polygon box{{0, 0}, {20, 0}, {20, 10}, {0, 10}};
    expect(box.contains({20, 10}) && box.contains({0, 5}), "boundary");
    expect(!box.contains({21, 9}), "outside");
    expect(box.overlaps({2, 2, 5, 5}) && box.overlaps({-1, -1, 30, 11}), "containment");
    expect(box.overlaps({20, 4, 22, 8}) && !box.overlaps({20.1, 4, 22, 8}), "edge contact");
    expect(box.overlaps({8, -100, 10, 100}), "crossing");
    expect(!Polygon{}.overlaps({0, 0, 1, 1}), "empty shape");
    Polygon concave{{0, 0}, {10, 0}, {10, 2}, {2, 2}, {2, 2}, {2, 10}, {0, 10}};
    expect(!concave.overlaps({4, 4, 6, 6}) && concave.contains({1, 5}), "concavity");
    const auto nearest = concave.closest({9, 6});
    expect(near(nearest.x, 9) && near(nearest.y, 2), "closest edge");
    Spirit sprite;
    sprite.SetHitBox(box);
    sprite.SetRotatePoint({10, 5});
    sprite.SetDirection(90);
    sprite.SetSize(2);
    sprite.SetPosition({-120, -110});
    expect(sprite.Contains({-100, -100}), "rotation around pivot");
    expect(!sprite.Contains({-88, -100}), "scaled width");
    sprite.SetPosition({0, 0});
    expect(sprite.Overlaps({10, -10, 30, 30}) && !sprite.Contains({-100, -100}), "translation");
    sprite.Move(5);
    expect(near(sprite.GetPos().x, 5) && near(sprite.GetPos().y, 0), "movement");
    sprite.SetDirection(0);
    expect(sprite.Contains({42, 5}), "invalidate rotation");
}

void testTiming() {
    for (int hz : {30, 60, 75, 90, 120, 144, 165, 240}) {
        FixedClock clock;
        int ticks = 0;
        Uint64 last = 0;
        for (int frame = 1; frame <= hz * 60; ++frame) {
            const Uint64 now = frame * 1000000000ULL / hz;
            ticks += clock.advance(now - last);
            last = now;
            expect(clock.alpha() >= 0 && clock.alpha() < 1, "interpolation range");
        }
        expect(ticks == 3600, "logic drift");
        expect(renderRate(hz) == min(hz, 120), "refresh rate cap");
    }
    FixedClock clock;
    expect(clock.advance(5000000000ULL) == 15, "catch-up limit");
    expect(renderRate(59.94) == 59.94, "fractional frequency");
}

// Inspect the real scene target. A moving arena has a five-pixel white
// border, so a sample halfway between ticks must move it exactly 20 pixels.
void testInterpolation() {
    Motion motion;
    auto* arena = TextureDB.at("arena");
    beginFrame();
    drawMoving(arena, {{100, 100}, 0}, motion);
    ++tick;
    beginFrame();
    drawMoving(arena, {{140, 100}, 0}, motion);
    for (double alpha : {0.0, 0.5, 1.0}) {
        renderFrame(alpha, 120);
        check(SDL_SetRenderTarget(renderer, TextureDB.at("Screen")), "Test render target");
        SDL_Rect sample{102 + int(alpha * 40), 120, 1, 1};
        SDL_Surface* pixel = SDL_RenderReadPixels(renderer, &sample);
        check(pixel, "Read pixel");
        Uint8 r = 0, g = 0, b = 0, a = 0;
        const bool ok = SDL_ReadSurfacePixel(pixel, 0, 0, &r, &g, &b, &a);
        SDL_DestroySurface(pixel);
        check(SDL_SetRenderTarget(renderer, nullptr), "Restore test target");
        expect(ok && r == 255 && g == 255 && b == 255, "interpolated border");
    }
    tick = 0;
}

void testSave() {
    namespace fs = std::filesystem;
    const auto path = fs::temp_directory_path() /
                      ("Polandballtale-tests-" + std::to_string(SDL_GetPerformanceCounter()));
    expect(fs::create_directory(path), "create isolated save directory");
    struct Cleanup {
        fs::path path;
        ~Cleanup() {
            std::error_code ignored;
            fs::remove_all(path, ignored);
        }
    } cleanup{path};
    SaveStore save(path.u8string() + "/");
    expect(save.read() == 0, "blank save");
    save.write(1);
    expect(save.read() == 1, "save round trip");
    save.write(2);
    expect(save.read() == 2, "atomic replacement");
    std::ofstream(path / "beta.win", std::ios::binary) << "incomplete";
    bool rejected = false;
    try {
        save.read();
    } catch (const std::exception&) {
        rejected = true;
    }
    expect(rejected, "reject truncated save");
}

void press(SDL_Keycode key) {
    SDL_Event ev{};
    ev.type = SDL_EVENT_KEY_DOWN;
    ev.key.key = key;
    check(SDL_PushEvent(&ev), "Test input");
    ev.type = SDL_EVENT_KEY_UP;
    check(SDL_PushEvent(&ev), "Test input");
}
void step() {
    UpdateScreen();
    ++tick;
}

// Each invocation starts a fresh game with the same RNG seed. Sample the
// actual renderer in each phase and compare traces between processes.
void battle(int hz) {
    FixedClock clock;
    Uint64 last = 0;
    double damage = 0, position = 0;
    int visits = 0, renders = 0;
    size_t peak = 0;
    int phase = -1;
    step();
    for (Uint64 frame = 1; GameRound < 10 && tick < 30000; ++frame) {
        const auto now = frame * 1000000000ULL / hz;
        const int steps = clock.advance(now - last);
        last = now;
        for (int i = 0; i < steps && GameRound < 10; ++i) {
            if (Talking && TalkLen == TalkWords.size()) press(SDLK_RETURN);
            if (GameState == 2 && (!AttackThingSetted && (MenuStateTemp != 2 || KillerPlace < 400)))
                press(SDLK_RETURN);
            if (GameState == 1 && !Talking) {
                KeyBoard[SDLK_LEFT] = tick % 80 < 40;
                KeyBoard[SDLK_RIGHT] = !KeyBoard[SDLK_LEFT];
                KeyBoard[SDLK_UP] = tick % 90 < 25;
            }
            step();
            // Keep this script alive for coverage of later attack patterns.
            damage += 92 - CharaHP;
            CharaHP = CharaFakeHP = 92;
            position += HeartPoint.x + HeartPoint.y;
            peak = max(peak, drawCount());
            expect(!quit && GameState != -1, "unexpected quit/death");
            if (GameState == 2 && MenuStateTemp == 0) ++visits;
        }
        const int current = (GameRound * 100 + AttackState) * 10 + GameState;
        if (phase != current || tick % 101 == 0) {
            const double hp = CharaHP, enemy = GermanyHP;
            const int before = tick;
            renderFrame(clock.alpha(), hz);
            ++renders;
            expect(hp == CharaHP && GermanyHP == enemy && tick == before, "render changed simulation");
            phase = current;
        }
    }
    expect(GameRound == 10 && visits == 9, "nine scripted rounds");
    expect(peak < 450 && peak >= 260, "projectile bound");
    expect(std::isfinite(position) && damage > 0, "battle data");
    std::printf("Trace ticks=%d visits=%d damage=%.6f position=%.6f enemy=%.6f peak=%zu\n", tick, visits,
                damage, position, GermanyHP, peak);
    std::printf("%d Hz, %d sampled renders\n", hz, renders);
}
void testMenusAndDeath() {
    GameState = 2;
    MenuState = 2;
    press(SDLK_RETURN);
    step();
    press(SDLK_RETURN);
    step();
    press(SDLK_X);
    step();
    expect(MenuStateTemp == 1, "cancel inspection");
    press(SDLK_RETURN);
    step();
    press(SDLK_RETURN);
    step();
    expect(MenuStateTemp == 3, "inspection result");
    press(SDLK_RETURN);
    step();
    expect(GameState == 1, "finish inspection");
    GameState = 2;
    MenuState = 4;
    press(SDLK_RETURN);
    step();
    press(SDLK_RETURN);
    step();
    expect(MenuStateTemp == 2, "mercy");
    press(SDLK_RETURN);
    step();
    expect(GameState == 1, "finish mercy");
    GameState = 2;
    MenuState = 3;
    FoodList.resize(1);
    press(SDLK_RETURN);
    step();
    press(SDLK_LEFT);
    step();
    expect(FoodPlace == 1 && FoodPage == 1, "last item navigation");
    press(SDLK_RETURN);
    step();
    expect(FoodList.empty(), "consume item");
    CharaHP = 0;
    step();
    for (int i = 0; i < 200; ++i) step();
    renderFrame(0.5, 120);
    expect(DiedTime == 1 && GameState == -1, "one death per game");
    press(SDLK_RETURN);
    step();
    expect(quit, "exit after death");
}
} // namespace

int main(int argc, char** argv) {
    try {
        const int hz = argc > 1 ? std::atoi(argv[1]) : 120;
        expect(hz >= 30 && hz <= 240, "invalid test frequency");
        testPhysics();
        testTiming();
        Runtime game;
        game.start(Mode::Test);
        testInterpolation();
        testSave();
        battle(hz);
        testMenusAndDeath();
        std::puts("All tests passed");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Test failure: %s\n", e.what());
        return 1;
    }
}
