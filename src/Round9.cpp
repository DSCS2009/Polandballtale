#include "Game.h"

void roundNine() {
    int w, h;
    Talking = false;
    TalkRed = false;
    if (AttackState <= 13) {
        AttackState = 14;
    }
    if (AttackState == 14) {
        if (tick - AttackStateStart == 1) {
            pullDown(false);
        }
        if (tick - AttackStateStart == 0) {
            KeyBoard.clear();
        }
        if (tick - AttackStateStart >= 20 && tick - AttackStateStart <= 80) {
            static Spirit sp[2];
            if (tick - AttackStateStart == 20) {
                sp[0].SetPosition({312, 462});
                sp[1].SetPosition({355, 462});
                sp[0].SetPicture(TextureDB.at("missile"));
                sp[1].SetPicture(TextureDB.at("missile"));
                sp[0].SetDirection(90);
                sp[1].SetDirection(90);
                sp[0].SetHitBox(missileShape);
                sp[1].SetHitBox(missileShape);
                w = TextureDB.at("missile")->w;
                h = TextureDB.at("missile")->h;
                sp[0].SetRotatePoint({0.5f * w, 0.5f * h});
                sp[1].SetRotatePoint({0.5f * w, 0.5f * h});
                sp[0].SetSize(0.7);
                sp[1].SetSize(0.7);
            }

            sp[0].SetPosition({sp[0].GetPos().x, sp[0].GetPos().y - 10});
            sp[1].SetPosition({sp[1].GetPos().x, sp[1].GetPos().y - 10});
            sp[0].Draw();
            sp[1].Draw();
            if (IsHit(sp[0])) {
                SansHurt(5.0);
            }
            if (IsHit(sp[1])) {
                SansHurt(5.0);
            }
        }
        if (tick - AttackStateStart == 80.0) {
            AttackState = 15;
            AttackStateStart = tick;
        }
    }

    if (AttackState == 15) {
        const int age = tick - AttackStateStart;
        static Spirit missiles[2];
        if (age > 0) {
            auto* image = TextureDB.at("red_missile");
            for (int i = 0; i < 2; ++i) {
                auto& missile = missiles[i];
                if (age == 1) {
                    missile.SetPicture(image);
                    missile.SetDirection(90);
                    missile.SetHitBox(missileShape);
                    missile.SetRotatePoint({image->w * 0.5, image->h * 0.5});
                    missile.SetSize(0.7);
                }
                missile.SetPosition({312.0 + i * 43, -300.0 + age * 10});
                missile.Draw();
                if (IsHit(missile)) SansHurt(114514);
            }
        }
        spinningKnives(age, false, false);
        if (age >= 200) {
            AttackState = 16;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 16) {
        if (tick - AttackStateStart == 1) HeartColor = 1;
        draw((tick - AttackStateStart) % 9 < 5 ? TextureDB.at("warning1") : TextureDB.at("warning2"),
             335, 369);
        if (tick - AttackStateStart == 120) {
            AttackState = 17;
            AttackStateStart = tick;
        }
    }
    if (AttackState == 17) {
        static Spirit G36[2];
        static vector<Spirit> bullet;
        if (tick - AttackStateStart == 1) {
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
        }
        if ((tick - AttackStateStart) % 5 == 0) {
            Spirit spi;
            spi.SetDirection(135);
            spi.SetPicture(TextureDB.at("bullet"));
            spi.SetPosition({334, 305});
            spi.SetHitBox(bulletShape);
            spi.SetRotatePoint({0, 0});
            spi.SetSize(0.1);
            bullet.push_back(spi);
            spi.SetDirection(90);
            bullet.push_back(spi);
            spi.SetDirection(135);
            spi.SetPicture(TextureDB.at("bullet"));
            spi.SetPosition({334, 340});
            spi.SetHitBox(bulletShape);
            spi.SetRotatePoint({0, 0});
            spi.SetSize(0.1);
            bullet.push_back(spi);
            spi.SetDirection(90);
            bullet.push_back(spi);
        }
        draw((tick - AttackStateStart) % 9 < 5 ? TextureDB.at("warning1") : TextureDB.at("warning2"),
             335, 369);
        G36[0].Draw();
        G36[1].Draw();
        for (size_t i = 0; i < bullet.size(); i++) {
            bullet[i].Move(10);
            bullet[i].Draw();
            if (IsHit(bullet[i])) {
                SansHurt(5.0);
            }
        }
        if (tick - AttackStateStart == 75) {
            AttackState = 18;
            AttackStateStart = tick;
        }
    }
    if (AttackState > 17) {
        playMusic("1");
        GameState = 2;
        SetMenuWords(MenuWords2_14[rand() % MenuWords2_14.size()]);
    }
}
