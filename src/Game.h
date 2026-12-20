#pragma once
#include "Clock.h"
#include "Spirit.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

using std::map;
using std::max;
using std::min;
using std::string;
using std::vector;

inline constexpr auto GAME_VERSION = "beta1.0";
inline constexpr SDL_Color white{255, 255, 255, 255};
inline constexpr SDL_Color black{0, 0, 0, 255};

extern SDL_Window* screen;
extern SDL_Renderer* renderer;
extern bool quit;
extern double Screen_Angle;
extern int Shake_Lv;
extern map<string, SDL_Texture*, std::less<>> TextureDB;
extern int tick;
extern Point HeartPoint;
extern double CharaHP, CharaFakeHP, GermanyHP, CharaSpeed;
extern int heartWidth, heartHeight;
extern Spirit GameRect;
extern int DiedTime;
extern map<SDL_Keycode, bool> KeyBoard;
extern int MenuState, MenuStateTemp;
extern int GameState, GameRound, RoundStart;
extern double KillerPlace;
extern bool AttackThingSetted, Missing;
extern int MissStart, AttackThingSettedStart, MenuWordsStart, FoodPage, FoodPlace;
extern int HeartColor;
extern bool Hurting;
extern int DeathStart;
extern double HurtDamage;
extern int AttackState, AttackStateStart;
extern string MenuWords;
extern const vector<string> MenuWords2_14;
extern vector<string> FoodList;
extern map<string, string> FoodInfo;
extern string TalkWords;
extern int TalkStart;
extern size_t TalkLen;
extern bool Talking, TalkRed, Pulling;
extern int PullStart, PullLv, PullTime, PullDir;

void check(bool success, const string& operation);
void loadGraphics();
void freeGraphics();
void beginFrame();
void draw(SDL_Texture* texture, double x, double y, double w = 0, double h = 0);
void fill(double x, double y, double w, double h, SDL_Color color);
void drawMoving(SDL_Texture* texture, Pose pose, Motion& motion, double scale = 1, Point pivot = {});
void renderFrame(double alpha, int fps);
size_t drawCount();
enum class Label { Dialogue, Menu, Damage, Health, FPS, Count };
SDL_Texture* textTexture(Label slot, const string& text, int size, SDL_Color color, int wrap = 0);
SDL_Texture* typewriter(Label slot, const string& words, int start, size_t& length, bool red = false);

void initSound(bool offline);
void freeSound();
void playSound(const char* name);
void playMusic(const char* name);
void stopMusic();
bool checkOfflineAudio();
void initSave();
void saveDeaths();
void UpdateScreen();
void UpdateGameEvent();
void UpdateHeartPoint();
void UpdateYourTurn();
void UpdateGermanyTurn();
void UpdateTalking();
void roundOne(int timeUsed);
void roundTwo(int stateTimeUsed);
void roundsThreeToEight(int timeUsed, int stateTimeUsed);
void roundNine();
void applyKnifeDamage(const Spirit& blade);
void pullDown(bool sound);
void spinningKnives(int age, bool second, bool sound);
void commonAttack();
void gunRing(int age, double speed, int duration, bool singleDamage);
void SansHurt(double damage);
void UpdateRound();
void EatFood(const string& food);
void SetMenuWords(const string& words);
void UpdateMenuWords();
void setArena(bool menu);
bool isMoving();
inline size_t FoodPos(int page, int place) { return (page - 1) * 4 + place - 1; }
