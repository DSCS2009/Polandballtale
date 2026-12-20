#include "Game.h"
namespace {
void startDialogue(const string& words) {
    TalkWords = words;
    TalkStart = tick;
    TalkLen = 0;
    KeyBoard.clear();
}
} // namespace
void roundOne(int timeUsed) {
    if (timeUsed == 0) {
        HeartPoint = {394, 366};
        KeyBoard.clear();
    }
    Talking = false;
    TalkRed = false;
    static const string talk[] = {"",
                                  u8"*   我竟还以为你会忏悔",
                                  u8"*   但我早就料到\n      你不是这种人",
                                  u8"*   我的兄弟, 我的朋友",
                                  u8"*   无一例外......",
                                  u8"*   今天本应是\n      美好的一天",
                                  u8"*   鸟儿本应在歌唱,",
                                  u8"*   国家球们本应\n      在欢笑.....\n      ......期待着他们的未来",
                                  u8"*   不管是八旬老人,\n*   还是懵懂孩童,\n*   雄心壮志的青年......",
                                  u8"*   又还是我?",
                                  u8"*   但现在.....",
                                  u8"*   我们还有什么\n      未  来  可  言  呢  ?",
                                  u8"*   在这样的一天里, 像你这样的孩子......",
                                  u8"*   应  当  在  我  们  共  同  的  仇  恨  里  负  荆  请  罪"};

    static const string retries[] = {
        "", u8"*   ??你™ 怎 么 又来了? 没玩够么?",
        u8"*   一, 二, 看 来 在 那 第 四 面 墙 后 面 的 你 很 喜 欢  折  磨  人  呀?",
        u8"*   一, 二, 三, 这 真 的 很 好 玩 么 ? Are you thinking about other's feeling?",
        u8"*   hh...... 这位将死之人又双叒叕来了?"};
    if (DiedTime > 0 && AttackState == 2) {
        AttackState = 14;
        AttackStateStart = tick;
    }
    if (AttackState <= 13) {
        Talking = true;
        TalkRed = DiedTime >= 2 || AttackState == 11 || AttackState == 13;
        if (tick == AttackStateStart)
            startDialogue(DiedTime ? retries[min(DiedTime, 4)] : talk[AttackState]);
        UpdateTalking();
    }
    commonAttack();
    if (AttackState == 23) {
        Talking = true;
        TalkRed = true;
        if (tick - AttackStateStart == 0) {
            startDialogue(u8"*   没死? 那没事了... 你很快就要像落叶一样随风飘荡,然 后 变 成\n\"灰 烬\"");
        }
        UpdateTalking();
    }
    if (AttackState > 23) {
        playMusic("1");
        GameState = 2;

        SetMenuWords(u8"最后的战争打响了......");
    }
}
