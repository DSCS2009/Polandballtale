#include "Game.h"

map<SDL_Keycode, bool> KeyBoard;
bool isMoving() {
    return KeyBoard[SDLK_UP] || KeyBoard[SDLK_DOWN] || KeyBoard[SDLK_LEFT] || KeyBoard[SDLK_RIGHT];
}

namespace {
void moveHeart() {
    static int jumpTicks = 0, fallTicks = 0;
    if (Pulling || HeartColor != 2) jumpTicks = fallTicks = 0;
    if (Pulling) {
        constexpr Point directions[]{{}, {0, -1}, {0, 1}, {-1, 0}, {1, 0}};
        HeartPoint.x += directions[PullDir].x * PullLv;
        HeartPoint.y += directions[PullDir].y * PullLv;
        if (tick - PullStart > PullTime) Pulling = false;
    } else if (!Talking) {
        if (HeartColor == 1) {
            if (KeyBoard[SDLK_UP]) HeartPoint.y -= CharaSpeed;
        } else {
            const double x = HeartPoint.x, y = HeartPoint.y + heartHeight;
            const bool grounded =
                !GameRect.Contains({x + heartWidth, y + 1}) && !GameRect.Contains({x, y + 1});
            if (grounded && !jumpTicks) {
                fallTicks = 0;
                if (KeyBoard[SDLK_UP]) jumpTicks = 1;
            }
            if (jumpTicks > 0 && KeyBoard[SDLK_UP] && jumpTicks <= 36) {
                HeartPoint.y -= min(50.0 / jumpTicks, CharaSpeed);
                ++jumpTicks;
            } else {
                jumpTicks = 0;
                if (!grounded) {
                    fallTicks = min(60, fallTicks + 1);
                    HeartPoint.y += 0.005 * fallTicks * fallTicks;
                }
            }
        }
        if (KeyBoard[SDLK_DOWN]) HeartPoint.y += CharaSpeed;
        if (KeyBoard[SDLK_LEFT]) HeartPoint.x -= CharaSpeed;
        if (KeyBoard[SDLK_RIGHT]) HeartPoint.x += CharaSpeed;
    }
    // Preserve the original bottom-center anchor, including for a rotated arena.
    const auto p = GameRect.Clamp({HeartPoint.x + 0.5 * heartWidth, HeartPoint.y + heartHeight});
    HeartPoint = {p.x - 0.5 * heartWidth, p.y - heartHeight};
}

void navigateFood(SDL_Keycode key) {
    int index = int(FoodPos(FoodPage, FoodPlace));
    if (key == SDLK_UP && FoodPlace >= 3) index -= 2;
    if (key == SDLK_DOWN && FoodPlace <= 2) index += 2;
    if (key == SDLK_LEFT || key == SDLK_RIGHT) {
        const int pages = int((FoodList.size() + 3) / 4);
        int col = (FoodPage - 1) * 2 + (FoodPlace - 1) % 2;
        col = (col + (key == SDLK_LEFT ? -1 : 1) + pages * 2) % (pages * 2);
        index = col / 2 * 4 + (FoodPlace - 1) / 2 * 2 + col % 2;
        if (index >= int(FoodList.size())) index = col / 2 * 4 + col % 2;
    }
    if (index >= 0 && index < int(FoodList.size())) {
        FoodPage = index / 4 + 1;
        FoodPlace = index % 4 + 1;
    }
}
void menuKey(SDL_Keycode key) {
    const bool confirm = key == SDLK_RETURN;
    if (!MenuStateTemp) {
        if (key == SDLK_LEFT || key == SDLK_RIGHT) {
            MenuState = (MenuState + (key == SDLK_LEFT ? 2 : 0)) % 4 + 1;
            playSound("menumove");
        } else if (confirm && (MenuState != 3 || !FoodList.empty())) {
            MenuStateTemp = 1;
            playSound("menuconfirm");
        }
        return;
    }
    if ((key == SDLK_X || key == SDLK_ESCAPE) &&
        (MenuStateTemp == 1 || (MenuState == 2 && MenuStateTemp == 2))) {
        --MenuStateTemp;
        if (!MenuStateTemp) SetMenuWords(MenuWords);
        playSound("menuconfirm");
        return;
    }
    if (!confirm) {
        if (MenuState == 3 && MenuStateTemp == 1) navigateFood(key);
        return;
    }
    if (MenuStateTemp == 1) {
        playSound("menuconfirm");
        if (MenuState == 1) KillerPlace = 665;
        if (MenuState == 3) {
            const auto index = FoodPos(FoodPage, FoodPlace);
            if (index >= FoodList.size()) return;
            const string food = FoodList[index];
            EatFood(food);
            SetMenuWords(FoodInfo.at(food));
            FoodList.erase(FoodList.begin() + index);
            FoodPlace = FoodPage = 1;
        }
        if (MenuState == 4) SetMenuWords(u8"但是好像并没有什么用......");
        MenuStateTemp = 2;
    } else if (MenuState == 1) {
        if (!AttackThingSetted) {
            AttackThingSetted = true;
            AttackThingSettedStart = tick;
        }
    } else if (MenuState == 2 && MenuStateTemp == 2) {
        SetMenuWords(u8"真的还有人在试图拯救这个世界啊，呵呵:)\n德国 ATK 5 DEF 10\n飞蛾扑火，击败他!");
        MenuStateTemp = 3;
    } else
        UpdateRound();
}
} // namespace

void UpdateHeartPoint() {
    HeartPoint = {147.0 + (MenuState - 1) * 140, 512};
    if (!MenuStateTemp) return;
    if (MenuState == 3 && MenuStateTemp == 1) {
        HeartPoint = {165.0 + 235 * ((FoodPlace - 1) % 2), 345.0 + 30 * ((FoodPlace - 1) / 2)};
    } else if (MenuStateTemp == 1 || (MenuState == 2 && MenuStateTemp == 2))
        HeartPoint = {155, 330};
    else
        HeartPoint = {-100, -100};
}
void UpdateGameEvent() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) quit = true;
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) KeyBoard.clear();
        if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) continue;
        const auto key = event.key.key;
        if (event.type == SDL_EVENT_KEY_UP) {
            KeyBoard.erase(key);
            continue;
        }
        if (event.key.repeat) continue;
        if (GameState == -1 && key == SDLK_RETURN)
            quit = true;
        else if (GameState == 2)
            menuKey(key);
        else if (GameState == 1) {
            KeyBoard[key] = true;
            if (Talking && TalkLen == TalkWords.size() && key == SDLK_RETURN) {
                ++AttackState;
                AttackStateStart = tick;
                Talking = false;
            }
        }
    }
    if (GameState == 1) moveHeart();
    if (GameState == 2) UpdateHeartPoint();
}
