#include "Physics.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

const Polygon knifeShape{{0, 54},   {20, 30},  {252, 16}, {253, 0},   {267, 0},   {266, 17}, {492, 23},
                         {626, 53}, {521, 81}, {263, 84}, {263, 108}, {251, 108}, {249, 85}, {21, 78}};
const Polygon missileShape{{1, 33}, {69, 14}, {176, 14}, {188, 24}, {187, 38}, {177, 49}, {54, 50}};
const Polygon bulletShape{{139, 0},    {189, 0}, {224, 27}, {320, 300}, {332, 975},
                          {175, 1000}, {0, 963}, {0, 351},  {29, 166},  {101, 21}};

namespace {
constexpr double radians = 3.14159265358979323846 / 180.0;
constexpr double epsilon = 1e-8;

// Clip the segment parameter interval to both axes, including grazing hits.
bool intersects(Point a, Point b, Bounds r) {
    double enter = 0, leave = 1;
    auto clip = [&](double start, double delta, double lo, double hi) {
        if (std::abs(delta) < epsilon) return start >= lo - epsilon && start <= hi + epsilon;
        double t0 = (lo - start) / delta, t1 = (hi - start) / delta;
        if (t0 > t1) std::swap(t0, t1);
        enter = std::max(enter, t0);
        leave = std::min(leave, t1);
        return enter <= leave + epsilon;
    };
    return clip(a.x, b.x - a.x, r.left, r.right) && clip(a.y, b.y - a.y, r.top, r.bottom);
}
} // namespace

Point CirclePointCalc(double radius, double angle, Point origin) {
    return {origin.x + radius * std::sin(angle * radians),
            origin.y - radius * std::cos(angle * radians)};
}

bool Bounds::contains(Point p) const {
    return p.x >= left - epsilon && p.x <= right + epsilon && p.y >= top - epsilon &&
           p.y <= bottom + epsilon;
}
bool Bounds::overlaps(Bounds r) const {
    return left <= r.right + epsilon && right >= r.left - epsilon && top <= r.bottom + epsilon &&
           bottom >= r.top - epsilon;
}

Polygon::Polygon(std::initializer_list<Point> vertices) : count(vertices.size()) {
    if (count > points.size()) throw std::length_error("Too many hitbox vertices");
    std::copy(vertices.begin(), vertices.end(), points.begin());
    updateBounds();
}
void Polygon::updateBounds() {
    bounds = {points[0].x, points[0].y, points[0].x, points[0].y};
    for (std::size_t i = 1; i < count; ++i) {
        const auto p = points[i];
        bounds.left = std::min(bounds.left, p.x);
        bounds.top = std::min(bounds.top, p.y);
        bounds.right = std::max(bounds.right, p.x);
        bounds.bottom = std::max(bounds.bottom, p.y);
    }
}
void Polygon::transform(const Polygon& base, Point pivot, double angle, double scale) {
    count = base.count;
    const double c = std::cos(angle * radians), s = std::sin(angle * radians);
    for (std::size_t i = 0; i < count; ++i) {
        const double x = base.points[i].x - pivot.x, y = base.points[i].y - pivot.y;
        points[i] = {(x * c - y * s + pivot.x) * scale, (x * s + y * c + pivot.y) * scale};
    }
    updateBounds();
}
bool Polygon::contains(Point p) const {
    if (!count || !bounds.contains(p)) return false;
    bool inside = false;
    Point a = points[count - 1];
    for (std::size_t i = 0; i < count; ++i) {
        const Point b = points[i];
        const double cross = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
        if (std::abs(cross) <= epsilon && (p.x - a.x) * (p.x - b.x) <= epsilon &&
            (p.y - a.y) * (p.y - b.y) <= epsilon)
            return true;
        if ((a.y > p.y) != (b.y > p.y) && ((cross > 0) == (b.y > a.y))) inside = !inside;
        a = b;
    }
    return inside;
}
bool Polygon::overlaps(Bounds r) const {
    if (!count || !bounds.overlaps(r)) return false;
    Point a = points[count - 1];
    for (std::size_t i = 0; i < count; ++i) {
        const auto b = points[i];
        if (r.contains(b) || intersects(a, b, r)) return true;
        a = b;
    }
    return contains({r.left, r.top});
}
Point Polygon::closest(Point p) const {
    if (!count || contains(p)) return p;
    double best = std::numeric_limits<double>::infinity();
    Point result = p, a = points[count - 1];
    for (std::size_t i = 0; i < count; ++i) {
        const auto b = points[i];
        const double dx = b.x - a.x, dy = b.y - a.y, length2 = dx * dx + dy * dy;
        const double t =
            length2 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length2, 0.0, 1.0) : 0;
        const Point q{a.x + t * dx, a.y + t * dy};
        const double d = (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y);
        if (d < best) {
            best = d;
            result = q;
        }
        a = b;
    }
    return result;
}
