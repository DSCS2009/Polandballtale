#include "Game.h"

int tick = 0;
bool quit = false;
double Screen_Angle = 0;
int Shake_Lv = 0;
Point HeartPoint{394, 366};
double CharaHP = 92, CharaFakeHP = 92, GermanyHP = 200, CharaSpeed = 3;
Spirit GameRect;
int MenuState = 1, MenuStateTemp = 0;
int GameState = 1, GameRound = 1, RoundStart = 0;
double KillerPlace;
bool AttackThingSetted, Missing, Hurting;
int MissStart, AttackThingSettedStart, MenuWordsStart, DeathStart;
int FoodPage = 1, FoodPlace = 1, HeartColor = 1;
double HurtDamage;
int AttackState = 1, AttackStateStart = 0;
string MenuWords;
const vector<string> MenuWords2_14{u8"自  作  自  受", u8"依靠自由意志做的事无需谴责",
                                   u8"他冷冷地瞪着你 :)", u8"长廊中浮满了尘埃"};
vector<string> FoodList{"*Red Bayberry", "*Chicken Soup", "*California Prune", "*Chocolate",
                        "*Bird Jam",     "*Apple",        "*Sausage",          "*Milk"};
map<string, string> FoodInfo{
    {"*Red Bayberry", u8"在夏天吃一颗杨梅真是提神醒脑 ...... 你吃下了杨梅 你回复了 32.767 HP"},
    {"*Chicken Soup", u8"催逝员: 鸡汤来喽! 你喝了毒鸡汤 你恢复了 -9999 HP"},
    {"*California Prune", u8"来自美国加州的天然西梅 你吃下了加州西梅, 你恢复了 51.4 HP"},
    {"*Chocolate", u8"德福, 纵享丝滑 ~~~~~~~~~~ 你德福吃多了 你恢复了 1 HP 你的移动速度提升了"},
    {"*Bird Jam", u8"鹰酱: 为什么我总是被召唤出来的呀? 你吃下了鹰酱 你恢复了 ? HP"},
    {"*Apple", u8"An apple a day keeps the doctor away. 你吃下了苹果 你恢复了 9999 HP"},
    {"*Sausage", u8"你吃下了炭烧烤肠 你恢复了 +30% HP"},
    {"*Milk", u8"3.6g/100mL 蛋白质, 专属于你的珍贵 你恢复了 20 HP"},
};

void SansHurt(double damage) {
    damage *= 0.416666;
    if (CharaHP > damage)
        CharaHP -= damage;
    else if (CharaFakeHP > damage) {
        CharaFakeHP -= damage;
        CharaHP = 1;
    } else
        CharaHP = 0;
    static int lastSound = -1;
    if (lastSound != tick) playSound("snd_hurt1_c");
    lastSound = tick;
}

void setArena(bool menu) {
    auto* image = TextureDB.at(menu ? "menu" : "arena");
    if (GameRect.GetPicture() == image) return;
    const double w = image->w, h = image->h;
    GameRect.SetHitBox({{5, 5}, {w - 5, 5}, {w - 5, h - 5}, {5, h - 5}});
    GameRect.SetPosition(menu ? Point{136, 311} : Point{329, 289});
    GameRect.SetRotatePoint({w / 2, h / 2});
    GameRect.SetDirection(0);
    GameRect.SetPicture(image);
}

void UpdateRound() {
    AttackState = 1;
    RoundStart = AttackStateStart = tick;
    GameState = 1;
    ++GameRound;
    KeyBoard.clear();
    HeartPoint = {394, 366};
    Talking = Pulling = false;
    HeartColor = 1;
    Screen_Angle = 0;
    Shake_Lv = 0;
    MenuStateTemp = 0;
    setArena(false);
    SDL_SetWindowTitle(screen, (string(u8"波兰球传说 ") + GAME_VERSION +
                                u8"    设计者：MOTB晨曦    开发者：DSCS2009    回合 " +
                                std::to_string(GameRound))
                                   .c_str());
}
void EatFood(const string& food) {
    double restore = 0;
    if (food == "*Red Bayberry") {
        restore = 32.767;
        CharaSpeed += 0.2;
    } else if (food == "*Chicken Soup")
        restore = -9999;
    else if (food == "*California Prune")
        restore = 51.4;
    else if (food == "*Chocolate") {
        restore = 1;
        CharaSpeed += 1.5;
        playSound("SeaTea");
    } else if (food == "*Bird Jam")
        restore = rand() % 20 + 30;
    else if (food == "*Apple")
        restore = 9999;
    else if (food == "*Sausage")
        restore = 92 * 0.3;
    else if (food == "*Milk")
        restore = 20;
    restore = min(restore, 92 - CharaFakeHP);
    CharaHP += restore;
    CharaFakeHP += restore;
}

