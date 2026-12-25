#include "paint.hpp"
namespace salt {
namespace {
constexpr Color sandstone = rgb(0xde7640), cave = rgb(0x693247), honey = rgb(0xffbf53);
constexpr Color azure = rgb(0x589cd7), sky = rgb(0xc4eafa), pearl = rgb(0xfffdf2);
void cloud(V p, float r) {
    oval(p + V{0, r * .14f}, r * 1.6f, r * .63f, rgb(0x869ddd));
    oval(p, r * 1.62f, r * .57f, sky);
    for (int j = -1; j < 2; ++j) {
        float s = r * (j == 0 ? .94f : .61f);
        V a = p + V{j * r * .94f, -s * .35f};
        disk(a, s, sky);
        oval(a - V{0, s * .15f}, s * .91f, s * .74f, pearl);
    }
    oval(p, r * 1.32f, r * .17f, pearl);
}
void spire(V p, float h, bool white) {
    V top = p - V{0, h};
    Color lit = white ? pearl : rgb(0xffcf75), shade = white ? rgb(0x7c82c0) : rgb(0xa24936);
    oval(p + V{15, 2}, 41, 8, Fade(cave, .32f));
    taper(p, top, 18, 11, shade);
    taper(p - V{7, 0}, top - V{4, 0}, 11, 7, lit);
    for (float y : {.04f, .12f, .91f, 1.f}) {
        V q = mix(p, top, y);
        stroke(q - V{22, 0}, q + V{21, 0}, 9, shade);
        stroke(q - V{23, 3}, q + V{20, -3}, 6, white ? sun : honey);
    }
    tri(top - V{12, 6}, top + V{12, -6}, top - V{0, 31}, lit);
    tri(top - V{1, 6}, top + V{12, -6}, top - V{0, 31}, sandstone);
    for (int i = 0; i < 3; ++i) {
        V a = mix(p, top, .29f + i * .21f) - V{6, 0};
        taper(a - V{4, 4}, a + V{0, 4}, 2, 1, shade);
        taper(a + V{4, -4}, a + V{0, 4}, 2, 1, shade);
    }
}
void cactus(V p, float k) {
    oval(p + V{8, 1}, 28 * k, 6 * k, Fade(cave, .38f));
    auto stem = [&](V a, V b, float r) {
        limb(p + a * k, p + b * k, r * k, r * k, rgb(0x205451));
        limb(p + (a - V{2, 2}) * k, p + (b - V{2, 2}) * k, r * .59f * k, r * .59f * k, rgb(0x75ba67));
    };
    stem({}, {0, -51}, 9);
    for (int i : {-1, 1}) {
        V joint = {18.f * i, -21.f + 6 * i};
        stem({0, joint.y}, joint, 6);
        stem(joint, joint - V{0, 17}, 6);
    }
    for (int i = -1; i < 2; ++i)
        taper(p - V{0, 57} * k, p + V{i * 9.f, -68} * k, 4 * k, 1, red);
}
} // namespace
void highlands(Biome biome, Random &rng) {
    bool white = biome == Biome::Cloud;
    DrawRectangleGradientV(-751, -451, 1502, 902, white ? rgb(0x6064b3) : rgb(0x9f3941),
                           white ? rgb(0x65d6fa) : sandstone);
    if (white) {
        for (int i = 0; i < 75; ++i)
            cloud(rng.point(800, 460), rng.get(18, 67));
    } else {
        for (int i = 0; i < 22; ++i) {
            V o = rng.point(830, 540);
            float k = rng.get(133, 353);
            tri(o - V{k, 0}, o + V{k, 0}, o - V{k * .38f, k * .33f}, rgb(0xc85538));
            tri(o - V{k, 0}, o - V{k * .17f, 0}, o - V{k * .38f, k * .33f}, rgb(0xf28840));
            taper(o - V{k * .38f, k * .33f}, o + V{k, 0}, 4, 0, honey);
        }
        for (float x : {-496.f, 416.f, 562.f}) {
            V p{x, -278}, cap = p - V{0, 135};
            tri(p - V{159, 0}, p, cap, rgb(0xffb94d));
            tri(p, p + V{134, 0}, cap, rgb(0x993c36));
            taper(cap, p - V{159, 0}, 4, 0, cream);
            for (int j = 1; j < 8; ++j) {
                V a = cap + V{0, 16.f * j};
                stroke(a - V{18.f * j, 0}, a, 2, sandstone);
            }
        }
    }
    // Rings of scalloped cloud banks or the stepped rims of a sandstone basin.
    for (int i = 0; i < 112; ++i) {
        V n = dir(i * 2 * pi / 112);
        V p{n.x * 546, n.y * 289};
        float r = rng.get(24, 48);
        if (white)
            cloud(p + V{0, 14}, r);
        else {
            Color wall = i % 3 ? sandstone : rgb(0xda6739);
            limb(p + V{0, 36}, p, r, r, cave);
            limb(p + V{0, 23}, p - V{0, 3}, r, r, wall);
            oval(p, r, r * .63f, honey);
        }
    }
    oval({}, 555, 297, white ? rgb(0x778fce) : rgb(0xb95439));
    oval({}, 550, 291, white ? pearl : rgb(0xffd673));
    oval({}, 539, 280, white ? sky : rgb(0xe68b45));
    oval({}, 530, 274, white ? rgb(0xade2ef) : rgb(0xf5b35d));
    oval({0, 7}, 487, 252, white ? rgb(0xbce9f1) : rgb(0xfaba63));
    for (int i = 0; i < 160; ++i) {
        V a = rng.point(540, 280);
        if (len({a.x / 495, a.y / 255}) > 1)
            continue;
        float w = rng.get(12, 78);
        Color color = white ? rgb(0xffffff, 63) : rgb(0xd26734, 46);
        if (white)
            oval(a, w, w * .18f, color);
        else
            arc(a - V{0, w * .4f}, w, w * .36f, .52f, 2.61f, 2, color);
        taper(a, a + V{w, 1}, 1.7f, 0, Fade(white ? pearl : cream, .47f));
    }
    for (int i = 0; i < 1440; ++i) {
        V a = rng.point(534, 278);
        if (len({a.x / 523, a.y / 267}) > 1)
            continue;
        float k = rng.get(.55f, 2.5f);
        oval(a, k * 1.66f, k, white ? rgb(0x779cd0, 55) : rgb(0xad462c, 62));
        taper(a, a - V{3 * k, 1}, k * .65f, 0, Fade(cream, .81f));
    }
    for (int i = 0; i < 16; ++i) {
        V n = dir(.196f + i * pi / 8);
        V p{n.x * 565, n.y * 312};
        if (std::abs(p.y) < 75)
            continue;
        if (white) {
            if (i % 3 != 1)
                spire(p, rng.get(46, 105), true);
            cloud(p + V{0, 10}, rng.get(21, 42));
        } else if (i % 3 == 1)
            spire(p, rng.get(63, 118), false);
        else
            cactus(p, rng.get(.72f, 1.36f));
    }
}
void highlandPool(Biome biome, V p, float r, float time) {
    bool gap = biome == Biome::Cloud;
    oval(p, r + 9, r * .75f + 8, gap ? pearl : cream);
    oval(p, r + 4, r * .75f + 4, gap ? rgb(0x7bb8ee) : honey);
    oval(p, r, r * .75f, gap ? rgb(0x484980) : cave);
    oval(p + V{0, 4}, r * .97f, r * .69f, gap ? rgb(0x3063a2) : rgb(0xb64c30));
    if (gap) {
        oval(p + V{0, r * .14f}, r * .9f, r * .56f, azure);
        for (int i = 0; i < 4; ++i) {
            float t = std::fmod(time * .13f + i * .267f, 1.f);
            V a = p + V{r * (.54f - 1.1f * t), r * (i * .18f - .17f)};
            cloud(a, r * .08f * std::sin(pi * t) + 1);
        }
        for (int i = 0; i < 22; ++i) {
            float t = i * pi / 11;
            V a = p + project(dir(t)) * r;
            oval(a, 9, 6, i % 2 ? sky : pearl);
        }
        for (int j = 0; j < 3; ++j) {
            V a = p + V{0, 10.f * j - 19};
            for (float i : {-1.f, 1.f})
                taper(a + V{8 * i, -5}, a + V{0, 1}, 1, 2, pearl);
        }
    } else {
        for (int i = 0; i < 9; ++i) {
            float t = 1 - std::fmod(time * .23f + i / 9.f, 1.f);
            float radius = r * (.07f + .88f * t);
            V a = p + V{0, 6 * (1 - t)};
            float angle = -time * 1.23f + t * 11;
            arc(a, radius, radius * .74f, angle, angle + 5.36f, 4, Fade(honey, .74f * t));
            arc(a, radius, radius * .74f, angle + .2f, angle + 1.46f, 2, Fade(cream, t));
        }
        oval(p + V{0, 6}, r * .23f, r * .14f, cave);
        for (int i = 0; i < 32; ++i) {
            float t = 1 - std::fmod(time * .46f + i * .61f, 1.f);
            V a = p + project(dir(i * 17 + time * 1.36f)) * (t * r);
            disk(a, 1 + t * 1.5f, i % 2 ? cream : honey);
        }
    }
}
void highlandPass(const Game &g, float time) {
    if (g.dropping()) {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 8; ++j) {
                float x = 333 + 23 * j;
                V p = project({x, pathY(i, x)});
                cloud(p + V{0, 10}, 24);
                if (j % 2 == 1)
                    for (float s : {-1.f, 1.f})
                        taper(p + V{-8, 7 * s}, p, 3, 2, g.lane == i ? sandstone : azure);
            }
        }
        return;
    }
    // The eastern edge of the Desert ends at x=530. Only sand joins the
    // island to the base. All masonry starts beyond the outside rim.
    // Feather the edge of the cached desert into the distant horizon.
    auto horizon = rgb(0xd87547);
    DrawRectangle(749, -971, 1146, 1460, horizon);
    DrawRectangleGradientH(550, -451, 200, 902, Fade(horizon, 0), horizon);
    DrawRectangle(-150, -971, 900, 522, horizon);
    DrawRectangleGradientV(-150, -453, 2048, 117, horizon, Fade(horizon, 0));
    DrawRectangleGradientV(-150, -966, 2048, 541, rgb(0x605498), horizon);
    V sunDisk{886, -363};
    for (float r : {148.f, 126.f, 103.f})
        disk(sunDisk, r, rgb(0xffce61, 34));
    disk(sunDisk, 85, rgb(0xffd688));
    disk(sunDisk - V{1, 5}, 80, rgb(0xffeaaa));
    for (int i = 0; i < 24; ++i) {
        V pt{545.f + i * 48, -417 + std::sin(i * 7.3f) * 107};
        taper(pt, pt + V{64.f + 21 * std::cos(float(i)), 0}, 3, 0, rgb(0xffde98, 135));
    }
    for (int i = 0; i < 6; ++i) {
        V peak{675.f + i * 152, -189.f - 22 * (i % 3)};
        tri(peak, peak + V{-114, 114}, peak + V{123, 114}, rgb(0x9a403c));
        tri(peak, peak + V{-114, 114}, peak + V{16, 114}, rgb(0xf1994e));
        taper(peak, peak + V{-114, 114}, 3, 0, cream);
    }
    oval({1158, 126}, 577, 209, rgb(0xe88c4a));
    oval({1084, 112}, 487, 128, rgb(0xf5a153));
    oval({1119, 51}, 554, 78, rgb(0xb64b32));
    quad({598, 13}, {967, 41}, {1491, 22}, {1050, 88}, rgb(0x733043, 186));
    oval({583, 0}, 87, 56, rgb(0xac473a));
    oval({580, -8}, 94, 55, rgb(0xffd36d));
    oval({566, 0}, 91, 45, rgb(0xf6b45d));
    for (int i = 0; i < 22; ++i) {
        V p{522.f + float((i * 37) % 76), std::sin(i * 17.f) * 39};
        taper(p, p + V{5, 1}, 1.5f, 0, i % 2 ? honey : sandstone);
    }

    // A continuous stepped silhouette with sunlit treads and recessed stone
    // faces. Continue building above even the highest possible camera frame.
    constexpr int courses = 80;
    constexpr float ridge = 968;
    Random grain{477};
    for (int i = 0; i < courses; ++i) {
        float x = pyramidBase + i * ledgeWidth, y = -i * ledgeRise;
        float side = ridge + i * 11.35f, end = 1870;
        auto edge = [&](float u) {
            return V{u, y + .086f * (std::min(side, u) - x) - .05f * std::max(0.f, u - side)};
        };
        const V rise{0, ledgeRise + 2};
        const bool band = i % 9 == 0;
        V left = edge(x), corner = edge(side), right = edge(end);
        quad(left, corner, corner + rise, left + rise, cave);
        quad(corner, right, right + rise, corner + rise, rgb(0x592746));
        for (float k = x; k < side;) {
            float next = std::min(side, k + grain.get(54, 91));
            V a = edge(k), b = edge(next - .9f);
            Color stone =
                band ? rgb(0xb2442d)
                     : rgb(std::array{0xd86633, 0xe07836, 0xe98a3d, 0xd86437}[int(grain.get(0, 4))]);
            quad(a, b, b + rise * .83f, a + rise * .83f, stone);
            stroke(a, b, 2, honey);
            taper(a + V{3, 3}, b + V{-5, 3}, 1.1f, 0, rgb(0xffc756, 134));
            if (band) {
                for (float u = k + 12; u < next - 6; u += 20) {
                    V q = edge(u) + V{0, 6};
                    for (float s : {-1.f, 1.f})
                        taper(q + V{6 * s, 0}, q, 0, 4, honey);
                }
            }
            k = next;
        }
        quad(corner, right, right + rise * .83f, corner + rise * .83f,
             band ? rgb(0x8b3536) : rgb(0x9b3f36));
        stroke(corner, right, 2, band ? honey : sandstone);
        for (float k = side + 26 + (i % 2) * 33; k < end; k += 67)
            stroke(edge(k), edge(k) + rise, 2, rgb(0x412042));
        // The hunter's feet land on the exposed lip of each course.
        V lip = left + V{ledgeWidth + 1, 0};
        quad(left, lip, lip + V{17, 5}, left + V{0, 6}, rgb(0xffc252));
        stroke(left, lip, 3, cream);
        stroke(left + V{0, 3}, left + V{0, ledgeRise}, 3, rgb(0xffab48));
        taper(left + V{1, 7}, lip + V{19, 5}, 2, 0, rgb(0x93332a));
    }
    // Solar reliefs sit on the broad face, below the climbing edge.
    for (int i = 0; i < 4; ++i) {
        V center{871.f + 161 * i, -32.f - i * 134};
        for (float s : {-1.f, 1.f})
            for (int j = 0; j < 4; ++j) {
                V a = center + V{s * 19, 7.f * j - 11};
                V b = a + V{s * (70 - 10.f * j), -14.f + j};
                taper(a, b, 5, 2, cave);
                taper(a, b - V{s * 2, 1}, 3, 1, j % 2 ? honey : cream);
            }
        disk(center, 35, cave);
        disk(center, 31, honey);
        disk(center, 26, sandstone);
        for (int j = 0; j < 12; ++j) {
            V v = dir(j * pi / 6);
            taper(center + v * 23, center + v * 10, 1, 4, cream);
        }
        disk(center, 13, cave);
        disk(center, 10, honey);
    }
    // Cloud banks enter the scene as the player gains altitude.
    float ascent = sat((g.h.p.x - pyramidBase) / (pyramidExit - pyramidBase));
    for (int i = 0; i < 8; ++i) {
        V q{361.f + i * 96 + 13 * std::sin(.32f * time + i), -520.f - 31 * (i % 4)};
        cloud(q, 22 + 4 * (i % 4));
    }
    if (ascent > .45f) {
        float size = sat((ascent - .45f) / .5f);
        for (int i = 0; i < 14; ++i)
            cloud({300.f + 97 * i, -36.f - size * 134 + std::sin(i * 7.3f) * 31},
                  size * (48 + 14 * (i % 3)));
    }
}
void highlandWind(Biome biome, float time) {
    bool cloud = biome == Biome::Cloud;
    for (int i = 0; i < 72; ++i) {
        V p{std::fmod(time * (cloud ? 45 : 146) + i * 238.5f, 1900.f) - 740,
            std::sin(91.53f * i) * 430 + 9 * std::sin(time + i)};
        taper(p, p + V{cloud ? 88.f : 33.f, cloud ? -13.f : 2.f}, 1.7f, 0, Fade(cream, .38f));
    }
}
} // namespace salt
