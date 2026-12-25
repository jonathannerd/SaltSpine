#include "paint.hpp"
namespace salt {
namespace {
using enum Mode;
void coral(V p, float r, float sign) {
    V a = p + V{sign * .16f, -1} * r;
    for (int pass : {0, 1}) {
        Color c = pass ? rgb(0xf46230) : ink;
        float w = r * (pass ? .11f : .2f);
        limb(p, a, w * 1.2f, w, c);
        limb(mix(a, p, .42f), a + V{.38f, -.12f} * r, w, w * .66f, c);
        limb(mix(a, p, .6f), a + V{-.35f, .19f} * r, w, w * .76f, c);
    }
    stroke(p, a, 1.6f, rgb(0xffc155));
}
void plate(V p, float w, float h, Color top, Color lit, Color shade) {
    V a = p + V{-w, 0}, b = p + V{-w * .59f, -h * .86f}, c = p + V{.27f * w, -h},
      d = p + V{w, -h * .22f}, e = p + V{w * .74f, h * .55f}, f = p + V{0, h * .8f},
      z = p + V{-.86f * w, h * .45f};
    quad(a, b, c, d, ink);
    quad(a, d, e, z, ink);
    tri(z, f, e, ink);
    auto in = [&](V v) { return mix(v, p, .13f); };
    quad(in(a), in(b), in(c), in(d), top);
    quad(in(a), in(d), in(e), in(z), shade);
    tri(in(a), in(z), p, top);
    tri(in(b), in(c), p, lit);
    taper(in(a), in(b), w * .09f, 0, lit);
    taper(in(c), in(d), 1.4f, 0, cream);
}
void paw(V a, V b, V c, float w, Color skin, float sign) {
    limb(a, b, w, w * .61f, ink);
    limb(b, c, w * .62f, w * .49f, ink);
    limb(a, b, w - 2.6f, w * .49f, skin);
    limb(b, c, w * .45f, w * .33f, skin);
    taper(a - V{w * .62f, 0}, b - V{w * .33f, 0}, w * .18f, .4f, rgb(0x81b9bf));
    oval(c, w * .79f, w * .4f, ink);
    for (int i = -1; i <= 1; ++i) {
        V toe = c + V{(i * .39f + sign * .17f) * w, 0};
        taper(toe - V{0, w * .21f}, toe + V{sign * 4, w * .28f}, w * .18f, 0, cream);
    }
}
} // namespace
void Paint::titan(const Enemy &e, V p) {
    bool boss = e.type == King;
    float size = boss ? 1.f : .62f;
    V f = project(e.face), side = project(perp(e.face)), up{0, -1};
    float flip = f.x >= 0 ? 1 : -1, walk = std::sin(e.gait);
    float wind = e.mode == Wind ? sat(e.age / 33.f) : 0;
    auto death = e.defeat(alpha);
    float down = e.mode == Down ? .86f : death.fold;
    float rush = e.charging() ? 1 : 0;
    float sway = std::sin(time * 2.7f) + 2 * std::cos(e.gait * 2);
    sway *= 1 - death.fold;
    float rise = boss && e.mode == Enter ? 36 * (1 - sat(e.age / 130.f)) : 0;
    V hip = p + up * ((54 + sway - 29 * down - rise) * size) - f * (33 * size);
    V shoulder = hip + f * (72 * size) + up * ((6 - 15 * wind - 17 * down - 8 * rush) * size);
    V neck = shoulder + f * (29 * size);
    float shove = e.move == Shove && e.mode == Commit ? std::sin(pi * e.age / e.duration) : 0;
    V head =
        neck + f * ((25 + 29 * shove) * size) + up * ((-10 - 9 * rush - 6 * wind + 7 * shove) * size);
    head += up * (death.recoil * 22 + 11 * death.fold);
    if (e.move == Shove)
        head += side * (wind * 19);
    Color skin = boss ? rgb(0x3a5974) : rgb(0x884550);
    Color top = e.flash > 3 ? bone : boss ? rgb(0x3c6688) : rgb(0xc15a37);
    Color lit = boss ? rgb(0x71acbc) : rgb(0xffab4b);
    Color shade = boss ? rgb(0x253651) : rgb(0x643149);
    auto legs = [&](float s) {
        for (int j : {1, -1}) {
            V a = (j == 1 ? shoulder : hip) + side * (s * 32 * size);
            float tap = j == 1 && s == flip && e.mode == Wind
                            ? std::max(0.f, std::sin(e.age * pi / 22)) * wind
                            : 0;
            V foot = p + (f * (j * 48 + walk * s * j * 16 - tap * 15) + side * (s * 36) +
                          up * (tap * 14 + 8 * std::max(0.f, s * j * std::cos(e.gait)) * (1 - down))) *
                             size;
            foot += f * (j * 13 * death.fold) + side * (s * 9 * death.fold);
            V knee = mix(a, foot, .59f) + f * (j * 10 * size);
            paw(a, knee, foot, 22 * size, s == flip ? skin : shade, flip);
        }
    };
    auto tail = [&]() {
        V club = hip + project(e.tail) * (boss ? 124 : 52) +
                 up * ((boss ? -22 : -8) + std::sin(time * 3) * 5);
        if (e.sweeping())
            club = mix(club, p + project(e.tail) * (patterns[e.move].length - clubRadius) + up * 27,
                       e.sweepReach(e.age + alpha - 1));
        if (e.mode == Dead)
            club.y = std::lerp(club.y, p.y, down) - death.tail;
        V last = hip;
        for (int i = 1; i <= 13; ++i) {
            float u = i / 13.f;
            V to = mix(hip, club, u) + project(e.tail) * (std::sin(pi * u) * 29 * size) +
                   V{0, u * (1 - u) * 31};
            float w = (25 - 18 * u) * size;
            limb(last, to, w + 2, w + 1, ink);
            taper(last, to, w, w - 1, skin);
            if (i % 2)
                taper(last + up * w * .7f, to - up * w * .7f, 3, 1, lit);
            last = to;
        }
        if (boss) {
            plate(club, 33, 28, rgb(0xcfaf90), cream, rgb(0x7b7580));
            for (int i = 0; i < 7; ++i) {
                V n = dir(i * 2 * pi / 7);
                taper(club + n * 19, club + n * 36, 6, 0, ink);
                taper(club + n * 20, club + n * 34, 4, 0, cream);
            }
            for (int i = 0; i < 3; ++i) {
                V m = club + V{float(i * 10 - 12), float(-7 + i * 4)};
                disk(m, 7, ink);
                disk(m, 5, cream);
                disk(m, 2, shade);
            }
        }
    };
    auto skull = [&]() {
        limb(shoulder, head, 34 * size, 26 * size, ink);
        limb(shoulder, head, 29 * size, 21 * size, skin);
        if (boss) {
            for (int k = 0; k < 3; ++k) {
                V pos = mix(shoulder, head, .05f + .24f * k) + up * 12;
                plate(pos, 19 - k * 2, 15, top, lit, shade);
            }
        }
        if (!boss) {
            V frill = head - f * 19 + up * 23;
            for (int i = -4; i <= 4; ++i) {
                V v = dir(-pi * .5f + i * .36f);
                float r = i == 2 ? 31 : 46;
                taper(frill + v * 19, frill + v * (r + 10), 9, 0, ink);
                taper(frill + v * 19, frill + v * (r + 7), 6, 0, cream);
            }
            oval(frill, 39, 36, ink);
            oval(frill, 36, 33, rgb(0x993940));
            oval(frill, 30, 29, rgb(0xe8773d));
            for (int i = -3; i <= 3; ++i) {
                V v = dir(-pi * .5f + i * .46f);
                taper(frill + v * 29, frill, 6, 1, i == 2 ? ink : rgb(0xffce66));
            }
        }
        V jaw = head + f * (32 * size) - up * ((8 + 7 * wind) * size);
        limb(head - up * 7, jaw, 18 * size, 9 * size, ink);
        taper(head - up * 10, jaw, 12 * size, 6 * size, lit);
        limb(head, head + f * (32 * size), 27 * size, 16 * size, ink);
        limb(head, head + f * (32 * size), 24 * size, 13 * size, top);
        plate(head + up * 15 * size, 27 * size, 18 * size, top, lit, shade);
        V snout = head + f * 37 * size;
        V beak = snout + f * 8 * size - up * 8 * size;
        taper(snout - f * 7 * size + up * 7 * size, beak - up * 5, 11 * size, 2, ink);
        taper(snout - f * 7 * size + up * 6 * size, beak - up * 3, 8 * size, 1, cream);
        disk(snout + up * 5, 2, ink);
        taper(head + side * (flip * 14 * size) - up * 12 * size, snout - up * 5 * size, 2, 0, ink);
        for (int s : {-1, 1}) {
            if (s * flip < 0 && std::abs(f.x) > .64f)
                continue;
            V eye = head + side * (s * 21 * size) + f * 13 * size;
            if (death.t > .55f)
                stroke(eye - V{5, 0}, eye + V{5, 1}, 2.6f, ink);
            else {
                disk(eye, 8 * size, ink);
                disk(eye, 4.6f * size, sun);
                disk(eye + f * 1.5f, 2 * size, ink);
            }
            taper(eye - f * 13 * size + up * 12 * size, eye + f * 13 * size + up * 3 * size, 6 * size, 0,
                  lit);
            V horn = eye + up * 11 * size;
            V point = horn + f * (boss ? 12 : 39) + up * (boss ? 9 : 26);
            taper(horn, point, 8, 0, ink);
            taper(horn, point - f * 3, 5.8f, 0, cream);
        }
    };
    if (f.y < 0)
        skull();
    else
        tail();
    legs(-flip);
    limb(hip, shoulder, 56 * size, 51 * size, ink);
    limb(hip, shoulder, 51 * size, 46 * size, skin);
    legs(flip);
    V back = mix(hip, shoulder, .47f) + up * (24 * size);
    if (e.mode == Shed)
        back += V{std::sin(e.age * .8f) * 4, 0};
    // Project the rows of scutes onto the domed back, from far rim to near rim.
    for (int row = -2; row <= 2; ++row) {
        for (int i = -2; i <= 2; ++i) {
            if (std::abs(row) == 2 && std::abs(i) == 2)
                continue;
            float x = i * .43f + (row % 2 ? .18f : 0), y = row * .44f;
            V tile =
                back + V{x * size * (42 + 37 * std::abs(f.x)), y * size * (36 + 22 * std::abs(f.y))};
            tile.y += size * (x * x * 24 + y * y * 15);
            bool crack = boss && !i && !row;
            if (e.open)
                tile.y -= (crack ? 3 : 12) * size;
            if (boss && e.phase && row == -2)
                continue;
            if (boss && ((i + row + 5) % 3 == 0))
                coral(tile, 29 - i * 4, flip);
            float w = (27 - 2 * std::abs(row)) * size;
            plate(tile, w, (24 - 2 * std::abs(i)) * size, crack && e.open ? red : top, lit, shade);
        }
    }
    if (f.y < 0)
        tail();
    else
        skull();
    if (boss) {
        V focus = back + V{0, 2};
        plate(focus, 24, 21, e.open ? rgb(0xfd6a36) : top, lit, shade);
        Color seam = e.open ? bone : sun;
        V a = focus + V{-6, -21}, b = focus + V{-10, -6}, c = focus + V{4, -4}, d = focus + V{-2, 12};
        taper(a, b, 2, 3, seam);
        taper(b, c, 3, 2, seam);
        taper(c, d, 3, 1, seam);
        taper(c, focus + V{14, -13}, 2, 0, seam);
        taper(b, focus + V{-19, -1}, 1.5f, 0, seam);
        if (e.open) {
            taper(d, focus + V{-17, 28}, 3, 0, mint);
            taper(c, focus + V{34, -28}, 3, 0, mint);
            taper(b, focus + V{-45, -7}, 3, 0, mint);
            disk(c, 6, bone);
        }
    }
}
void Paint::runner(const Enemy &e, V p) {
    V up{0, -1}, f = project(e.face), side = project(perp(e.face));
    float flip = f.x >= 0 ? 1 : -1, swollen = e.mode == Wind ? sat(e.age / 70.f) : 0;
    auto death = e.defeat(alpha);
    float fall = e.mode == Down ? 1 : death.fold;
    V hip = p + up * (38 + 3 * std::sin(e.gait * 2) - fall * 25);
    V breast = hip + f * 20;
    V throat = breast + f * 9 + up * (18 - fall * 17);
    V skull = throat + up * (19 + 4 * swollen - 13 * fall) + f * (9 + 7 * fall);
    throat += up * (death.recoil * 9);
    skull += up * (death.recoil * 17 - death.fold * 8) + f * 10 * death.fold;
    Color violet = e.flash > 3 ? bone : rgb(0x72409a), bright = rgb(0xf78479);
    for (int s : {-1, 1}) {
        V foot = p + side * (7 * s) + f * (s * 19 * std::sin(e.gait)) +
                 up * (std::max(0.f, s * std::cos(e.gait)) * 8);
        foot = mix(foot, p - f * 21 + side * (s * 11), death.fold);
        V knee = mix(hip, foot, .52f) - f * 9;
        limb(hip, knee, 8, 5, ink);
        limb(knee, foot, 5, 3, ink);
        taper(foot, foot + f * 12, 4, 0, ink);
        limb(hip, knee, 6, 3, violet);
        limb(knee, foot, 3, 1, bright);
    }
    V end = hip + project(e.tail) * 57 + up * (16 + 7 * std::sin(time * 3));
    end.y = std::lerp(end.y, p.y, death.fold) - death.tail;
    taper(hip, end, 16, 0, ink);
    taper(hip, end + f * 3, 12, 0, bright);
    limb(hip, breast, 18, 13, ink);
    limb(hip, breast, 15, 10, violet);
    for (int i = 0; i < 5; ++i)
        taper(hip + up * (14 - i * 5), hip + f * 16 - up * (i * 3), 3, 0, bright);
    limb(breast, throat, 12, 9, ink);
    limb(throat, skull, 9, 8, ink);
    limb(breast, throat, 9, 6, bright);
    limb(throat, skull, 6, 5, cream);
    disk(throat + f * 3, 9 + swollen * 9, ink);
    disk(throat + f * 3, 7 + swollen * 9, swollen > .8f ? bone : sun);
    V crest = skull - f * 22 + up * 16;
    arc(crest, 17, 12, 0, 2 * pi, 10, ink);
    arc(crest, 17, 12, 0, 2 * pi, 6, bright);
    limb(crest + up * 11, skull, 5, 9, ink);
    limb(crest + up * 11, skull, 3, 6, rgb(0xffba67));
    limb(skull, skull + f * 15, 12, 6, ink);
    limb(skull, skull + f * 15, 9, 4, violet);
    V eye = skull + f * 4 + side * flip * 6;
    if (death.t > .41f)
        stroke(eye - V{4, 0}, eye + V{4, 1}, 2, ink);
    else {
        disk(eye, 4, ink);
        disk(eye, 2.6f, mint);
    }
    taper(skull + f * 10, skull + f * 23 - up * (swollen * 6), 5, 0, cream);
}
} // namespace salt
