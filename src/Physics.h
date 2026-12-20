#pragma once
#include <array>
#include <cstddef>
#include <initializer_list>

struct Point {
    double x = 0, y = 0;
};

struct Bounds {
    double left, top, right, bottom;
    bool contains(Point p) const;
    bool overlaps(Bounds other) const;
};

// Game shapes have at most 14 vertices. Keep all storage inline.
class Polygon {
  public:
    Polygon() = default;
    Polygon(std::initializer_list<Point> vertices);
    bool contains(Point p) const;
    bool overlaps(Bounds rect) const;
    Point closest(Point p) const;
    void transform(const Polygon& base, Point pivot, double angle, double scale);
    bool empty() const { return count == 0; }

  private:
    std::array<Point, 16> points{};
    std::size_t count = 0;
    Bounds bounds{};
    void updateBounds();
};

Point CirclePointCalc(double radius, double angle, Point origin);
extern const Polygon knifeShape, missileShape, bulletShape;
