#include "Game.h"
#include <sstream>

namespace {
void attack() {
    if (!AttackThingSetted) KillerPlace -= 4.5 + rand() % 100 / 100.0;
    if (KillerPlace < 143) {
        AttackThingSetted = false;
        Missing = true;
        MissStart = tick;
        UpdateRound();
        return;
    }
    const int age = tick - AttackThingSettedStart;
    draw(TextureDB.at("spr_target_0"), 149, 324, 498, 110);
    if (!AttackThingSetted || age < 2 * logicHz) {
        const bool blink = AttackThingSetted && tick % 10 >= 5;
        static Motion slider;
        drawMoving(TextureDB.at(blink ? "spr_targetchoice_1" : "spr_targetchoice_0"),
                   {{KillerPlace, 316}, 0}, slider);
    }
    if (!AttackThingSetted) return;
    if (age == 30) playSound("slice");
    if (age > 30 && age <= 60)
        draw(TextureDB.at("spr_slice_o_" + std::to_string((age - 31) / 5)), 389, 108);
    static string damageText;
    if (age == logicHz) {
        playSound("hitsound");
        Hurting = true;
        const double multiplier = (300.0 - std::abs(390 - KillerPlace)) / 300;
        HurtDamage = (rand() % 30 + 10) * multiplier;
        std::ostringstream text;
        text << std::floor(HurtDamage) << "(x" << std::floor(multiplier * 1000) / 1000 << ")";
        damageText = text.str();
    }
    if (age > logicHz && age < 2 * logicHz && Hurting) {
        auto* damage = textTexture(Label::Damage, damageText, 48, {217, 0, 0, 255});
        draw(damage, 378 + rand() % 5, 10 + rand() % 5);
        fill(300, 72, 20000.0 / 92, 20, {63, 63, 63, 255});
        const double hp = GermanyHP - (age - logicHz) * HurtDamage / logicHz;
        fill(298 + rand() % 5, 70 + rand() % 5, hp * 100 / 92, 20, {20, 255, 47, 255});
    }
    if (age > logicHz * 2) {
        Hurting = AttackThingSetted = false;
        GermanyHP -= HurtDamage;
        UpdateRound();
    }
}
} // namespace

void UpdateYourTurn() {
    if (MenuStateTemp == 0 || ((MenuState == 3 || MenuState == 4) && MenuStateTemp == 2) ||
        (MenuState == 2 && MenuStateTemp == 3)) {
        UpdateMenuWords();
    } else if (MenuState == 1 && MenuStateTemp == 1) {
        auto* label = TextureDB.at("attackText");
        draw(label, 185, 325);
        fill(205 + label->w, 330, 20000.0 / 92, 20, {63, 63, 63, 255});
        fill(205 + label->w, 330, GermanyHP * 100 / 92, 20, {20, 255, 47, 255});
    } else if (MenuState == 1)
        attack();
    else if (MenuState == 2)
        draw(TextureDB.at(MenuStateTemp == 1 ? "actText" : "*Check"), 185, 325);
    else if (MenuState == 3) {
        draw(TextureDB.at(FoodPage == 1 ? "PAGE   1" : "PAGE   2"), 464, 402);
        for (int i = 0; i < 4; ++i) {
            const size_t index = FoodPos(FoodPage, i + 1);
            if (index < FoodList.size())
                draw(TextureDB.at(FoodList[index]), 195 + (i % 2) * 235, 337 + (i / 2) * 33);
        }
    } else
        draw(TextureDB.at("mercyText"), 185, 325);
}
