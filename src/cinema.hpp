#pragma once
#include "paint.hpp"
#include "rlgl.h"

namespace salt::film {
// All shots use the same 1280 x 720 stage as the menus. Local transforms let
// the captain, rigging and loose cargo move independently on a rolling deck.
struct Frame {
    Frame(V p, float scale = 1, float angle = 0) {
        rlPushMatrix();
        rlTranslatef(p.x, p.y, 0);
        rlRotatef(angle, 0, 0, 1);
        rlScalef(scale, scale, 1);
    }
    ~Frame() { rlPopMatrix(); }
};
inline float ease(float a, float b, float t) {
    float u = sat((t - a) / (b - a));
    return u * u * (3 - 2 * u);
}
inline Color blend(Color a, Color b, float t) {
    return ColorLerp(a, b, sat(t));
}
constexpr Color hull = rgb(0x783c38), timber = rgb(0xb96342), cedar = rgb(0xe69654),
                coral = rgb(0xfc6545), foam = rgb(0xddffed), sailBlue = rgb(0x3450b8);
inline void beam(V a, V b, float w, Color c) {
    limb(a, b, w + 2, w + 2, ink);
    limb(a, b, w, w, c);
}
void crate(V p, float r, float angle = 0);
void spray(V p, float size, float t);
} // namespace salt::film
