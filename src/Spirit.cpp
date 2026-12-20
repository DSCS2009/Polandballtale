#include "Game.h"

const Polygon& Spirit::shape() const {
    if (dirty) {
        transformed.transform(base, pivot, pose.angle, scale);
        dirty = false;
    }
    return transformed;
}

bool Spirit::Overlaps(Bounds r) const {
    const Point p = GetPos();
    return shape().overlaps({r.left - p.x, r.top - p.y, r.right - p.x, r.bottom - p.y});
}
bool Spirit::Contains(Point p) const { return shape().contains({p.x - GetPos().x, p.y - GetPos().y}); }
Point Spirit::Clamp(Point p) const {
    const auto local = shape().closest({p.x - GetPos().x, p.y - GetPos().y});
    return {local.x + GetPos().x, local.y + GetPos().y};
}

void Spirit::Draw() {
    if (!picture) return;
    drawMoving(picture, pose, motion, scale, pivot);
}

bool IsHit(const Spirit& sprite) {
    return sprite.Overlaps(
        {HeartPoint.x, HeartPoint.y, HeartPoint.x + heartWidth, HeartPoint.y + heartHeight});
}
