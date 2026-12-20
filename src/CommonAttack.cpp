#include "Game.h"

namespace {
struct Lane {
    const char* texture;
    Point start;
    int dy;
    bool damaging = true;
};

// Each wave lasts one second. A null lane is empty. The last two red
// blades in the first pattern are intentional decoys from alpha 2.6.
constexpr Lane waves[2][3][4] = {{{{"red_knife", {405, 200}, 10}, {"blue_knife", {435, 200}, 10}},
                                  {{"blue_knife", {405, 200}, 10}, {"knife", {435, 200}, 10}},
                                  {{"red_knife", {405, 200}, -10},
                                   {"red_knife", {435, 200}, 10},
                                   {"red_knife", {405, 455}, 10, false},
                                   {"red_knife", {435, 455}, 10, false}}},
                                 {{{"blue_knife", {405, 200}, 10},
                                   {"blue_knife", {435, 200}, 10},
                                   {"blue_knife", {385, 455}, -10},
                                   {"blue_knife", {415, 455}, -10}},
                                  {{"orange_knife", {405, 200}, 10},
                                   {"blue_knife", {435, 200}, 10},
                                   {},
                                   {"red_knife", {415, 455}, -10}},
                                  {{"knife", {405, 200}, -10},
                                   {"knife", {435, 200}, 10},
                                   {"knife", {405, 455}, 10},
                                   {"knife", {435, 455}, -10}}}};
} // namespace

void applyKnifeDamage(const Spirit& blade) {
    if (!IsHit(blade)) return;
    auto* picture = blade.GetPicture();
    if (picture == TextureDB.at("blue_knife") && !isMoving()) return;
    if (picture == TextureDB.at("orange_knife") && isMoving()) return;
    SansHurt(picture == TextureDB.at("red_knife") ? 999 : 5);
}

void pullDown(bool sound) {
    HeartColor = 2;
    if (sound) playSound("snd_bell");
    Pulling = true;
    PullDir = 2;
    PullStart = tick;
    PullLv = 6;
    PullTime = 20;
}

void spinningKnives(int age, bool second, bool sound) {
    static Spirit sides[20], lanes[4];
    auto* image = TextureDB.at("knife");
    const int offset = min(age, 27) * 5;
    for (int i = 0; i < 20; ++i) {
        auto& blade = sides[i];
        if (!age) {
            blade.SetSize(0.07);
            blade.SetPicture(image);
            blade.SetHitBox(knifeShape);
            blade.SetDirection(i < 10 ? 0 : 180);
            blade.SetRotatePoint({image->w * 0.5, image->h * 0.5});
        }
        const double x = i < 10 ? 200 + offset : 612 - offset - blade.GetSize() * image->w;
        blade.SetPosition({x, 295.0 + (i % 10) * 15.5});
        blade.Draw();
        if (IsHit(blade)) SansHurt(5);
    }
    if (age < 20) return;
    const double nextAngle = ((age - 20) * 20 % 360) * (0.95 + (rand() % 1000) / 10000.0);
    for (auto& blade : sides) blade.SetDirection(nextAngle);
    const int phase = min(2, (age - 20) / 60);
    const int elapsed = min(59, age - 20 - phase * 60);
    if (sound && elapsed == 0) playSound("ES 13");
    for (int i = 0; i < 4; ++i) {
        const auto& lane = waves[second][phase][i];
        if (!lane.texture) continue;
        auto& blade = lanes[i];
        if (!elapsed) {
            blade.SetDirection(second && phase < 2 && i >= 2 ? -90 : 90);
            blade.SetHitBox(knifeShape);
            blade.SetPicture(TextureDB.at(lane.texture));
            blade.SetSize(0.2);
        }
        blade.SetPosition({lane.start.x, lane.start.y + elapsed * lane.dy});
        blade.Draw();
        if (lane.damaging) applyKnifeDamage(blade);
    }
}

