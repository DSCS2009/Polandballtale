#pragma once
#include "Physics.h"
#include <SDL3/SDL.h>

struct Pose {
    Point position;
    double angle = 0;
};
struct Motion {
    Pose previous{};
    int lastTick = -2;
};

class Spirit {
  public:
    void SetPicture(SDL_Texture* image) { picture = image; }
    void SetHitBox(const Polygon& poly) {
        base = poly;
        dirty = true;
    }
    void SetDirection(double value) {
        if (pose.angle != value) {
            pose.angle = value;
            dirty = true;
        }
    }
    void SetSize(double value) {
        if (scale != value) {
            scale = value;
            dirty = true;
        }
    }
    void SetBaseDirection(double value) { offset = value; }
    void SetPosition(Point p) { pose.position = p; }
    void SetRotatePoint(Point p) {
        pivot = p;
        dirty = true;
    }
    double GetSize() const { return scale; }
    double GetDirection() const { return pose.angle; }
    Point GetPos() const { return pose.position; }
    SDL_Texture* GetPicture() const { return picture; }
    void Move(double speed) { SetPosition(CirclePointCalc(speed, pose.angle + offset, GetPos())); }
    void Draw();
    bool Contains(Point p) const;
    bool Overlaps(Bounds rect) const;
    Point Clamp(Point p) const;

  private:
    const Polygon& shape() const;
    Polygon base;
    mutable Polygon transformed;
    mutable bool dirty = true;
    Pose pose{};
    Motion motion{};
    Point pivot{};
    SDL_Texture* picture = nullptr;
    double offset = 0, scale = 1;
};
bool IsHit(const Spirit& sprite);
