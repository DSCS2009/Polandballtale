#include "Game.h"

void roundTwo(int stateTimeUsed) {
    int w, h;
    if (AttackState == 1) {
        gunRing(stateTimeUsed, 0.49, 11 * logicHz, false);
    } else if (AttackState == 2) {
        static vector<Spirit> orange_knives, knives;
        if (stateTimeUsed == 30) {
            for (int i = 1; i <= 7; i++) {
                for (int j = 1; j <= 20; j++) {
                    Spirit spi;
                    spi.SetHitBox(knifeShape);
                    spi.SetPicture(TextureDB.at("orange_knife"));
                    spi.SetDirection(180);
                    spi.SetPosition({334.0 + (i - 1) * 30, 293.0 + (j - 1) * 10});
                    spi.SetBaseDirection(180);
                    spi.SetSize(0.1);
                    orange_knives.emplace_back(spi);
                }
            }
        }
        if (stateTimeUsed % 3 == 0) {
            static int x;
            static bool fg_x;
            if (x < -10) fg_x = 1;
            if (x > 10) fg_x = 0;
            if (fg_x)
                x += 3;
            else
                x -= 3;
            Spirit spi;
            spi.SetHitBox(knifeShape);
            spi.SetPicture(TextureDB.at("knife"));
            spi.SetDirection(0);
            spi.SetBaseDirection(180);
            spi.SetPosition({335.0 + x, 293});
            spi.SetSize(0.05);
            knives.emplace_back(spi);
            spi.SetDirection(180);
            spi.SetBaseDirection(0);
            spi.SetPosition({476.0 - x, 293});
            knives.emplace_back(spi);
            spi.SetDirection(90);
            spi.SetBaseDirection(0);
            spi.SetPosition({335, 293.0 + x});
            knives.emplace_back(spi);
            spi.SetDirection(-90);
            spi.SetBaseDirection(180);
            spi.SetPosition({335, 447.0 - x});
            knives.emplace_back(spi);
        }
        bool hit = false;
        if (stateTimeUsed % 60 < 30) {
            for (auto& spi : orange_knives) {
                spi.Draw();
                if (!hit && !isMoving() && IsHit(spi)) hit = true;
            }
        }
        for (auto& spi : knives) {
            spi.Move(5.0);
            spi.Draw();
            if (IsHit(spi)) hit = true;
        }
        if (hit) SansHurt(5.0);
        if (stateTimeUsed >= 3 * logicHz) {
            orange_knives.clear();
            knives.clear();
            AttackState++;
            AttackStateStart = tick;
        }
    } else if (AttackState == 3) {
        if (tick - AttackStateStart == 1) {
            KeyBoard.clear();
            pullDown(true);
        }
        GameRect.SetDirection((tick - AttackStateStart) / 60.0 * 45.0);
        if (tick - AttackStateStart >= 60) {
            AttackState++;
            AttackStateStart = tick;
        }
    } else if (AttackState == 4) {

        static Spirit knives[9];
        constexpr const char* colors[] = {"knife", "blue_knife", "orange_knife", "red_knife"};
        constexpr double angles[] = {0, 45, 135};
        if (stateTimeUsed == 1) {
            for (int i = 0; i < 9; ++i) {
                auto& blade = knives[i];
                blade.SetHitBox(knifeShape);
                blade.SetPicture(TextureDB.at(colors[rand() % 4]));
                blade.SetDirection(angles[i / 3]);
                blade.SetBaseDirection(90);
                blade.SetPosition({i < 6 ? 228.0 : 576.0, 268.0 + (i % 3) * 30});
                blade.SetSize(0.15);
            }
            playSound("ES 13");
        }
        for (auto& blade : knives) {
            blade.Move(7);
            blade.SetDirection(blade.GetDirection() + rand() % 3 - 1);
            blade.Draw();
            applyKnifeDamage(blade);
        }
        if (stateTimeUsed >= 2 * logicHz) {
            AttackState++;
            AttackStateStart = tick;
        }
    } else if (AttackState == 5) {
        if (tick - AttackStateStart == 1) {
            KeyBoard.clear();
            pullDown(true);
        }
        GameRect.SetDirection(45.0 - (tick - AttackStateStart) / 60.0 * 45.0);
        if (tick - AttackStateStart >= 60) {
            AttackState++;
            AttackStateStart = tick;
        }
    } else if (AttackState == 6) {
        if (stateTimeUsed == 1) HeartColor = 1;
        draw(stateTimeUsed % 9 < 5 ? TextureDB.at("warning1") : TextureDB.at("warning2"), 335, 369);
        if (stateTimeUsed == 120) {
            AttackState++;
            AttackStateStart = tick;
        }
    } else if (AttackState == 7) {
        static Spirit missile[2];
        if (stateTimeUsed == 1) {
            pullDown(true);
            Shake_Lv = 100;
        }
        if (stateTimeUsed == 25) {
            Shake_Lv = 0;
            const double temp_pos[2][2] = {{50, 300}, {700, 365}};
            const double direct[2] = {180, 0};
            for (int i = 0; i < 2; i++) {
                missile[i].SetPosition({temp_pos[i][0], temp_pos[i][1]});
                missile[i].SetPicture(TextureDB.at("red_missile"));
                missile[i].SetDirection(direct[i]);
                missile[i].SetBaseDirection(-90);
                missile[i].SetHitBox(missileShape);
                w = TextureDB.at("missile")->w;
                h = TextureDB.at("missile")->h;
                missile[i].SetRotatePoint({0.5f * w, 0.5f * h});
                missile[i].SetSize(1.4);
            }
            playSound("ES 13");
        }
        if (stateTimeUsed >= 25) {
            for (int i = 0; i < 2; i++) {
                missile[i].Move(15);
                missile[i].Draw();
                if (IsHit(missile[i])) {
                    SansHurt(999.0);
                }
            }
        }
        if (stateTimeUsed >= 200) {
            AttackState++;
            AttackStateStart = tick;
        }
    } else if (AttackState > 7) {
        GameState = 2;
        SetMenuWords(MenuWords2_14[rand() % MenuWords2_14.size()]);
    }
}