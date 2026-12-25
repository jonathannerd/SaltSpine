#include "paint.hpp"
#include "rlgl.h"
namespace salt {
namespace {
struct Coast {
    unsigned deep, lagoon, pale, surf, edge, wet, sand, glow;
};
constexpr Coast palette[]{
    {0x104959, 0x158584, 0x3cbda8, 0xccf4d8, 0xb96c4a, 0xdb9564, 0xeab477, 0xffda99},
    {0x163659, 0x126277, 0x309888, 0xb3ece1, 0x3e8381, 0x79b29a, 0xadd3a2, 0xe3e9af},
    {0x272a49, 0x244b62, 0x548f90, 0xb6d7c8, 0x753747, 0xb25549, 0xd97b55, 0xf4b66d},
    {0x0b1c37, 0x173457, 0x316980, 0x73b5bb, 0x826066, 0xa88b80, 0xcdbaa0, 0xfce1b0}};
float wobble(float t, float phase) {
    return std::sin(t * 7 + phase) * .5f + std::cos(t * 11 - phase) * .35f +
           std::cos(t * 23 - phase) * .12f + std::sin(t * 38 + phase) * .09f +
           std::sin(t * 71 - phase) * .05f;
}
V shore(float t, float s, float n, int room) {
    float w = wobble(t, room * 1.1f + s * .013f) * n;
    return V{(530 + s + w) * std::cos(t), (274 + s * .77f + w * .7f) * std::sin(t)};
}
void land(float s, float n, int id, Color color) {
    V last = shore(0, s, n, id);
    for (int i = 1; i <= 428; ++i) {
        V point = shore(2 * pi * i / 428, s, n, id);
        tri({}, last, point, color);
        last = point;
    }
}
void patch(V p, float sx, float sy, float angle, float phase, Color c) {
    V last;
    for (int i = 0; i <= 53; ++i) {
        float a = i * 2 * pi / 53;
        V u = dir(a) * (1 + wobble(a, phase) * .18f + .19f * std::sin(3 * a + phase));
        V next = p + turn({sx * u.x, sy * u.y}, angle);
        if (i)
            tri(p, last, next, c);
        last = next;
    }
}
void stone(V p, float r, float k, int id) {
    Color top = id == 2 ? rgb(0xcf7b5b) : rgb(0x709499), edge = id == 2 ? rgb(0xffc77d) : rgb(0xb8d0b6);
    float offset = .27f * std::sin(r * 19);
    V a = p + V{-1, .14f} * r, b = p + V{-.65f + offset, -k} * r,
      c = p + V{.38f + offset, -(.88f - offset) * k} * r, d = p + V{.94f, -.12f} * r,
      e = p + V{.52f, .32f} * r, f = p + V{-.61f, .4f} * r;
    oval(p + V{r * .32f, 3}, r * 1.21f, .43f * r, rgb(0x121c36, 115));
    quad(a, b, c, d, ink);
    quad(a, d, e, f, ink);
    V mid = p + V{.1f, -.14f} * r;
    quad(a, b, c, mid, top);
    tri(a, mid, f, rgb(0x486376));
    tri(mid, c, d, rgb(0x344055));
    taper(b, a, r * .06f, .4f, edge);
    taper(b, c, r * .06f, 0, edge);
    tri(b, mid, b + (c - b) * .51f, Fade(edge, .45f));
    stroke(f, e, 1.2f, rgb(0x111c35));
}
void fern(V foot, float angle, float r, bool light) {
    V v = dir(angle), s = perp(v), prev = foot;
    Color leaf = light ? rgb(0x257363) : rgb(0x142e3d);
    for (int i = 1; i <= 12; ++i) {
        float u = i / 12.f;
        V p = foot + v * (u * r) + s * (u * u * r * .27f);
        taper(prev, p, (1 - u) * 3 + .4f, 1, leaf);
        for (int sign : {-1, 1}) {
            float w = r * (.065f + .13f * std::sin(u * pi)) * (1.1f - u * .5f);
            V tip = p + (v * .88f + s * (sign * .79f + u * .36f)) * w;
            tri(prev, tip, p + v * 4, leaf);
            taper(prev, tip, w * .12f, 0, sign > 0 ? leaf : light ? rgb(0x7caf64) : rgb(0x286056));
        }
        prev = p;
    }
}
void shell(V p, float size, Color shadow, Color shine) {
    for (int layer = 0; layer < 2; ++layer) {
        V before = p;
        for (int i = 1; i <= 112; ++i) {
            float t = i / 112.f;
            V a = dir(t * 14 + 1.55f);
            a.y *= .72f;
            V next = p + a * (t * t * size);
            float w = size * t * t * .23f;
            if (!layer) {
                limb(before, next, w + 1, w + 1, shadow);
                before = next;
                continue;
            }
            taper(before - a * (w * .52f), next - a * (w * .58f), .7f + w * .43f, w * .4f, shine);
            if (i % 3 == 0)
                taper(next - a * w, next + a * w, 1 + w * .12f, .3f, shine);
            before = next;
        }
    }
}
void skiff() {
    V origin{-387, -155};
    patch(origin + V{22, 15}, 102, 29, -.37f, 4, rgb(0x472541, 87));
    rlPushMatrix();
    rlTranslatef(origin.x, origin.y, 0);
    rlRotatef(-.37f / rad, 0, 0, 1);
    dinghyInterior();
    dinghyHull();
    dinghyOar({-59, -52}, {17, 45});
    rlPopMatrix();
}
void arch() {
    V base{77, -292};
    V wood[] = {base + V{-131, 15}, base + V{-94, -31}, base + V{-52, -43}, base + V{27, -29},
                base + V{56, -55},  base + V{106, -22}, base + V{137, 29}};
    for (int i = 0; i < 6; ++i) {
        V a = wood[i], b = wood[i + 1];
        limb(a + V{13, 20}, b + V{14, 21}, 12, 12, rgb(0x122437, 66));
        limb(a, b, 16, 14, ink);
        limb(a - V{1, 2}, b - V{1, 2}, 13, 11, rgb(0x784139));
        taper(a - V{4, 5}, b - V{1, 6}, 8, 2, rgb(0xcc7949));
        taper(a - V{6, 11}, b - V{1, 8}, 3, .8f, cream);
        V m = mix(a, b, .5f);
        taper(m, m + V{18, -27}, 6, 0, ink);
        taper(m - V{2, 3}, m + V{14, -21}, 3, 0, cream);
    }
    for (int i = 0; i < 4; ++i)
        stroke(wood[1] + V{float(-10 + i * 4), -11}, wood[1] + V{float(4 + i * 4), 13}, 3, sun);
}
void sail(V p, float length, float t, Color cloth) {
    V prev = p;
    for (int i = 1; i <= 24; ++i) {
        float u = i / 24.f;
        V next = p + V{length * u, 7 * std::sin(u * 7 - t * 3) + u * 11};
        float shrink = 1 - u * .65f;
        float notch = (i == 22 || i == 18 || i == 14) ? 9 : 0;
        quad(prev, next, next + V{0, 30 * shrink - notch}, prev + V{0, 30 * shrink}, cloth);
        stroke(prev, next, 1.6f, cream);
        if (i < 14)
            stroke(prev + V{0, 6}, next + V{0, 6}, 3, red);
        prev = next;
    }
}
void marker(V p, float h, float t) {
    limb(p, p - V{5, h}, 4, 3, ink);
    stroke(p - V{2, 0}, p - V{8, h}, 2, rgb(0xb67751));
    sail(p - V{6, h - 4}, 59, t, red);
    for (int i = 0; i < 4; ++i)
        stroke(p - V{12, h - 10 - i * 4}, p + V{1, -h + 15 + i * 4}, 2.5f, cream);
}
// The neutral ellipse is shared by collision and rendering. Each habitat grows
// outwards from its walkable edge, leaving the east and west gates clear.
void wilderness(Biome zone, Random &rng) {
    const bool snow = zone == Biome::Tundra, lava = zone == Biome::Volcano, marsh = zone == Biome::Swamp;
    struct Colors {
        unsigned sky, far, bank, edge, floor, shade, light;
    };
    auto c = std::array{
        Colors{0x092732, 0x175047, 0x357049, 0x91b955, 0xb4bf70, 0x5a833b, 0xffec8a},
        Colors{0x435577, 0x557b9a, 0x7eb9ce, 0xf1ffff, 0xbbdfeb, 0x679bbe, 0xf7ffff},
        Colors{0x411830, 0xc34028, 0xff7822, 0x452031, 0xb36958, 0x592538, 0xf8a953},
        Colors{0x112838, 0x245458, 0x487666, 0x758244, 0xa9a76a, 0x345750, 0xdbe672}}[int(zone) - 1];
    DrawRectangle(-760, -460, 1520, 920, rgb(c.sky));
    int phase = int(rng.get(0, 150));
    land(176, 66, phase, rgb(c.far));
    land(103, 46, phase, rgb(c.bank));
    if (lava)
        land(58, 25, phase, rgb(0xffd04a));
    land(32, 21, phase, rgb(c.edge));
    land(19, 17, phase, rgb(c.floor));
    for (int i = 0; i < 360; ++i) {
        V q = rng.point(720, 420);
        float d = boundary({q.x, q.y / .75f}, 0);
        if (d > 1) {
            if (marsh || lava) {
                taper(q, q + V{rng.get(12, 80), rng.get(-4, 4)}, rng.get(1, 4), .1f,
                      rgb(lava ? 0xffda49 : 0x7add99, 132));
                if (marsh && i % 4 == 0) {
                    float r = rng.get(10, 31);
                    oval(q, r, r * .52f, rgb(0x143b42));
                    oval(q - V{0, 3}, r, r * .48f, rgb(0x6aa34e));
                    tri(q, q + V{r, -6}, q + V{r, 0}, rgb(c.far));
                    if (i % 8 == 0)
                        for (int j = 0; j < 6; ++j)
                            taper(q, q + project(dir(j * 1.0472f)) * 11, 4, 0, rgb(0xff88a6));
                }
            }
            continue;
        }
        float r = rng.get(8, 81);
        patch(q, r, r * rng.get(.16f, .63f), rng.get(-.4f, .2f), i,
              rgb(i % 3 ? c.light : c.shade, i % 3 ? 23 : 28));
        if (d > .56f && i % 5 == 0) {
            if (snow || lava) {
                V prev = q;
                for (int j = 0; j < 6; ++j) {
                    V next = prev + V{rng.get(-17, 9), rng.get(-12, 14)};
                    taper(prev, next, 3, .6f, rgb(c.shade, 144));
                    taper(prev, next, 1.4f, .2f, rgb(lava ? 0xffac46 : 0xffffff, 227));
                    prev = next;
                }
            } else
                for (int j = 0; j < 7; ++j)
                    taper(q, q + dir(rng.get(-2.62f, -.42f)) * rng.get(5, 28), 2, 0, rgb(c.shade, 125));
        }
    }
    for (int i = 0; i < 5100; ++i) {
        V q = rng.point(560, 280);
        if (boundary({q.x, q.y / .75f}, 0) > 1)
            continue;
        taper(q, q + V{rng.get(1, 6), -1}, rng.get(.52f, 1.55f), 0, rgb(i % 2 ? c.shade : c.light, 67));
    }
    auto leaf = [&](V p, float t, float r, bool lit) {
        V f = dir(t), n = perp(f), v = p + f * r;
        tri(p, v, p + f * r * .49f - n * r * .17f, rgb(lit ? 0x4c953c : 0x146048));
        tri(p, v, p + f * r * .63f + n * r * .15f, rgb(lit ? 0x90bf44 : 0x228157));
        taper(p, v, 1.8f, 0, rgb(0xd6df58, 157));
    };
    for (int pass = 0; pass < 2; ++pass)
        for (int j = 0; j < 80; ++j) {
            float a = (j + rng.get(-.22f, .22f)) * 2 * pi / 80;
            V p = shore(a, rng.get(43, 105) + pass * 74, 13, phase);
            if (std::abs(p.y) < 78)
                continue;
            float r = rng.get(14, 46);
            if (lava) {
                // Split basalt pillars with glowing seams and angular crowns.
                float h = r * rng.get(.61f, 2.28f);
                V u = p - V{0, h}, l{-r, 0}, b{0, r * .39f};
                quad(p + l, p + b, u + b, u + l, rgb(0x221c35));
                quad(p + b, p - l, u - l, u + b, rgb(0x41203c));
                quad(u + l, u + b, u - l, u - b, rgb(0x674052));
                tri(u, u - l, u - b, rgb(0x92515a));
                taper(u + l, u + b, 2, .6f, rgb(0xe98055));
                taper(u - l, p - l, 2, 0, rgb(0xf06b3c));
                if (j % 4 == 0) {
                    V tip = u + V{.22f * r, -1.35f * r};
                    tri(u + l * .4f, u - l * .46f, tip, rgb(0xe84822));
                    tri(u + l * .4f, u, tip, sun);
                }
            } else if (snow) {
                if (j % 3) {
                    float h = r * rng.get(2.3f, 4.2f);
                    V top = p - V{0, h};
                    stroke(p, top, r * .26f, ink);
                    for (int k = 0; k < 4; ++k) {
                        V mid = p - V{0, h * (.12f + .2f * k)}, side{r * (1.1f - k * .18f), 0},
                          tip = mid - V{0, h * .42f};
                        tri(mid - side, mid + side, tip, rgb(0x153552));
                        tri(mid, mid + side, tip, rgb(0x286377));
                        tri(mid - side * .91f - V{0, 6}, mid + side * .91f - V{0, 6}, tip,
                            rgb(0xddf9ff));
                        tri(mid - side * .91f - V{0, 6}, mid + V{0, 3}, tip, rgb(0x92c2dd));
                    }
                } else {
                    V tip = p - V{r * .55f, 2.1f * r};
                    tri(p - V{r, 0}, p + V{r, 0}, tip, rgb(0x5e96c4));
                    tri(p - V{r, 0}, p - V{r * .23f, -8}, tip, rgb(0xe2fcff));
                    taper(tip, p + V{r, 0}, 2, .2f, bone);
                }
            } else if (marsh) {
                if (j % 3 == 0) {
                    V knot = p + V{rng.get(-18, 18), -r * 1.57f};
                    for (int k = -2; k <= 2; ++k) {
                        V root = p + V{k * r * .61f, rng.get(-3, 12)},
                          bend = mix(knot, root, .5f) - V{0, r * .34f};
                        limb(knot, bend, r * .33f, r * .15f, rgb(0x282738));
                        taper(bend, root, r * .17f, 1, ink);
                        taper(knot, bend, r * .13f, 1, rgb(0x925a49));
                        V crown = knot + V{k * r * .7f, rng.get(-91, -29)};
                        limb(knot, crown, r * .29f, 5, rgb(0x342439));
                        patch(crown, 43, 27, 0, j + k, rgb(0x123736));
                        patch(crown - V{2, 10}, 40, 19, 0, j + k, rgb(0x42704a));
                        for (int i = -2; i <= 2; ++i) {
                            V vine = crown + V{i * 12.f, 4};
                            taper(vine, vine + V{3, rng.get(17, 76)}, 2, 0, rgb(0x839e51));
                        }
                    }
                } else
                    for (int i = 0; i < 10; ++i) {
                        V v = p + V{rng.get(-18, 18), rng.get(-54, -18)};
                        taper(p, v, 2, .4f, rgb(0x9dae56));
                        if (i % 3 == 0)
                            limb(v, v - V{1, 9}, 2, 2, rgb(0xe5904d));
                    }
            } else {
                if (j % 4 == 0) {
                    V head = p + V{rng.get(-42, 42), -r * 3};
                    limb(p, head, r * .53f, r * .31f, rgb(0x3d3135));
                    taper(p - V{r * .21f, 0}, head, r * .23f, 3, rgb(0x956143));
                    for (int k = -4; k <= 4; ++k)
                        leaf(head, k * .52f - 1.57f, rng.get(66, 131), k % 2);
                }
                for (int k = 0; k < 10; ++k)
                    leaf(p, rng.get(-3.24f, .1f), rng.get(27, 91), k % 3 == 0);
                if (j % 3 == 0) {
                    V q = p - V{0, 22};
                    for (int k = 0; k < 6; ++k)
                        taper(q, q + dir(k * 1.0472f) * 18, 6, .4f, rgb(0xff533b));
                    disk(q, 5, sun);
                }
            }
        }
}
void weather(Biome b, float time, unsigned seed) {
    Random rng{seed};
    bool ice = b == Biome::Tundra, ash = b == Biome::Volcano, mist = b == Biome::Swamp;
    if (!ice && !ash) {
        for (int i = 0; i < 8; ++i) {
            V p = rng.point(640, 380) + V{std::sin(time * .31f + i) * 51, 0};
            if (mist)
                oval(p, 220, 25, rgb(0xbcdba8, 21));
            else
                quad(p, p + V{33, 0}, p + V{-252, 535}, p + V{-362, 535}, rgb(0xffef8c, 12));
        }
    }
    for (int i = 0; i < (ice ? 226 : 104); ++i) {
        float u = std::fmod(rng.get(0, 1) + time * rng.get(.035f, ice ? .23f : .12f), 1.f);
        V p{rng.get(-740, 740) + std::sin(i + time * 1.25f) * 23, (u - .5f) * (ash ? -894 : 894)};
        if (ice)
            disk(p, rng.get(.8f, 3), rgb(0xffffff, 206));
        else if (ash)
            taper(p, p + V{4, 9}, 2, .2f, rgb(i % 2 ? 0xff7e20 : 0xffda4c, 199));
        else if (mist) {
            p.y = rng.get(-310, 310) + std::sin(time * 1.5f + i) * 13;
            disk(p, 5, rgb(0xc5ff46, 31));
            disk(p, 1.9f, rgb(0xe8ff91, int(122 + 120 * std::sin(time * 3 + i))));
        } else
            taper(p, p + dir(i + time) * 10, 3, .1f, rgb(i % 2 ? 0x5e9943 : 0xffbf45, 136));
    }
}
} // namespace
// One model for the beached boat and the escape. Drawing in two passes seats
// the rower behind the near gunwale without covering their moving oar.
void dinghyInterior() {
    quad({-102, -16}, {-34, -34}, {47, -29}, {94, -7}, ink);
    quad({-102, -16}, {94, -7}, {37, 18}, {-55, 17}, ink);
    quad({-94, -15}, {-32, -30}, {46, -25}, {87, -7}, blue);
    quad({-84, -14}, {-32, -22}, {47, -18}, {84, -7}, ink);
    quad({-88, -13}, {88, -8}, {43, 16}, {-46, 18}, rgb(0x804034));
    for (int i = -3; i <= 3; ++i) {
        V a{i * 18.f, -18.f + std::abs(i)}, b{i * 17.f, 14};
        stroke(a, b, 6, ink);
        stroke(a, b, 3, rgb(0xdc874b));
    }
    for (float x : {-44.f, 23.f}) {
        stroke({x, -14}, {x + 7, 8}, 12, ink);
        stroke({x, -14}, {x + 7, 8}, 7, rgb(0xdf9559));
    }
}
void dinghyHull() {
    constexpr V a{-102, -16}, b{-46, 6}, c{46, 6}, d{94, -7};
    quad(a, b, {-40, 30}, {-72, 16}, ink);
    quad(b, c, {41, 29}, {-41, 30}, ink);
    quad(c, d, {67, 18}, {39, 29}, ink);
    quad({-93, -10}, {-43, 7}, {-38, 26}, {-70, 13}, blue);
    quad({-47, 7}, {48, 7}, {40, 25}, {-40, 26}, rgb(0x314688));
    quad({44, 6}, {87, -3}, {65, 14}, {39, 25}, blue);
    for (auto pair : std::array<std::array<V, 2>, 3>{{{a, b}, {b, c}, {c, d}}}) {
        stroke(pair[0], pair[1], 6, ink);
        stroke(pair[0], pair[1], 2.8f, sun);
    }
    for (int i = -2; i <= 2; ++i)
        taper({i * 18.f, 11}, {i * 18.f - 9, 19}, 3, 0, cream);
}
void dinghyOar(V handle, V blade) {
    V axis = unit(blade - handle);
    limb(handle, blade, 3, 3, ink);
    limb(handle, blade, 1.5f, 1.5f, cream);
    taper(blade - axis * 25, blade, 6.4f, 8, ink);
    taper(blade - axis * 24, blade - axis * 2, 4.6f, 6, rgb(0xb5613b));
    taper(blade - axis * 21, blade - axis * 4, 2.5f, .3f, rgb(0xffba65));
}
void Paint::bake(int target) {
    const Biome biome = cache[target].biome;
    const unsigned variation = cache[target].terrain;
    constexpr int id = 0;
    auto &m = map[target];
    if (!m.id)
        m = LoadRenderTexture(3000, 1800);
    SetTextureFilter(m.texture, TEXTURE_FILTER_BILINEAR);
    auto c = palette[id];
    BeginTextureMode(m);
    ClearBackground(rgb(c.deep));
    BeginMode2D({{1500, 900}, {}, 0, 2});
    Random rng{(8231u + unsigned(id) * 163) ^ variation};
    int coast = variation ? int(variation % 359) : id;
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    if (biome != Biome::Beach) {
        if (biome == Biome::Cloud || biome == Biome::Desert)
            highlands(biome, rng);
        else
            wilderness(biome, rng);
        EndBlendMode();
        EndMode2D();
        EndTextureMode();
        return;
    }
    land(228, 99, coast, rgb(c.lagoon));
    land(138, 77, coast, rgb(c.pale));
    for (int i = 0; i < 1600; ++i) {
        V p = rng.point(750, 450);
        if (len({p.x / 510, p.y / 256}) < 1)
            continue;
        float size = rng.get(5, 77);
        taper(p, p + V{size, rng.get(-6, 6)}, rng.get(.6f, 7), 0,
              i % 3 ? rgb(c.deep, 65) : rgb(c.surf, 66));
    }
    land(76, 36, coast, rgb(c.surf));
    land(64, 32, coast, rgb(c.wet));
    land(54, 32, coast, rgb(c.edge));
    land(42, 26, coast, rgb(c.wet));
    land(22, 19, coast, rgb(c.sand));
    for (int i = 0; i < 350; ++i) {
        float a = rng.get(0, 2 * pi), d = rng.get(65, 98);
        V p = shore(a, d, 30, id);
        float r = rng.get(1, 9);
        oval(p, r * 1.8f, r * .6f, rgb(c.surf, 185));
    }
    for (int i = 0; i < 68; ++i) {
        V p = rng.point(520, 268);
        if (boundary({p.x, p.y / .75f}, 0) > .84f)
            continue;
        float s = rng.get(28, 139);
        patch(p, s, s * rng.get(.15f, .72f), rng.get(-.5f, .18f), i,
              rgb(i % 3 ? c.glow : c.edge, i % 3 ? 32 : 14));
    }
    if (id == 3) {
        shell({30, -5}, 388, rgb(0x73585a, 12), rgb(c.glow, 69));
        for (int i = 0; i < 65; ++i) {
            float a = i * 2 * pi / 65;
            V p = shore(a, 8, 3, id);
            taper(p, p * .87f, 3, 0, rgb(c.edge, 118));
        }
    }
    for (int i = 0; i < 9; ++i) {
        float a = i * .698f + .12f;
        V p = shore(a, rng.get(-28, 18), 4, id);
        if (std::abs(p.y) < 65)
            continue;
        float r = rng.get(53, 109), k = rng.get(.32f, .48f), angle = .23f * std::sin(a);
        for (int j = 0; j < 5; ++j) {
            unsigned col[] = {c.wet, c.glow, c.surf, c.pale, c.lagoon};
            patch(p, r, k * r, angle, i, rgb(col[j], j == 0 ? 180 : 235));
            r *= j == 3 ? .6f : .88f;
        }
        for (int j = 0; j < 11; ++j) {
            V v = p + rng.point(r, r * .24f);
            taper(v, v + V{18, 0}, 1.9f, .1f, rgb(c.surf, 179));
        }
    }
    for (int i = 0; i < 170; ++i) {
        V p = rng.point(548, 290);
        float radius = boundary({p.x, p.y / .75f}, 0);
        if (radius > 1 || radius < .42f)
            continue;
        if (i % 11 == 0 && radius > .68f)
            shell(p, rng.get(11, 29), rgb(c.edge, 118), rgb(c.glow, 190));
        float size = rng.get(15, 120);
        arc(p, size, size * .4f, .88f, 2.3f, rng.get(.8f, 2.7f), rgb(c.edge, 46));
        if (id == 2 || id == 3) {
            V q = p;
            for (int j = 0; j < 5; ++j) {
                V next = q + V{rng.get(-8, 19), rng.get(-9, 8)};
                taper(q, next, 1.4f, .6f, rgb(c.edge, 128));
                q = next;
            }
        }
    }
    for (int i = 0; i < 6600; ++i) {
        V p = rng.point(550, 280);
        if (boundary({p.x, p.y / .75f}, 0) > 1)
            continue;
        float r = rng.get(.35f, 1.32f);
        tri(p - V{r, 0}, p + V{0, -r}, p + V{r * 2, .5f}, rgb(i % 2 ? c.glow : c.edge, 98));
        if (i % 39 == 0) {
            oval(p, r * 4.6f, r * 2, rgb(c.edge, 121));
            taper(p - V{r * 4, 1}, p + V{r, 0}, r, 0, rgb(c.glow));
        }
    }
    for (int i = 0; i < 25; ++i) {
        float a = 2 * pi * i / 25;
        V p = shore(a, rng.get(50, 125), 12, id);
        if (std::abs(p.y) < 75)
            continue;
        for (int j = 0; j < 7; ++j) {
            V q = p + rng.point(50, 21);
            if (boundary({q.x, q.y / .75f}, 0) < 1.03f)
                continue;
            float r = rng.get(4, 32);
            if (j < 2)
                fern(q, -rng.get(.4f, 2.8f), r * 2.7f, true);
            stone(q, r, rng.get(.51f, 1.33f), id);
        }
    }
    if (!id) {
        arch();
        if (cachedLevel[target] == 1)
            skiff();
        shell({376, 195}, 64, ink, cream);
    }
    if (id == 2) {
        for (V p : {V{365, -236}, V{-275, 264}}) {
            for (int i = 0; i < 8; ++i)
                arc(p + V{float(i * 8), 0}, 13, 21, 0, 2 * pi, 3, rgb(0x6d3928));
            for (int i = -2; i <= 2; ++i)
                stroke(p + V{-12, float(i * 9)}, p + V{65, float(i * 9)}, 2, cream);
        }
    }
    for (int i = 0; i < 14; ++i) {
        V p{(i % 2 ? 1.f : -1.f) * rng.get(260, 670), rng.get(318, 367)};
        for (int j = 0; j < 6; ++j)
            fern(p, rng.get(-3, -.4f), rng.get(49, 136), j < 3);
        stone(p, rng.get(14, 51), 1, id);
    }
    EndBlendMode();
    EndMode2D();
    EndTextureMode();
}
void Paint::sea(const Game &g) {
    ClearBackground(rgb(std::array{0x104959, 0x0b302c, 0x6485a2, 0x3c182d, 0x183f3e, 0xcd6341,
                                   0x549bd0}[int(g.island.biome)]));
}
namespace {
void mud(V p, float r, float phase, float time, Random &rng) {
    patch(p, r * .95f, r * .71f, 0, phase, rgb(0x4d3223, 170));
    oval(p, r + 4, r * .75f + 3, rgb(0xbd8048));
    oval(p, r, r * .75f, rgb(0x542938));
    oval(p + V{0, 3}, r * .98f, r * .71f, rgb(0x88442f));
    patch(p, r * .75f, r * .54f, 0, phase, rgb(0x623034));
    for (int j = 0; j < 22; ++j) {
        float t = rng.get(0, 6.28f);
        V q = p + project(dir(t)) * r * rng.get(.48f, .92f);
        taper(q - V{7, 0}, q + V{10, 1}, 1.5f, 0, rgb(0xf6b866, 136));
        if (j % 4 == 0) {
            oval(q, 6, 4, rgb(0x582536));
            oval(q + V{0, -1}, 5, 2.5f, rgb(0xb35a39));
        }
    }
    for (int j = 0; j < 6; ++j) {
        float t = std::fmod(time * .56f + phase + j * .37f, 1.f);
        V q = p + project(dir(j * 2.4f + phase)) * r * (.27f + j * .071f);
        float b = 6 * sat(t * 1.7f);
        if (t < .6f) {
            disk(q, b, rgb(0x4f2531));
            arc(q, b * .76f, b * .76f, 3.5f, 4.9f, 1.7f, rgb(0xe29551));
        } else {
            b = 6 + 34 * (t - .6f);
            arc(q, b, b * .53f, 0, 2 * pi, 2, Fade(cream, 1 - t));
        }
    }
}
void iceSheet(V p, float r, float phase, float time) {
    V prev{};
    for (int j = 0; j <= 14; ++j) {
        float t = phase + j * (2 * pi / 14);
        V q = p + project(dir(t)) * r * (1 + .04f * std::sin(t * 5));
        if (j) {
            tri(p, prev, q, rgb(j % 3 ? 0x61bae0 : 0x86ddef));
            stroke(prev, q, 9, rgb(0x377cbb));
            stroke(prev - V{0, 2}, q - V{0, 2}, 5, bone);
            if (j % 3 == 0) {
                V b = mix(q, p, .33f), c = mix(q, p, .58f) + V{13, -7};
                taper(q, b, 2.5f, 1, bone);
                taper(b, c, 1.2f, 0, bone);
                taper(b, b + V{16, 6}, 1, 0, bone);
            }
        }
        prev = q;
    }
    for (int j = -1; j <= 1; ++j) {
        V a = p + V{j * .32f * r, 0};
        V d = V{.51f, -.58f} * r * (1 - .32f * std::abs(j));
        taper(a - d, a + d, j ? 3 : 10, j ? 2 : 6, rgb(0xccffff, 142));
        V q = a + d * std::sin(time * .8f + j * 3 + phase);
        float b = 8 * sat(std::sin(time * 3 + phase + j * 4));
        for (V v : {V{1, 0}, V{-1, 0}, V{0, 1}, V{0, -1}})
            taper(q, q + v * b, 1.8f, 0, bone);
    }
}
// A hot rim fills clockwise over the warning interval. Keep this flat so
// players can see and fight across the site until the jet actually erupts.
void ventWarning(V p, float r, float age, bool reduced) {
    // Let the rim carry the countdown. Keep the pulse gentle over the shorter warning.
    float pulse = reduced ? .6f : .5f + .5f * std::sin(age * (8 + age * 6.5f));
    Color ember = rgb(0xff783e);
    oval(p, r, r * .75f, rgb(0x401c38, 176));
    oval(p, r * .86f, r * .645f, Fade(ember, .10f + .17f * pulse));
    arc(p, r, r * .75f, 0, 2 * pi, 5, ink);
    for (int i = 0; i < 16; ++i) {
        float a = i * pi / 8;
        arc(p, r, r * .75f, a, a + .29f, 2.8f, ember);
        V n = project(dir(a));
        V start = p + n * r * .85f;
        taper(start, start - n * (r * (.13f + .24f * age)), 3, 0, ember);
    }
    arc(p, r, r * .75f, -pi / 2, 2 * pi * age - pi / 2, 4.5f, cream);
    for (int i = 0; i < 3; ++i) {
        V apex = p + V{0, 14.f - i * 13 - (reduced ? 0 : 4 * pulse)};
        for (int side : {-1, 1}) {
            V end = apex + V{side * 13.f, 8};
            limb(apex, end, 4.6f, 4.6f, ink);
            limb(apex, end, 2.4f, 2.4f, i == 2 ? cream : sun);
        }
    }
}
void steamVent(V p, float r, float phase, float time, Random &rng) {
    oval(p, r, r * .75f, rgb(0x361c31));
    arc(p, r, r * .75f, 0, 2 * pi, 3, rgb(0xff8542));
    for (int j = 0; j < 18; ++j) {
        V d = project(dir(phase + j * 2 * pi / 18));
        V a = p + d * r * .91f;
        taper(a, p + d * r * .46f + V{6, 5}, rng.get(1, 3), 0, red);
        if (j % 3)
            stone(a, rng.get(8, 16), .6f, 2);
    }
    oval(p, r * .66f, r * .43f, rgb(0x984439));
    oval(p, r * .61f, r * .39f, rgb(0x74e6da));
    oval(p, r * .48f, r * .32f, bone);
    for (int j = 0; j < 3; ++j) {
        float pulse = std::fmod(time * .91f + phase + j * .333f, 1.f);
        arc(p, r * (.46f + .49f * pulse), r * (.31f + .39f * pulse), 0, 2 * pi, 2.5f,
            Fade(bone, 1 - pulse));
    }
}
void bridges(const Game &g, float time) {
    for (int i = 0; i < 3; ++i) {
        if (g.story() && i != 1)
            continue;
        auto point = [&](float x) { return project({x, pathY(i, x)}); };
        V direction = unit(point(650) - point(450)), n = perp(direction);
        bool selected = g.lane == i;
        V start = point(326), end = point(1160);
        stroke(start + V{0, 10}, end + V{0, 10}, 100, rgb(0x131a2d, 161));
        stroke(start, end, 92, rgb(0x753c37));
        for (int k = 0; k < 28; ++k) {
            V a = point(326 + 30 * k), b = point(355 + 30 * k);
            float w = 43 + std::sin(k * 17.f) * 3;
            quad(a - n * w, b - n * 44, b + n * w, a + n * 45, rgb(k % 2 ? 0xd88951 : 0xf2b765));
            taper(a - n * w, a + n * 32, 2, 0, cream);
            taper(b + n * 37, a + n * 13, 1.8f, 0, rgb(0xa35c44));
            for (int s : {-1, 1}) {
                V post = a + n * (43 * s);
                disk(post - n * (9 * s) + direction * 12, 2, rgb(0x673843));
                if (k % 4 == 0) {
                    limb(post, post - V{0, 18}, 7, 6, ink);
                    disk(post - V{0, 18}, 5, cream);
                    stroke(post - V{6, 9}, post + V{6, -9}, 3, selected ? mint : sun);
                }
            }
        }
        for (int k = 0; k < 9; ++k) {
            V a = point(335 + k * 64 + std::fmod(time * 39, 64.f));
            for (int side : {-1, 1}) {
                V b = a - direction * 12 + n * (12 * side);
                stroke(a, b, 7, ink);
                stroke(a, b, 3, selected ? mint : cream);
            }
        }
    }
}
} // namespace
void Paint::ground(const Game &g) {
    constexpr int id = 0;
    auto terrain = [&](int level, float x) {
        DrawTexturePro(map[level].texture, {0, 0, 3000, -1800}, {x - 750, -450, 1500, 900}, {}, 0,
                       WHITE);
    };
    int here = g.level % 2;
    bool entering = g.level > 1 && cam.center.x < -92;
    if (g.atFork() || (g.stage != Stage::Path && !entering))
        terrain(here, 0);
    else {
        float origin = entering ? -roomSpacing : 0;
        int from = (g.level - int(entering)) % 2;
        int to = 1 - from;
        int shoreId = cache[from].theme;
        terrain(from, origin);
        // Feather the two shallows over a narrow band of churning surf.
        for (int j = 0; j < 40; ++j) {
            float offset = 80 + j * 3.f;
            DrawTexturePro(map[to].texture, {offset * 2, 0, 6, -1800},
                           {origin + roomSpacing - 750 + offset, -450, 3, 900}, {}, 0,
                           Fade(WHITE, (j + 1) * .025f));
        }
        DrawTexturePro(map[to].texture, {400, 0, 2600, -1800},
                       {origin + roomSpacing - 550, -450, 1300, 900}, {}, 0, WHITE);
        Random spray{601};
        for (int j = 0; j < 100; ++j) {
            V p = V{origin + 625, 0} + spray.point(65, 430);
            p.x += 9 * std::sin(time + j);
            taper(p, p + V{22, 0}, 1.8f, 0, rgb(0xc7f3de, 115));
        }
        V center{origin + 625, 0};
        patch(center, 127, 69, 0, 4, rgb(0xc7f3de, 210));
        patch(center, 118, 60, 0, 4, rgb(0x95514c));
        for (int i = 0; i < 8; ++i) {
            V a{origin + 480 + 36.f * i, 0}, b = a + V{38, -2};
            float w = 54 + 6 * std::sin(i * 3.f);
            quad(a - V{0, w}, b - V{0, 52}, b + V{0, 60}, a + V{0, w + 6}, rgb(0x985447));
            quad(a - V{0, w}, b - V{0, 52}, b + V{0, 48}, a + V{0, w - 6},
                 rgb(i % 2 ? 0xd99765 : 0xe3ad74));
            taper(a - V{0, w}, a + V{0, 34}, 3, 0, rgb(0xffdb91));
            taper(a + V{0, 40}, a + V{7, -22}, 1.8f, 0, rgb(0x9d5a42));
            for (int k = 0; k < 18; ++k) {
                V q = a + V{18, 0} + spray.point(14, 46);
                taper(q, q + V{6, -1}, 1, 0, rgb(0xffe9b4, 164));
            }
        }
        for (int i = 0; i < 16; ++i) {
            float side = i % 2 ? 1 : -1;
            V p{origin + 500 + float(i * 17), side * (59 + 4 * std::sin(float(i)))};
            stone(p, spray.get(9, 19), .62f, shoreId);
        }
        if (!entering)
            for (int i = 0; i < 5; ++i) {
                V p{493.f + 56 * i + std::fmod(time * 32, 56.f), 0};
                taper(p - V{10, 10}, p, 3, 2, cream);
                taper(p - V{10, -10}, p, 3, 2, cream);
            }
    }
    auto shallows = [&](int index, float offset) {
        // Only the shoreline is cached. Volcanic sites move during play.
        const auto &area = index == g.level ? g.island : cache[index % 2];
        if (area.biome == Biome::Volcano && index != g.level)
            return;
        Random rng{area.terrain};
        for (auto pool : area.pools) {
            V p = project(pool.p) + V{offset, 0};
            float r = pool.r;
            float phase = rng.get(0, 6);
            if (area.biome == Biome::Cloud || area.biome == Biome::Desert) {
                highlandPool(area.biome, p, r, time + phase);
                continue;
            }
            if (area.biome == Biome::Jungle) {
                mud(p, r, phase, time, rng);
                continue;
            }
            if (area.biome == Biome::Volcano) {
                if (g.warningVents())
                    ventWarning(p, r, float(g.ventTick - g.ventWarningStart()) / geyserWarning,
                                reducedMotion);
                else if (g.steaming())
                    steamVent(p, r, phase, reducedMotion ? 0 : time, rng);
                continue;
            }
            if (area.biome == Biome::Tundra) {
                iceSheet(p, r, phase, time);
                continue;
            }
            patch(p, r * 1.06f, r * .8f, 0, phase, rgb(0xf9ebb0, 146));
            oval(p, r, r * .75f, rgb(0x38c7b2, 153));
            oval(p, r * .92f, r * .69f, rgb(0x127f9c, 96));
            for (int j = 0; j < 5; ++j) {
                float a = phase + j * 1.26f + time * .31f;
                arc(p, r, r * .75f, a, a + .78f, 2.1f, rgb(0xe3fff0, 209));
            }
            for (int j = 0; j < 22; ++j) {
                V u = dir(rng.get(0, 2 * pi)) * rng.get(.3f, .91f) * r;
                V q = p + project(u) + V{std::sin(time * 3 + j) * 4, 0};
                taper(q, q + V{rng.get(5, 18), 0}, 1.2f, 0, rgb(0xc3ffee, 183));
            }
            for (int j = -1; j <= 1; ++j) {
                V v = p + V{float(j * 12), 0};
                for (int k : {-1, 1})
                    taper(v + V{-5, float(k * 8)}, v + V{4, 0}, .9f, 2.3f, rgb(0xf4ffe8, 189));
            }
        }
    };
    shallows(g.level, 0);
    if (g.climbing())
        highlandPass(g, time);
    else if (g.atFork()) {
        Color seaColor = rgb(std::array{0x104959, 0x0b302c, 0x6485a2, 0x3c182d, 0x183f3e, 0xcd6341,
                                        0x549bd0}[int(g.island.biome)]);
        DrawRectangleGradientH(617, -450, 135, 900, Fade(seaColor, 0), seaColor);
        Random rng{3984};
        for (int i = 0; i < 222; ++i) {
            V p = V{901, 0} + rng.point(280, 440);
            p.x += 6 * std::cos(i + time);
            taper(p, p + V{rng.get(9, 48), 0}, rng.get(1, 3), 0, Fade(cream, .09f));
        }
        if (g.dropping())
            highlandPass(g, time);
        else
            bridges(g, time);
    } else if (entering)
        shallows(g.level - 1, -roomSpacing);
    else if (g.stage == Stage::Path)
        shallows(g.level + 1, roomSpacing);
    if (g.island.biome == Biome::Desert || g.island.biome == Biome::Cloud) {
        highlandWind(g.island.biome, time);
        return;
    }
    if (g.island.biome != Biome::Beach) {
        weather(g.island.biome, time, g.island.terrain);
        return;
    }
    for (int i = 0; i < 260; ++i) {
        float a = i * 2.4f;
        V p = shore(a, 97 + (i % 5) * 22 + std::sin(time + i) * 11, 41, id);
        if (g.stage == Stage::Path && p.x > 0 && (g.atFork() || std::abs(p.y) < 63))
            continue;
        float s = std::sin(time * 1.8f + i * 13.4f);
        taper(p, p + V{25 + 18 * s, 1}, 1.1f + s, 0, rgb(palette[id].surf, 150));
    }
    if (g.stage == Stage::Finish && g.room == 3 && (id == 0 || g.island.biome == Biome::Swamp)) {
        float wave = sat(float(g.timer) / bossFallTicks);
        for (int i = 0; i < 65; ++i) {
            V surf{(i - 32) * 22.f, 373 - wave * 114 + 17 * std::sin(time * 2 + i * .31f)};
            oval(surf, 30, 26, rgb(0xc7f3de, 196));
            oval(surf + V{0, 21}, 31, 38, rgb(0x309497));
        }
    }
    if (!id)
        sail({52, -339}, 94, time, cream);
    if (id == 2) {
        marker({-452, -169}, 113, time);
        marker({381, 227}, 88, time + .2f);
    }
    if (id == 1) {
        for (int i = 0; i < 56; ++i) {
            V root = shore(i * .109f, 54, 9, id);
            if (std::abs(root.y) < 90)
                continue;
            V top = root + V{9 + 7 * std::sin(time * 2 + i * .47f), -50.f - 11 * (i % 3)};
            taper(root, top, 3, 1.8f, ink);
            limb(top, top + V{2, -13}, 3, 4, rgb(0xd5803c));
            taper(root - V{0, 18}, top + V{-20, 12}, 3, 0, rgb(0x477745));
        }
    }
}
} // namespace salt
