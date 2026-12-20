#include "Game.h"
#include <SDL3_mixer/SDL_mixer.h>
#include <array>
#include <cstring>

namespace {
MIX_Mixer* mixer = nullptr;
MIX_Track* music = nullptr;
map<string, MIX_Audio*, std::less<>> audio;
std::array<MIX_Track*, 16> channels{};
bool initialized = false;
bool memoryMixer = false;

void loadClip(const char* name, const string& path, bool decode) {
    audio[name] = MIX_LoadAudio(mixer, path.c_str(), decode);
    check(audio[name], path);
}
} // namespace

void initSound(bool offline) {
    memoryMixer = offline;
    if (!offline) check(SDL_InitSubSystem(SDL_INIT_AUDIO), "Audio driver");
    check(MIX_Init(), "SDL_mixer");
    initialized = true;
    // Offline tests mix directly into a memory buffer, with no playback device.
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, 44100};
    mixer = offline ? MIX_CreateMixer(&spec)
                    : MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    check(mixer, "Create mixer");
    music = MIX_CreateTrack(mixer);
    check(music, "Create music track");
    for (auto& track : channels) {
        track = MIX_CreateTrack(mixer);
        check(track, "Create sound track");
    }
    loadClip("1", "resources/Audio/mus_Steel_Ambition(V6).ogg", false);
    loadClip("mus_gameover", "resources/Audio/mus_gameover.ogg", false);
    for (auto name :
         {"slice", "menumove", "menuconfirm", "hitsound", "heartbeatbreaker", "heartsplosion", "SeaTea",
          "snd_hurt1_c", "snd_b", "snd_bell", "ES 13", "ES 167", "ES 168", "ES 169"}) {
        loadClip(name, string("resources/Sounds/") + name + ".wav", true);
    }
    loadClip("v_sans", "resources/Sounds/Voices/v_sans.wav", true);
    loadClip("uifont", "resources/Sounds/Voices/uifont.wav", true);
}

void freeSound() {
    if (!initialized) return;
    if (mixer) MIX_DestroyMixer(mixer); // also owns its tracks
    mixer = nullptr;
    music = nullptr;
    channels.fill(nullptr);
    for (auto& entry : audio)
        if (entry.second) MIX_DestroyAudio(entry.second);
    audio.clear();
    MIX_Quit();
    initialized = false;
}

void playSound(const char* name) {
    if (!mixer) return;
    for (auto* channel : channels) {
        if (MIX_TrackPlaying(channel)) continue;
        MIX_SetTrackGain(channel, std::strcmp(name, "snd_hurt1_c") == 0 ? 50.f / 128 : 1.f);
        if (MIX_SetTrackAudio(channel, audio.at(name))) MIX_PlayTrack(channel, 0);
        break;
    }
}
void stopMusic() {
    if (music) MIX_StopTrack(music, 0);
}
void playMusic(const char* name) {
    if (!music) return;
    stopMusic();
    MIX_SetTrackGain(music, std::strcmp(name, "1") == 0 ? 60.f / 128 : 100.f / 128);
    if (MIX_SetTrackAudio(music, audio.at(name)) && MIX_PlayTrack(music, 0))
        MIX_SetTrackLoops(music, -1);
}
bool checkOfflineAudio() {
    if (!memoryMixer || !mixer) return false;
    playMusic("1");
    playSound("snd_b");
    std::array<float, 8192> buffer{};
    const int bytes = MIX_Generate(mixer, buffer.data(), int(sizeof(buffer)));
    stopMusic();
    return bytes > 0 && std::any_of(buffer.begin(), buffer.end(), [](float x) { return x != 0; });
}
