#pragma once

enum class Mode { Play, Mute, Smoke, Test, DisplayTest };
class Runtime {
  public:
    void start(Mode mode);
    ~Runtime();
    Runtime() = default;
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;

  private:
    bool sdl = false, ttf = false;
};
