#include "Game.h"
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <array>
#include <memory>
#include <stdexcept>

SDL_Window* screen = nullptr;
SDL_Renderer* renderer = nullptr;
map<string, SDL_Texture*, std::less<>> TextureDB;
int heartWidth, heartHeight;

void check(bool success, const string& operation) {
    if (!success) throw std::runtime_error(operation + " - " + SDL_GetError());
}

namespace {
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
map<int, TTF_Font*> fonts;
struct CachedText {
    string value;
    SDL_Color color{};
    SDL_Texture* image = nullptr;
};
std::array<CachedText, size_t(Label::Count)> labels;

struct Command {
    SDL_Texture* image;
    SDL_FRect rect;
    SDL_Color color = white;
    SDL_FPoint pivot{};
    Pose from{}, to{};
    bool moving = false;
};
vector<Command> commands;
double lastAngle;
int shake;

SDL_Texture* load(const char* path, SDL_Color tint = white) {
    auto* texture = IMG_LoadTexture(renderer, path);
    check(texture, path);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureColorMod(texture, tint.r, tint.g, tint.b);
    return texture;
}

SDL_Texture* makeText(const string& text, int size, SDL_Color color, int wrap = 0) {
    auto* font = fonts.at(size);
    Surface surface(wrap ? TTF_RenderText_Blended_Wrapped(font, text.c_str(), text.size(), color, wrap)
                         : TTF_RenderText_Blended(font, text.c_str(), text.size(), color),
                    SDL_DestroySurface);
    check(bool(surface), "Render text");
    auto* texture = SDL_CreateTextureFromSurface(renderer, surface.get());
    check(texture, "Create text texture");
    return texture;
}

SDL_Texture* makeArena(int w, int h) {
    Surface image(SDL_CreateSurface(w + 10, h + 10, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(bool(image), "Create arena");
    SDL_FillSurfaceRect(image.get(), nullptr, SDL_MapSurfaceRGB(image.get(), 255, 255, 255));
    const SDL_Rect center{5, 5, w, h};
    SDL_FillSurfaceRect(image.get(), &center, SDL_MapSurfaceRGB(image.get(), 0, 0, 0));
    auto* texture = SDL_CreateTextureFromSurface(renderer, image.get());
    check(texture, "Create arena texture");
    return texture;
}

double interpolateAngle(double a, double b, double alpha) {
    return a + std::remainder(b - a, 360.0) * alpha;
}
} // namespace

SDL_Texture* textTexture(Label slot, const string& text, int size, SDL_Color color, int wrap) {
    if (text.empty()) return nullptr;
    auto& cache = labels.at(size_t(slot));
    if (!cache.image || cache.value != text || cache.color.r != color.r || cache.color.g != color.g ||
        cache.color.b != color.b) {
        cache.value = text;
        cache.color = color;
        auto* next = makeText(text, size, color, wrap);
        if (cache.image) SDL_DestroyTexture(cache.image);
        cache.image = next;
    }
    return cache.image;
}

void loadGraphics() {
    commands.reserve(400);
    for (int size : {18, 24, 30, 48}) {
        fonts[size] = TTF_OpenFont("resources/Sprites/UI/Fonts/defaultV2.ttf", float(size));
        check(fonts[size], "Open defaultV2.ttf");
    }
    TextureDB["actbt_0"] = load("resources/Sprites/UI/Buttons/actbt_0.png");
    TextureDB["actbt_1"] = load("resources/Sprites/UI/Buttons/actbt_1.png");
    TextureDB["fightbt_0"] = load("resources/Sprites/UI/Buttons/fightbt_0.png");
    TextureDB["fightbt_1"] = load("resources/Sprites/UI/Buttons/fightbt_1.png");
    TextureDB["itembt_0"] = load("resources/Sprites/UI/Buttons/itembt_0.png");
    TextureDB["itembt_1"] = load("resources/Sprites/UI/Buttons/itembt_1.png");
    TextureDB["mercybt_0"] = load("resources/Sprites/UI/Buttons/mercybt_0.png");
    TextureDB["mercybt_1"] = load("resources/Sprites/UI/Buttons/mercybt_1.png");
    TextureDB["spr_target_0"] = load("resources/Sprites/UI/Battle/spr_target_0.png");
    TextureDB["spr_targetchoice_0"] = load("resources/Sprites/UI/Battle/spr_targetchoice_0.png");
    TextureDB["spr_targetchoice_1"] = load("resources/Sprites/UI/Battle/spr_targetchoice_1.png");
    TextureDB["spr_slice_o_0"] = load("resources/Sprites/UI/Battle/spr_slice_o_0.png");
    TextureDB["spr_slice_o_1"] = load("resources/Sprites/UI/Battle/spr_slice_o_1.png");
    TextureDB["spr_slice_o_2"] = load("resources/Sprites/UI/Battle/spr_slice_o_2.png");
    TextureDB["spr_slice_o_3"] = load("resources/Sprites/UI/Battle/spr_slice_o_3.png");
    TextureDB["spr_slice_o_4"] = load("resources/Sprites/UI/Battle/spr_slice_o_4.png");
    TextureDB["spr_slice_o_5"] = load("resources/Sprites/UI/Battle/spr_slice_o_5.png");
    TextureDB["rightwide"] = load("resources/Sprites/UI/SpeechBubbles/rightwide.png");
    TextureDB["spr_gameoverbg_0"] = load("resources/Sprites/UI/spr_gameoverbg_0.png");
    TextureDB["kr"] = load("resources/Sprites/UI/kr.png");
    TextureDB["spr_hpname_0"] = load("resources/Sprites/UI/spr_hpname_0.png");
    TextureDB["GermanyR1"] = load("resources/Sprites/Germany/GermanyR1.png");
    TextureDB["missile"] = load("resources/Sprites/Germany/missile.png");
    TextureDB["red_missile"] = load("resources/Sprites/Germany/missile.png");
    SDL_SetTextureBlendMode(TextureDB["red_missile"], SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(TextureDB["red_missile"], 0xFF, 0, 0);
    TextureDB["knife"] = load("resources/Sprites/Germany/knife.png");
    TextureDB["G36"] = load("resources/Sprites/Germany/G36.png");
    TextureDB["bullet"] = load("resources/Sprites/Germany/bullet.png");
    TextureDB["red_knife"] = load("resources/Sprites/Germany/knife.png");
    SDL_SetTextureBlendMode(TextureDB["red_knife"], SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(TextureDB["red_knife"], 0xFF, 0, 0);
    TextureDB["blue_knife"] = load("resources/Sprites/Germany/knife.png");
    SDL_SetTextureBlendMode(TextureDB["blue_knife"], SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(TextureDB["blue_knife"], 0, 64, 0xFF);
    TextureDB["orange_knife"] = load("resources/Sprites/Germany/knife.png");
    SDL_SetTextureBlendMode(TextureDB["orange_knife"], SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(TextureDB["orange_knife"], 0xFF, 0xA5, 0);
    TextureDB["warning1"] = load("resources/Sprites/UI/warning1.png");
    TextureDB["warning2"] = load("resources/Sprites/UI/warning2.png");
    TextureDB["attackText"] = makeText(u8"*   德国球", 24, white);
    TextureDB["actText"] = makeText(u8"*   德国球", 24, white);
    TextureDB["mercyText"] = makeText(u8"*   饶恕", 24, white);
    TextureDB["*Text"] = makeText(u8"*   ", 24, white);
    TextureDB["*Red Bayberry"] = makeText(u8"*   杨梅", 24, white);
    TextureDB["*Chicken Soup"] = makeText(u8"*   (毒)鸡汤", 24, white);
    TextureDB["*California Prune"] = makeText(u8"*   加州西梅", 24, white);
    TextureDB["*Chocolate"] = makeText(u8"*   德福", 24, white);
    TextureDB["*Bird Jam"] = makeText(u8"*   鹰酱", 24, white);
    TextureDB["*Apple"] = makeText(u8"*   苹果", 24, white);
    TextureDB["*Sausage"] = makeText(u8"*   炭烧烤肠", 24, white);
    TextureDB["*Milk"] = makeText(u8"*   牛奶", 24, white);
    TextureDB["PAGE   1"] = makeText(u8"PAGE   1", 30, white);
    TextureDB["PAGE   2"] = makeText(u8"PAGE   2", 30, white);
    TextureDB["*Check"] = makeText(u8"*   检查", 24, white);
    TextureDB["CHARA   LV  19"] = makeText("WORLDBALL   LV  19", 24, white);
    TextureDB["miss"] = load("resources/Sprites/miss.png", {0xFF, 0, 0, 0xFF});
    TextureDB["RedHeart"] = load("resources/Sprites/ut-heart.png", {0xFF, 0, 0, 0xFF});
    TextureDB["BlueHeart"] = load("resources/Sprites/ut-heart.png", {0, 64, 0xFF, 0xFF});
    TextureDB["RedHeartBroken"] = load("resources/Sprites/ut-heart-broken.png", {0xFF, 0, 0, 0xFF});
    TextureDB["heartshard_0"] = load("resources/Sprites/UI/Battle/heartshard_0.png", {0xFF, 0, 0, 0xFF});
    TextureDB["heartshard_1"] = load("resources/Sprites/UI/Battle/heartshard_1.png", {0xFF, 0, 0, 0xFF});
    TextureDB["heartshard_2"] = load("resources/Sprites/UI/Battle/heartshard_2.png", {0xFF, 0, 0, 0xFF});
    TextureDB["heartshard_3"] = load("resources/Sprites/UI/Battle/heartshard_3.png", {0xFF, 0, 0, 0xFF});
    heartWidth = TextureDB.at("RedHeart")->w;
    heartHeight = TextureDB.at("RedHeart")->h;
    TextureDB["arena"] = makeArena(143, 154);
    TextureDB["menu"] = makeArena(516, 128);
    auto* target =
        SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 800, 600);
    check(target, "Create scene");
    TextureDB["Screen"] = target;
    SDL_SetTextureBlendMode(target, SDL_BLENDMODE_NONE);
}

void freeGraphics() {
    commands.clear();
    for (auto& slot : labels) {
        if (slot.image) SDL_DestroyTexture(slot.image);
        slot = {};
    }
    for (auto& item : TextureDB)
        if (item.second) SDL_DestroyTexture(item.second);
    TextureDB.clear();
    for (auto& item : fonts)
        if (item.second) TTF_CloseFont(item.second);
    fonts.clear();
}

void beginFrame() {
    commands.clear();
    lastAngle = Screen_Angle;
    shake = Shake_Lv > 0 ? rand() % Shake_Lv : 0;
}

void draw(SDL_Texture* texture, double x, double y, double w, double h) {
    if (!texture) return;
    commands.push_back(
        {texture, {float(x), float(y), float(w ? w : texture->w), float(h ? h : texture->h)}});
}
void fill(double x, double y, double w, double h, SDL_Color color) {
    if (w > 0 && h > 0) commands.push_back({nullptr, {float(x), float(y), float(w), float(h)}, color});
}

void drawMoving(SDL_Texture* image, Pose pose, Motion& motion, double scale, Point pivot) {
    const auto pos = pose.position;
    const auto prev = motion.previous.position;
    // Skip interpolation at spawn, after a gap, or when teleporting into a menu.
    const bool continuous =
        motion.lastTick == tick - 1 && std::abs(prev.x - pos.x) < 100 && std::abs(prev.y - pos.y) < 100;
    const float width = float(image->w * scale), height = float(image->h * scale);
    commands.push_back({image,
                        {float(pos.x), float(pos.y), width, height},
                        white,
                        {float(pivot.x * scale), float(pivot.y * scale)},
                        continuous ? motion.previous : pose,
                        pose,
                        true});
    motion = {pose, tick};
}
size_t drawCount() { return commands.size(); }

void renderFrame(double alpha, int fps) {
    auto* target = TextureDB.at("Screen");
    check(SDL_SetRenderTarget(renderer, target), "Set scene target");
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    for (const auto& cmd : commands) {
        auto rect = cmd.rect;
        if (!cmd.image) {
            const auto c = cmd.color;
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
            SDL_RenderFillRect(renderer, &rect);
        } else if (cmd.moving) {
            const auto a = cmd.from.position, b = cmd.to.position;
            rect.x = float(a.x + (b.x - a.x) * alpha);
            rect.y = float(a.y + (b.y - a.y) * alpha);
            const double angle = interpolateAngle(cmd.from.angle, cmd.to.angle, alpha);
            SDL_RenderTextureRotated(renderer, cmd.image, nullptr, &rect, angle, &cmd.pivot,
                                     SDL_FLIP_NONE);
        } else {
            SDL_RenderTexture(renderer, cmd.image, nullptr, &rect);
        }
    }
    auto* label =
        textTexture(Label::FPS, fps > 0 ? "FPS: " + std::to_string(fps) : "FPS: --", 24, white);
    const SDL_FRect stats{0, 0, float(label->w), float(label->h)};
    SDL_RenderTexture(renderer, label, nullptr, &stats);
    check(SDL_SetRenderTarget(renderer, nullptr), "Restore window target");
    int w = 0, h = 0;
    SDL_GetRenderOutputSize(renderer, &w, &h);
    if (w <= 0 || h <= 0) return;
    const float scale = min(w / 800.f, h / 600.f);
    const SDL_FRect dest{(w - 800 * scale) * 0.5f + shake, (h - 600 * scale) * 0.5f + shake, 800 * scale,
                         600 * scale};
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTextureRotated(renderer, target, nullptr, &dest,
                             interpolateAngle(lastAngle, Screen_Angle, alpha), nullptr, SDL_FLIP_NONE);
    check(SDL_RenderPresent(renderer), "Present frame");
}
