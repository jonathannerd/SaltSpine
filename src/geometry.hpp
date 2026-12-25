#pragma once
#include "balance.hpp"
#include <algorithm>
#include <cmath>
namespace salt {
constexpr float pi = 3.14159265f, rad = pi / 180;
struct V {
    float x = 0, y = 0;
    V operator+(V b) const { return {x + b.x, y + b.y}; }
    V operator-(V b) const { return {x - b.x, y - b.y}; }
    V operator-() const { return {-x, -y}; }
    V operator*(float s) const { return {x * s, y * s}; }
    V operator/(float s) const { return *this * (1 / s); }
    V &operator+=(V v) { return *this = *this + v; }
    bool operator==(const V &b) const = default;
};
inline float dot(V a, V b) {
    return a.x * b.x + a.y * b.y;
}
inline float cross(V a, V b) {
    return a.x * b.y - a.y * b.x;
}
inline float len(V a) {
    return std::sqrt(dot(a, a));
}
inline V unit(V a, V fallback = {1, 0}) {
    float n = len(a);
    return n < .0001f ? fallback : a / n;
}
inline V perp(V v) {
    return {-v.y, v.x};
}
inline V dir(float a) {
    return {std::cos(a), std::sin(a)};
}
inline V turn(V v, float angle) {
    return v * std::cos(angle) + perp(v) * std::sin(angle);
}
inline float sat(float x) {
    return std::clamp(x, 0.f, 1.f);
}
inline V mix(V a, V b, float t) {
    return a + (b - a) * t;
}
inline V near(V a, V b, V p) {
    V v = b - a;
    return a + v * sat(dot(p - a, v) / std::max(.00001f, dot(v, v)));
}
inline float segment(V a, V b, V p) {
    return len(near(a, b, p) - p);
}
inline float distance(V a, V b, V c, V d) {
    float det = cross(b - a, d - c);
    if (std::abs(det) > .00001f) {
        float t = cross(c - a, d - c) / det, u = cross(c - a, b - a) / det;
        if (t >= 0 && t <= 1 && u >= 0 && u <= 1)
            return 0;
    }
    return std::min({segment(a, b, c), segment(a, b, d), segment(c, d, a), segment(c, d, b)});
}
inline float boundary(V p, float r) {
    return len({p.x / (width - r), p.y / (depth - r)});
}
inline V constrain(V p, float r) {
    return p / std::max(1.f, boundary(p, r));
}
inline V project(V v) {
    return {v.x, v.y * .75f};
}
struct Camera {
    V center{};
    float zoom = 1;
    V screen(V p) const { return V{640, 380} + project(p - center) * zoom; }
    V ground(V v) const {
        v = (v - V{640, 380}) / zoom;
        return center + V{v.x, v.y / .75f};
    }
};
struct Viewport {
    float scale;
    V edge;
    Viewport(float w, float h)
        : scale(std::max(.001f, std::min(w / 1280, h / 720))),
          edge((V{w, h} - V{1280, 720} * scale) * .5f) {}
    V design(V p) const { return (p - edge) / scale; }
    V aim(V mouse, Camera c, V p, V last) const {
        V m = design(mouse), a = c.ground(m) - p;
        if (m.x < 0 || m.x >= 1280 || m.y < 0 || m.y >= 720 || len(a) < 5)
            return last;
        return unit(a);
    }
};
} // namespace salt