void commonAttack() {
    int w, h;
    if (AttackState == 14) {
        if (tick - AttackStateStart == 0) {
            pullDown(true);
            Shake_Lv = 50;
        }
        if (tick - AttackStateStart == 0) {
            KeyBoard.clear();
        }

        Screen_Angle += 360.0 / 44.0;
        if (tick - AttackStateStart == 44) {
            Screen_Angle = 0.0;
            AttackState = 15;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 15) {
        static vector<Spirit> rows[2];
        if (tick == AttackStateStart) {
            for (auto& row : rows) row.clear();
        }
        if (tick - AttackStateStart == 0) {
            KeyBoard.clear();
            const int sz[3] = {25, 16, 8};
            for (int d = 0; d <= 1; d++) {
                double y = 320.0;
                for (int q = 1; q <= 3; q++) {
                    for (int i = 0; i <= sz[q - 1]; i++) {
                        Spirit nSpi;
                        nSpi.SetHitBox(knifeShape);
                        w = TextureDB.at("knife")->w;
                        h = TextureDB.at("knife")->h;
                        nSpi.SetRotatePoint({(double)w, (double)h});
                        nSpi.SetPicture(TextureDB.at("knife"));
                        if (d == 0)
                            nSpi.SetPosition({334.0 + 5 * i - w * 0.04, y + 5 * i - h * 0.04});
                        else
                            nSpi.SetPosition({476.0 - 5 * i - w * 0.04, y + 5 * i - h * 0.04});
                        nSpi.SetSize(0.04);
                        if (d == 0)
                            nSpi.SetDirection(-45);
                        else
                            nSpi.SetDirection(-135);
                        rows[d].push_back(nSpi);
                    }
                    y += 40;
                }
            }
        }
        {
            for (size_t i = 0; i < rows[0].size(); i++) {
                rows[0][i].Draw();

                if (IsHit(rows[0][i])) SansHurt(5.0);
            }
            for (size_t i = 0; i < rows[1].size(); i++) {
                rows[1][i].Draw();
                if (IsHit(rows[1][i])) SansHurt(5.0);
            }
        }
        if (tick - AttackStateStart == 0) {
            HeartColor = 1;
            playSound("snd_bell");
        }
        if (tick - AttackStateStart == 60) {
            AttackState = 16;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 16) {
        static vector<Spirit> knife;
        static Spirit G36[3];
        static vector<Spirit> bullet[3];
        if (tick == AttackStateStart) {
            knife.clear();
            for (auto& row : bullet) row.clear();
        }
        if (tick - AttackStateStart == 0) {
            KeyBoard.clear();
            const int sz[3] = {25, 16, 8};
            double y = 310.0;
            for (int q = 1; q <= 3; q++) {
                for (int i = 0; i <= sz[q - 1]; i++) {
                    Spirit nSpi;
                    nSpi.SetHitBox(knifeShape);
                    w = TextureDB.at("knife")->w;
                    h = TextureDB.at("knife")->h;
                    nSpi.SetRotatePoint({(double)w, (double)h});
                    nSpi.SetPicture(TextureDB.at("knife"));
                    nSpi.SetPosition({334.0 + 5 * i - w * 0.04, y + 5 * i - h * 0.04});
                    nSpi.SetSize(0.04);
                    nSpi.SetDirection(-45);
                    knife.push_back(nSpi);
                }
                y += 40;
            }

            w = TextureDB.at("G36")->w;
            h = TextureDB.at("G36")->h;
            for (int i = 0; i < 3; i++) {
                G36[i].SetDirection(i < 2 ? -90 : 0);
                G36[i].SetPicture(TextureDB.at("G36"));
                G36[i].SetRotatePoint({0.5 * w, 0.5 * h});
                G36[i].SetSize(0.2);
            }
            G36[0].SetPosition({220, 270});
            G36[1].SetPosition({220, 340});
            G36[2].SetPosition({360, 200});

            playSound("ES 167");
            playSound("ES 13");
        }
        const double bullet_pos[3][2] = {{324, 295}, {324, 373}, {370, 345}};
        if (tick - AttackStateStart == 40) {
            playSound("ES 169");
        }
        if (tick - AttackStateStart > 40) {
            for (int p = 0; p < 3; p++) {
                Spirit spi;
                spi.SetDirection(p == 2 ? 180 : 90);
                spi.SetPicture(TextureDB.at("bullet"));
                spi.SetPosition({bullet_pos[p][0] + rand() % 30, bullet_pos[p][1] + rand() % 30});
                spi.SetHitBox(bulletShape);
                spi.SetRotatePoint({0, 0});
                spi.SetSize(0.04);
                bullet[p].push_back(spi);
            }
            for (int p = 0; p < 3; p++) {
                for (size_t i = 0; i < bullet[p].size(); i++) {

                    bullet[p][i].SetPosition({(double)bullet[p][i].GetPos().x + (p < 2 ? 20 : 0),
                                              (double)bullet[p][i].GetPos().y + (p == 2 ? 20 : 0)});
                    bullet[p][i].Draw();
                    if (IsHit(bullet[p][i])) {
                        SansHurt(5.0);
                    }
                }
            }
        }
        for (size_t i = 0; i < knife.size(); i++) {
            knife[i].Draw();
            if (IsHit(knife[i])) SansHurt(5.0);
        }
        for (int i = 0; i < 3; i++) {
            G36[i].Draw();
        }
        if (tick - AttackStateStart == 90) {
            AttackState = 17;
            AttackStateStart = tick;
        }
    }

    // Allow a phase to enqueue the first frame of the next phase on the same tick.
    for (int phase : {17, 18}) {
        if (AttackState != phase) continue;
        const int age = tick - AttackStateStart;
        if (age == 0) {
            pullDown(true);
            Shake_Lv = phase == 17 ? 30 : 50;
            playSound("ES 13");
        }
        spinningKnives(age, phase == 18, true);
        if (age >= 200) {
            Shake_Lv = 0;
            ++AttackState;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 19) {
        if (tick - AttackStateStart == 0) HeartColor = 1;
        draw((tick - AttackStateStart) % 9 < 5 ? TextureDB.at("warning1") : TextureDB.at("warning2"),
             335, 369);
        if (tick - AttackStateStart == 120) {
            AttackState = 20;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 20) {
        static Spirit G36[2];
        static vector<Spirit> bullet;
        if (tick == AttackStateStart) bullet.clear();
        if (tick - AttackStateStart == 0) {
            G36[0].SetDirection(270);
            G36[0].SetPicture(TextureDB.at("G36"));
            G36[0].SetPosition({180, 350});
            G36[0].SetRotatePoint({0, 0});
            G36[0].SetSize(0.2);
            G36[1].SetDirection(270);
            G36[1].SetPicture(TextureDB.at("G36"));
            G36[1].SetPosition({180, 380});
            G36[1].SetRotatePoint({0, 0});
            G36[1].SetSize(0.2);
            playSound("ES 167");
            playSound("ES 13");
        }
        if (tick - AttackStateStart == 40) playSound("ES 169");
        if (tick - AttackStateStart > 40 && (tick - AttackStateStart) % 5 == 0) {
            Spirit spi;
            spi.SetDirection(90);
            spi.SetPicture(TextureDB.at("bullet"));
            spi.SetPosition({334, 305});
            spi.SetHitBox(bulletShape);
            spi.SetRotatePoint({0, 0});
            spi.SetSize(0.1);
            bullet.push_back(spi);
            spi.SetDirection(90);
            spi.SetPicture(TextureDB.at("bullet"));
            spi.SetPosition({334, 340});
            spi.SetHitBox(bulletShape);
            spi.SetRotatePoint({0, 0});
            spi.SetSize(0.1);
            bullet.push_back(spi);
        }
        draw((tick - AttackStateStart) % 9 < 5 ? TextureDB.at("warning1") : TextureDB.at("warning2"),
             335, 369);
        G36[0].Draw();
        G36[1].Draw();
        for (size_t i = 0; i < bullet.size(); i++) {
            bullet[i].SetPosition({bullet[i].GetPos().x + 10, bullet[i].GetPos().y});
            bullet[i].Draw();
            if (IsHit(bullet[i])) {
                SansHurt(5.0);
            }
        }
        if (tick - AttackStateStart == 90) {
            AttackState = 21;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 21) {
        if (tick - AttackStateStart == 0) {
            KeyBoard.clear();
            pullDown(true);
        }
        GameRect.SetDirection((tick - AttackStateStart) / 60.0 * 45.0);
        if (tick - AttackStateStart >= 60) {
            AttackState = 22;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 22) {
        static Spirit sp[8];
        if (tick - AttackStateStart == 0) {
            KeyBoard.clear();
            double temp_pos[8][2] = {{461, 219}, {432, 205}, {490, 276}, {434, 520},
                                     {227, 520}, {259, 238}, {520, 353}, {520, 400}};
            double direct[8] = {-45, -45, -45, 45, 135, -135, 0, 0};
            for (int i = 0; i < 8; i++) {
                sp[i].SetPosition({temp_pos[i][0], temp_pos[i][1]});
                sp[i].SetPicture(TextureDB.at("missile"));
                sp[i].SetDirection(direct[i]);
                sp[i].SetHitBox(missileShape);
                w = TextureDB.at("missile")->w;
                h = TextureDB.at("missile")->h;
                sp[i].SetRotatePoint({0.5f * w, 0.5f * h});
                sp[i].SetSize(0.7);
            }
            playSound("ES 167");
        }
        if ((tick - AttackStateStart) % 50 == 0) playSound("ES 13");
        if (GameRound == 1 || tick - AttackStateStart < 50) {
            sp[0].SetPosition({sp[0].GetPos().x - 10, sp[0].GetPos().y + 10});
        }
        if (tick - AttackStateStart >= 50) {
            sp[1].SetPosition({sp[1].GetPos().x - 10, sp[1].GetPos().y + 10});
            sp[2].SetPosition({sp[2].GetPos().x - 10, sp[2].GetPos().y + 10});
        }
        if (tick - AttackStateStart >= 100) {
            sp[3].SetPosition({sp[3].GetPos().x - 10, sp[3].GetPos().y - 10});
            sp[4].SetPosition({sp[4].GetPos().x + 10, sp[4].GetPos().y - 10});
        }
        if (tick - AttackStateStart >= 150) {
            sp[5].SetPosition({sp[5].GetPos().x + 10, sp[5].GetPos().y + 10});
            sp[6].SetPosition({sp[6].GetPos().x - 15, sp[6].GetPos().y});
            sp[7].SetPosition({sp[7].GetPos().x - 15, sp[7].GetPos().y});
        }
        for (int i = 0; i < 8; i++) {
            sp[i].Draw();
            if (IsHit(sp[i])) SansHurt(5.0);
        }
        if (tick - AttackStateStart >= 200) {
            AttackState = 23;
            AttackStateStart = tick;
        }
    }
}
