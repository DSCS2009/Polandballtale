#include "Game.h"
#include <array>
#include <deque>

string TalkWords;
int TalkStart;
size_t TalkLen;
bool Talking, TalkRed, Pulling;
int PullStart, PullLv, PullTime, PullDir;

void UpdateTalking() {
    draw(TextureDB.at("rightwide"), 500, 85);
    draw(typewriter(Label::Dialogue, TalkWords, TalkStart, TalkLen, TalkRed), 527, 90);
}

namespace {
void finishTurn() {
    GameState = 2;
    Screen_Angle = 0;
    SetMenuWords(MenuWords2_14[rand() % MenuWords2_14.size()]);
}

Spirit coloredKnife() {
    Spirit knife;
    knife.SetBaseDirection(90);
    knife.SetHitBox(knifeShape);
    const char* colors[]{"knife", "blue_knife", "orange_knife"};
    knife.SetPicture(TextureDB.at(colors[rand() % 3]));
    knife.SetSize(0.08);
    return knife;
}

void spiralKnives(int age) {
    struct Entry {
        Spirit knife;
        int born;
    };
    static std::deque<Entry> knives;
    if (age == 1) knives.clear();
    while (!knives.empty() && tick - knives.front().born >= 300) knives.pop_front();
    if (rand() % 20 == 0) {
        auto knife = coloredKnife();
        knife.SetDirection(rand() % 30);
        knives.push_back({knife, tick});
    }
    for (auto& entry : knives) {
        const int elapsed = tick - entry.born;
        auto& knife = entry.knife;
        double delta = 0.6;
        if (elapsed >= 200)
            delta += rand() % 4;
        else if (elapsed >= 100)
            delta += rand() % 3;
        else if (elapsed >= 50)
            delta = rand() % 2 + 1;
        knife.SetDirection(knife.GetDirection() + delta);
        knife.Move(12);
        knife.Draw();
        applyKnifeDamage(knife);
    }
}

void fallingKnives(int age) {
    static vector<Spirit> knives;
    if (age == 1) {
        knives.clear();
        playSound("ES 13");
        pullDown(false);
    }
    if (age == 2 * logicHz) HeartColor = 1;
    if (age % 20 == 0 && rand() % 2) {
        auto knife = coloredKnife();
        knife.SetDirection(75 + rand() % 30);
        knife.SetPosition({300.0 + rand() % 200, 0});
        knives.push_back(knife);
        knife.SetPosition({0, 200.0 + rand() % 200});
        knife.SetDirection(-15 + rand() % 30);
        knives.push_back(knife);
        knife.SetPosition({0, 0});
        knife.SetDirection(30 + rand() % 30);
        knives.push_back(knife);
    }
    if (age > 20) GameRect.SetDirection(GameRect.GetDirection() + 30);
    knives.erase(
        std::remove_if(knives.begin(), knives.end(),
                       [](const Spirit& k) { return k.GetPos().y > 660 || k.GetPos().x > 860; }),
        knives.end());
    for (auto& knife : knives) {
        knife.Move(10);
        knife.Draw();
        applyKnifeDamage(knife);
    }
    if (age > 20 * logicHz) finishTurn();
}
} // namespace

// The original kept every shot in memory but simulated only the newest 200.
void gunRing(int age, double speed, int duration, bool singleDamage) {
    static std::array<Spirit, 60> guns;
    static std::deque<Spirit> bullets;
    if (age == 1) {
        bullets.clear();
        HeartColor = 1;
        for (int i = 0; i < 60; ++i) {
            auto& gun = guns[i];
            gun.SetDirection(i * 6);
            gun.SetPicture(TextureDB.at("G36"));
            gun.SetSize(0.2);
            gun.SetPosition(CirclePointCalc(400, i * 6, {394, 366}));
        }
        playSound("ES 167");
        playSound("ES 13");
    }
    if (age > 50) {
        const int first = int((age - 50) * speed) % 30;
        playSound("ES 169");
        for (int i = 0; i < 60; ++i) {
            guns[i].Draw();
            if ((i + 30 - first) % 30 >= 6) continue;
            if (bullets.size() == 200) bullets.pop_front();
            auto& shot = bullets.emplace_back();
            shot.SetDirection(i * 6 + 180);
            shot.SetPicture(TextureDB.at("bullet"));
            shot.SetHitBox(bulletShape);
            shot.SetSize(0.04);
            shot.SetPosition(CirclePointCalc(240, i * 6, {394, 366}));
        }
        bool hit = false;
        for (auto& shot : bullets) {
            shot.Move(rand() % 10 + 50);
            shot.Draw();
            if (IsHit(shot) && (!hit || !singleDamage)) {
                hit = true;
                SansHurt(5);
            }
        }
    }
    if (age >= duration) {
        bullets.clear();
        ++AttackState;
        AttackStateStart = tick;
    }
}

void roundsThreeToEight(int timeUsed, int stateTimeUsed) {
    const int type = (GameRound - 3) % 3;
    if (type == 0) {
        fallingKnives(timeUsed);
        return;
    }
    spiralKnives(timeUsed);
    if (type == 1) {
        if (timeUsed == 1) {
            AttackState = 14;
            AttackStateStart = tick;
        }
        commonAttack();
        if (AttackState >= 23) finishTurn();
    } else {
        Screen_Angle = stateTimeUsed * 3.0;
        gunRing(stateTimeUsed, 0.35, 4 * logicHz, true);
        if (AttackState > 1) finishTurn();
    }
}

void UpdateGermanyTurn() {
    const int age = tick - RoundStart, phase = tick - AttackStateStart;
    if (GameRound == 1)
        roundOne(age);
    else if (age <= 0)
        return;
    else if (GameRound == 2)
        roundTwo(phase);
    else if (GameRound <= 8)
        roundsThreeToEight(age, phase);
    else if (GameRound == 9)
        roundNine();
    else if (age > logicHz)
        finishTurn();
}