SDL_Texture* typewriter(Label slot, const string& words, int start, size_t& length, bool red) {
    const bool speech = slot == Label::Dialogue;
    const size_t limit = min(words.size(), size_t(max(0, tick - start)) * (speech ? 25 : 50) / logicHz);
    // Match the original byte timing, always stop at a UTF-8 boundary.
    while (length < limit) {
        const char first = words[length++];
        while (length < words.size() && (words[length] & 0xc0) == 0x80) ++length;
        if (first != ' ' && first != '\n') playSound(speech ? "v_sans" : "uifont");
    }
    const SDL_Color color = !speech ? white : red ? SDL_Color{196, 0, 0, 255} : black;
    return textTexture(slot, words.substr(0, length), speech ? 18 : 24, color, speech ? 196 : 470);
}

namespace {
size_t menuLength = 0;
void drawHud() {
    auto* name = TextureDB.at("CHARA   LV  19");
    auto* hp = TextureDB.at("spr_hpname_0");
    auto* kr = TextureDB.at("kr");
    draw(name, 137, 458);
    int x = 157 + name->w;
    draw(hp, x, 470);
    x += hp->w + 10;
    fill(x, 464, 100, 20, {191, 0, 0, 255});
    fill(x, 464, CharaFakeHP * 100 / 92, 20, {255, 0, 255, 255});
    fill(x, 464, CharaHP * 100 / 92, 20, {255, 255, 0, 255});
    draw(kr, x + 120, 470);
    const string text = std::to_string(int(std::ceil(CharaFakeHP))) + " / 92";
    draw(textTexture(Label::Health, text, 24,
                     CharaFakeHP == CharaHP ? white : SDL_Color{255, 0, 255, 255}),
         x + 140 + kr->w, 460);
}
void deathScene() {
    const int elapsed = tick - DeathStart;
    if (elapsed <= logicHz)
        draw(TextureDB.at("RedHeartBroken"), HeartPoint.x, HeartPoint.y);
    else if (elapsed <= logicHz * 2) {
        if (elapsed == logicHz + 1) playSound("heartsplosion");
        for (int i = 0; i < 4; ++i) {
            const double x = elapsed - logicHz + (i % 2 ? 20 : 0);
            const double y = (i % 2 ? 0.25 : 0.5) * (x - 5) * (x - 5) + 60;
            draw(TextureDB.at("heartshard_" + std::to_string(i)), HeartPoint.x + (i < 2 ? -x : x),
                 HeartPoint.y + y);
        }
    } else {
        if (elapsed == 2 * logicHz + 1) {
            playMusic("mus_gameover");
            SetMenuWords(string(u8"你的决心破碎了... 你可以的,再接再厉! By DSCS2009 "
                                u8"按[Enter]以退出...... Version ") +
                         GAME_VERSION);
        }
        UpdateMenuWords();
        draw(TextureDB.at("spr_gameoverbg_0"), 100, 100);
    }
}
} // namespace
void SetMenuWords(const string& words) {
    MenuWords = words;
    MenuWordsStart = tick;
    menuLength = 0;
}
void UpdateMenuWords() {
    draw(TextureDB.at("*Text"), 155, 325);
    draw(typewriter(Label::Menu, MenuWords, MenuWordsStart, menuLength), 187, 325);
}

// A tick records a scene once. The renderer can sample it zero or more times.
void UpdateScreen() {
    beginFrame();
    if (GameState != -1 && CharaHP <= 0) {
        Shake_Lv = 0;
        GameState = -1;
        DeathStart = tick;
        stopMusic();
        playSound("heartbeatbreaker");
        saveDeaths();
    }
    setArena(GameState == 2);
    UpdateGameEvent();
    if (GameState == -1) {
        deathScene();
        return;
    }
    CharaFakeHP = max(CharaHP, CharaFakeHP);
    if (CharaFakeHP > CharaHP && (tick % logicHz == 0 || (CharaFakeHP - CharaHP > 10 && tick % 40 == 0)))
        CharaFakeHP = max(CharaHP, CharaFakeHP - 1);

    const double bob = (30 - std::abs(tick % 60 - 30)) * 0.1;
    const bool shake = Hurting && tick % 6 == 0;
    draw(TextureDB.at("GermanyR1"), 325 + (shake ? rand() % 20 : 0),
         70 + bob + (shake ? rand() % 20 : 0), 150, 150 - bob);
    if (Missing && tick - MissStart > logicHz / 2) Missing = false;
    if (Missing) draw(TextureDB.at("miss"), 335, 80);
    GameRect.Draw();
    drawHud();
    if (GameState == 1)
        UpdateGermanyTurn();
    else
        UpdateYourTurn();

    static Motion heart;
    drawMoving(TextureDB.at(HeartColor == 2 ? "BlueHeart" : "RedHeart"), {HeartPoint, 0}, heart);
    constexpr const char* buttons[4][2] = {{"fightbt_0", "fightbt_1"},
                                           {"actbt_0", "actbt_1"},
                                           {"itembt_0", "itembt_1"},
                                           {"mercybt_0", "mercybt_1"}};
    for (int i = 0; i < 4; ++i)
        draw(TextureDB.at(buttons[i][GameState == 2 && MenuState == i + 1]), 137 + i * 140, 500);
}
