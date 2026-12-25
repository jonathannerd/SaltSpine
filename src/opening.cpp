#include "cinema.hpp"

namespace salt {
namespace {
using namespace film;
constexpr Color gold = rgb(0xffb951), turquoise = rgb(0x157981), vermilion = rgb(0xd4392c);
float wave(float x, float t) {
    return .69f * std::sin(.016f * x + t * 2.6f) + .31f * std::sin(.036f * x + t * 3.9f);
}

// Long shelves of backlit cloud, with the lit rim broken up into smaller wisps.
void bank(V p, float width, int seed, Color shade, Color body, Color rim) {
    Frame f(p, width);
    Random rng{unsigned(seed)};
    for (int layer = 0; layer < 3; ++layer) {
        rng = Random{unsigned(seed)};
        for (int i = -5; i <= 5; ++i) {
            float r = (7 - std::abs(i)) * rng.get(8, 15);
            float x = i * 35.f;
            if (layer == 0)
                oval({x + 5, -r * .31f - 7}, r * 1.16f, r * .78f, rim);
            else if (layer == 1)
                oval({x, -r * .31f}, r * 1.2f, r * .78f, body);
            else
                oval({x - 4, 3}, r * 1.35f, r * .37f, shade);
        }
    }
    for (int i = 0; i < 6; ++i) {
        V q = rng.point(180, 16) + V{32, 19};
        taper(q, q + V{rng.get(56, 131), -3}, 4, 0, shade);
    }
}
void island(V p, float k, Color far, Color near, unsigned seed) {
    Frame f(p, k);
    Random rng{seed};
    for (int i = -3; i <= 3; ++i) {
        float x = i * 52.f, h = (4 - std::abs(i)) * rng.get(25, 56);
        V a{x - 78, 1}, b{x - 28, -h * .82f}, c{x + 5, -h}, d{x + 31, -h * .92f};
        quad(a, b, c, {x, 1}, far);
        quad({x - 11, 1}, c, d, {x + 73, 1}, near);
        tri(c, b, {x - 49, 0}, near);
        tri(d, {x + 23, -h * .81f}, {x + 29, -h * .47f}, far);
        for (int j = 0; j < 6; ++j)
            disk(mix(c, d, rng.get()), rng.get(2, 9), j % 2 ? far : near);
    }
    for (int i = 0; i < 17; ++i)
        oval({rng.get(-214, 214), rng.get(-35, -6)}, rng.get(38, 90), 3, far);
}

void seascape(float t, float squall, int horizon, float light, bool dawn) {
    Color glow = dawn ? rgb(0xffb48b) : rgb(0xffcd81);
    Color top = blend(dawn ? rgb(0x6166b4) : rgb(0x287fad), rgb(0x16203f), squall);
    Color low = blend(glow, rgb(0x84c9c8), squall);
    DrawRectangleGradientV(0, 0, 1280, horizon, top, low);
    float shift = t * (dawn ? 7 : 12);
    V star{light, horizon - (dawn ? 61.f : 121.f)};
    for (int i = 5; i > 0; --i)
        disk(star, 68 + i * i * 7, Fade(cream, .07f * (1 - squall)));
    disk(star, 71, Fade(rgb(0xfffac4), 1 - squall));
    Random rng{92};
    for (int i = 0; i < 45; ++i) {
        V a{rng.get(-80, 1340) - shift, horizon - rng.get(3, 207)};
        taper(a, a + V{rng.get(90, 361), -5}, rng.get(1, 6), 0, Fade(cream, .23f * (1 - squall)));
    }
    for (int i = 0; i < 6; ++i) {
        float depth = rng.get(.38f, .69f);
        V p{i * 310.f - shift * .62f, horizon - rng.get(5, 63)};
        bank(p, depth, i + 8, blend(glow, rgb(0x466385), squall),
             blend(rgb(0xffdf94), rgb(0x5e86a0), squall), blend(cream, low, squall));
    }
    for (int i = 0; i < 5; ++i) {
        V p{i * 532.f - 182 - shift * 1.53f, 94 + (i % 3) * 37.f};
        if (i == 2)
            p.x += 890 * (1 - squall);
        bank(p, 1.35f + .25f * (i % 2), i + 1, blend(rgb(0xee9480), rgb(0x233053), squall),
             blend(rgb(0xffcd86), rgb(0x343f65), squall), blend(cream, rgb(0x517793), squall));
    }
    island({-53 - shift * .1f, float(horizon)}, 1.7f, blend(rgb(0xaf7881), top, squall),
           blend(rgb(0x6c6280), rgb(0x273453), squall), 32);
    island({1320 - shift * .3f, float(horizon)}, dawn ? 1.64f : 1.07f,
           blend(rgb(0xba7a79), top, squall), blend(rgb(0x756586), rgb(0x253152), squall), 40);
    Color blueSea = blend(rgb(0x31889d), rgb(0x145974), squall);
    DrawRectangleGradientV(0, horizon, 1280, 720 - horizon, blueSea, rgb(0x0a334e));
    DrawRectangle(0, horizon, 1280, 3, Fade(cream, .6f * (1 - squall)));
    for (int i = 0; i < 310; ++i) {
        float u = rng.get(), x = rng.get(-110, 1340);
        if (i % 3 == 0)
            x = light + rng.get(-1, 1) * (76 + 166 * u);
        V p{x + 18 * std::cos(i + t * 1.4f), horizon + 360 * u * u};
        float width = rng.get(8, 77) * (.51f + u);
        bool glint = std::abs(p.x - light) < 83 + 94 * u;
        float flare = .5f + .5f * std::sin(t * 3 + i);
        Color c = glint ? blend(gold, cream, flare) : (i % 2 ? mint : dark);
        oval(p, width * (.38f + flare), 1 + 3 * u, Fade(c, (glint ? .71f : .24f) * (1 - .81f * squall)));
    }
}
void breaker(float t, float line, float height, Color water, Color crest) {
    auto edge = [&](float x) { return V{x, line + height * wave(x, t)}; };
    Random rng{938};
    for (int i = 0; i < 128; ++i) {
        V a = edge(10.f * i), b = edge(10.f * i + 10);
        quad(a, b, {b.x, 720}, {a.x, 720}, water);
        float h = std::max(0.f, line - a.y);
        quad(a, b, b + V{-12, 3 + h * .42f}, a + V{-12, 3 + h * .42f}, crest);
        float w = rng.get(1, 5);
        if (h > height * .31f) {
            float swell = sat(h / height);
            V q = a + V{0, -w * swell};
            oval(q, 7 + w, (w + .09f * height) * swell, foam);
            taper(q, q + V{-18 - w * 11, -3 * w}, w * .47f, 0, Fade(foam, swell));
            disk(q + V{-5 * w, -3 * w}, w * .45f, foam);
        }
    }
    for (int i = 0; i < 105; ++i) {
        float x = rng.get(-70, 1420) + 36 * std::sin(i + t);
        V a = edge(x) + V{0, rng.get(14, 128)};
        taper(a, a + V{rng.get(-210, -34), rng.get(-9, 9)}, rng.get(1, 6), 0,
              Fade(i % 4 ? crest : ink, rng.get(.11f, .54f)));
    }
}
void gulls(float t, float x, float y) {
    for (int i = 0; i < 5; ++i) {
        V p{x + i * 51 + t * 38, y + 29 * std::sin(t + i * 3.8f) - i * 8};
        float wing = 12 + 5 * std::sin(t + i);
        for (float s : {-1.f, 1.f}) {
            V joint = p + V{s * wing * .46f, -4 - 6 * std::cos(4 * t + i)};
            limb(p, joint, 2, 1.65f, ink);
            taper(joint, p + V{s * wing, -3 - 13 * std::cos(4 * t + i)}, 1.8f, 0, ink);
        }
    }
}
void weather(float t, float weight, bool still) {
    if (!still) {
        float flash = std::max(0.f, 1 - std::min(std::abs(t - 7), std::abs(t - 10)) * 4);
        if (flash > 0) {
            V p{t < 9 ? 961.f : 760.f, 84};
            Random rng{t < 9 ? 24u : 105u};
            for (int i = 0; i < 10; ++i) {
                V q = p + V{rng.get(-82, 40), rng.get(19, 60)};
                taper(p, q, 10, 5, Fade(mint, .25f * flash));
                taper(p, q, 5 - i * .4f, 3 - i * .3f, Fade(bone, flash));
                if (i % 3 == 0)
                    taper(q, q + V{59, 52}, 2, 0, Fade(foam, flash));
                p = q;
            }
            DrawRectangle(0, 0, 1280, 720, Fade(foam, .25f * flash));
        }
    }
    Random rain{3824};
    for (int i = 0; i < int(weight * (still ? 50 : 279)); ++i) {
        float y = std::fmod(t * rain.get(531, 894) + rain.get(0, 800), 800.f);
        float x = std::fmod(rain.get(0, 1460) - .55f * y + 1460, 1460.f);
        float k = rain.get(.37f, 1.21f);
        taper({x, y}, V{x, y} + V{-27, 46} * k, k * 1.5f, .1f, Fade(foam, k * .4f));
    }
}

constexpr V station{-182, -33};
void helm(Paint &art, float t, float squall, bool aboard) {
    Frame f(station);
    const V hub{40, -33};
    float turn = (.16f + .35f * squall) * std::sin(t * 2.5f);
    beam({40, 1}, hub, 4, timber);
    for (int i = 0; i < 8; ++i) {
        V axis = dir(turn + i * pi * .25f);
        limb(hub, hub + axis * 25, 2.4f, 2.4f, ink);
        limb(hub, hub + axis * 25, 1.1f, 1.2f, cedar);
        disk(hub + axis * 25, 1.2f, gold);
    }
    for (auto [w, c] : std::array<std::pair<float, Color>, 3>{{{6, ink}, {3.5f, timber}, {1, gold}}})
        arc(hub, 18, 18, 0, pi * 2, w, c);
    disk(hub, 6, ink);
    disk(hub, 4.5f, gold);
    disk(hub, 2, hull);
    if (aboard) {
        CaptainPose pose;
        pose.grip = 1;
        pose.left = hub + dir(turn + pi) * 18;
        pose.right = hub + dir(turn + pi * 1.25f) * 18;
        pose.look = -.45f * ease(5.1f, 6.7f, t) + .72f * ease(7.2f, 8.6f, t);
        pose.lean = 1 + squall * (2 + std::cos(t * 2.5f) * 3);
        pose.crouch = squall * (.18f + .13f * std::sin(t * 3.2f)) + .37f * ease(12.95f, 13.2f, t);
        art.captain(pose);
    }
}

// The sail and its insignia follow the same billowing surface as the wind picks up.
void mainsail(float t, float breakage) {
    auto cloth = [&](float u, float v) {
        float gust = std::sin(pi * v) * (19 + 5 * std::sin(4 * t + v * 5));
        float tear = breakage * std::pow(v, 4.f) * (std::sin(23 * u) * 12 - 9);
        return V{u * (92 + v * 7) + gust + v * 14,
                 -274 + 188 * v + (14 + v * 9) * (u * u - 1) + tear};
    };
    for (int i = -10; i < 10; ++i) {
        float u = i * .1f;
        for (int j = 0; j < 16; ++j) {
            float v = j / 16.f;
            bool stripe = j == 1 || j == 13 || j == 14 || i < -8 || i >= 8;
            Color c = stripe ? vermilion : (j == 0 || j == 15 ? gold : cream);
            float shade = .035f * ((i + 10) / 2 % 2) + .16f * std::abs(u - .3f) + .26f * (j > 12);
            quad(cloth(u, v), cloth(u + .1f, v), cloth(u + .1f, v + .0625f), cloth(u, v + .0625f),
                 blend(c, rgb(0x8d3840), shade));
        }
        stroke(cloth(u, 1), cloth(u + .1f, 1), 3, ink);
        for (float s : {-1.f, 1.f})
            stroke(cloth(s, (i + 10) * .05f), cloth(s, (i + 11) * .05f), 3, ink);
    }
    V center = cloth(0, .49f);
    arc(center, 31, 32, 0, 2 * pi, 3, vermilion);
    for (int i = 0; i < 8; ++i) {
        V a = dir(pi * i / 4);
        V point = center + a * (i % 2 ? 26.f : 46.f);
        tri(center, center + perp(a) * 10, point, vermilion);
        tri(center, center - perp(a) * 10, point, hull);
    }
    disk(center, 7, gold);
    beam({-108, -275}, {109, -275}, 3, timber);
    for (int i = -4; i <= 4; ++i)
        stroke({i * 22.f, -279}, {i * 22.f + 2, -270}, 4, cream);
}
void rigging(float t, float wreck) {
    V mast = turn({0, -326}, wreck * 68 * rad);
    for (V p : {V{-254, -84}, {-85, 1}, {202, -9}, {312, -62}})
        if (wreck < .35f || p.x > 0)
            stroke(p, mast, 2.6f, ink);
    beam({211, 1}, {314, -63}, 5, timber);
    stroke({243, 19}, {313, -61}, 3, ink);
    {
        Frame jib({136, 0}, 1, wreck * 86);
        beam({0, 0}, {0, -206}, 4, timber);
        stroke({0, -206}, {176, -62}, 3, ink);
        tri({4, -198}, {4, -38}, {162, -65}, ink);
        tri({7, -191}, {7, -42}, {153, -67}, rgb(0xffcd83));
        tri({7, -162}, {15, -50}, {140, -68}, vermilion);
        tri({15, -145}, {22, -58}, {124, -71}, cream);
    }
    Frame f({}, 1, wreck * 68);
    beam({0, 4}, {0, -345}, 7, hull);
    stroke({2, -8}, {2, -345}, 3, cedar);
    for (int s : {-1, 1})
        stroke({0, -316}, {s * 103.f, -275}, 2.5f, ink);
    V flag{-114, -331 + 8 * std::sin(t * 5)};
    tri({0, -344}, flag, {0, -312}, vermilion);
    taper({-5, -333}, flag + V{36, 0}, 3, 0, sun);
    disk({0, -345}, 6, gold);
    mainsail(t, wreck);
}
void merchantHull() {
    // Raised quarterdeck, glazed stern and tapering planks meeting at the bow.
    auto point = [](float x, float y) {
        float bend = x * x * x * x;
        return V{x * 270 * (1 - y * .26f), 108 * y - bend * (1 - y) * 38};
    };
    constexpr std::array boards{cedar, turquoise, hull, timber, hull, rgb(0x632e36), ink};
    for (int i = -16; i < 16; ++i) {
        float a = i / 16.f, b = (i + 1) / 16.f;
        for (int j = 0; j < 7; ++j) {
            float y = j / 7.f, z = (j + 1) / 7.f;
            quad(point(a, y), point(b, y), point(b, z), point(a, z),
                 blend(boards[j], ink, .04f * ((i + j + 16) % 4)));
            stroke(point(a, y), point(b, y), 2, dark);
        }
        stroke(point(a, 0), point(b, 0), 8, ink);
        stroke(point(a, 0), point(b, 0), 4, gold);
    }
    for (int i = -14; i <= 14; i += 2) {
        V p = point(i / 16.f, .42f);
        disk(p, 10, ink);
        disk(p, 7, cedar);
        disk(p, 5, dark);
        disk(p + V{-1, -2}, 2, gold);
    }
    for (float s : {-1.f, 1.f})
        beam(point(s, 0), point(s, 1), 4, timber);
    quad({-268, -33}, {-118, -33}, {-91, 9}, {-239, 9}, ink);
    quad({-262, -30}, {-121, -30}, {-98, 5}, {-241, 5}, hull);
    for (int i = 0; i < 5; ++i) {
        V a{-247.f + 26 * i, -25}, b = a + V{14, 0};
        quad(a, b, b + V{8, 24}, a + V{8, 24}, ink);
        for (int j = 0; j < 2; ++j) {
            V p = a + V{3.f + 3 * j, 2.f + 11 * j};
            quad(p, p + V{9, 0}, p + V{12, 9}, p + V{3, 9}, j ? gold : cream);
        }
    }
    beam({-270, -30}, {-117, -30}, 3, cedar);
    beam({-238, 7}, {-96, 7}, 2, gold);
    beam({-118, -30}, {-96, 7}, 3, timber);
    beam({-270, -30}, {-240, 8}, 3, timber);
}
void sternLight(float t) {
    beam({-254, -28}, {-254, -94}, 4, hull);
    beam({-264, -92}, {-225, -92}, 3, cedar);
    Frame lamp({-231, -92}, 1, 9 * std::sin(t * 3));
    stroke({}, {0, 14}, 2, dark);
    disk({0, 24}, 27, Fade(gold, .18f));
    disk({0, 24}, 17, Fade(gold, .24f));
    quad({-9, 17}, {9, 17}, {6, 35}, {-6, 35}, ink);
    quad({-6, 18}, {6, 18}, {4, 32}, {-4, 32}, gold);
    tri({-10, 17}, {0, 9}, {10, 17}, ink);
    oval({0, 25}, 3, 6, bone);
}
void merchant(Paint &art, V p, float k, float bank, float t, float damage) {
    Frame ship(p, k, bank);
    rigging(t, damage);
    sternLight(t);
    helm(art, t, ease(4.5f, 7.2f, t), true);
    for (int i = 0; i < 4; ++i)
        crate({38.f + i % 3 * 39 + 39 * (i / 3), -20.f - 39 * (i / 3)}, 19);
    merchantHull();
}

void reef(V origin, float size) {
    Frame f(origin, size);
    Random rng{974};
    for (int i = 0; i < 6; ++i) {
        V p{i * 66.f, 24};
        V a = p + V{-34, -rng.get(16, 61)}, b = p + V{21, -rng.get(56, 123)};
        tri(p - V{74, 0}, a, b, rgb(0xb47e7d));
        tri(p - V{74, 0}, b, p + V{91, 0}, rgb(0x474067));
        tri(p - V{12, 0}, b, p + V{91, 0}, ink);
        if (i == 1 || i == 4)
            continue;
        Frame fan(b + V{-8, 12}, rng.get(.55f, 1.05f), rng.get(-24, 24));
        // Forking staghorn corals, with worn tips and a darker base.
        const std::array<V, 9> joints{{{0, 0}, {-4, -34}, {6, -53}, {-31, -47}, {-29, -71},
                                        {26, -31}, {29, -53}, {38, -29}, {-5, -83}}};
        constexpr int parents[]{0, 0, 1, 1, 3, 0, 5, 5, 2};
        for (int pass : {0, 1}) {
            float w = pass ? 0 : 3;
            Random twigs{unsigned(194 + i)};
            for (int j = 1; j < 9; ++j) {
                V root = joints[parents[j]], end = joints[j];
                if (j == 8 || j == 7 || j == 6 || j == 4)
                    end += twigs.point(10, 9);
                Color c = pass ? (j > 3 ? coral : rgb(0xe64336)) : ink;
                limb(root, end, 9 + w, 6 + w, c);
                if (j >= 2) {
                    V tip = end + V{twigs.get(9, 23) * (j % 2 ? -1 : 1), twigs.get(-28, -9)};
                    limb(end, tip, 5 + w, 3 + w, c);
                    limb(mix(end, tip, .45f), tip - V{8, 4}, 3 + w, 2 + w, c);
                    if (pass) {
                        disk(tip, 3, cream);
                        taper(tip, root, 2, 0, gold);
                    }
                }
            }
        }
    }
}

void passage(Paint &art, float t) {
    float motion = art.reducedMotion ? .18f : 1.f;
    if (t < 4.5f) {
        seascape(t, 0, 395, 958, false);
        gulls(t, 556, 175);
        breaker(t, 477, 12, rgb(0x0c7587), rgb(0x56e0c9));
        V p{366 + 44 * t, 451 + motion * 6 * std::sin(t * 2)};
        float k = .88f + t * .017f;
        float roll = motion * 2 * std::sin(t * 1.7f);
        merchant(art, p, k, roll, t, 0);
        V bow = p + turn(V{226, 67} * k, roll * rad);
        spray(bow, 43, t * 1.3f);
        for (int i = 0; i < 6; ++i) {
            V aft = p + V{-212, 71.f + i * 3} * k;
            taper(aft, aft - V{225 + 65 * std::sin(t * 4 + i), 3.f * i}, 4, 0, i % 2 ? mint : foam);
        }
        breaker(t, 521, 13, rgb(0x125775), rgb(0x37c2c4));
        breaker(t * 1.4f, 594, 21, rgb(0x103b5a), rgb(0x228799));
    } else if (t < 9) {
        float squall = ease(4.5f, 7, t);
        seascape(t, squall, 396, 1080, false);
        breaker(t, 471, 11 + 44 * squall, rgb(0x125775), rgb(0x37b6be));
        float k = 3.63f + motion * (t - 4.5f) * .22f;
        V ground{423, 521 + motion * 15 * std::sin(3 * t)};
        {
            Frame camera(ground, k, motion * (1 + 4 * squall) * std::sin(2 * t));
            Frame stern(-station);
            sternLight(t);
            beam({-254, -83}, {-224, -162}, 1, hull);
            for (int i = 0; i < 5; ++i) {
                V p{-247.f + i * 29, -30};
                beam(p, p + V{0, -18}, 1, timber);
            }
            beam({-250, -48}, {-123, -48}, 1.4f, cedar);
            beam({-84, 7}, {-56, -194}, 1, hull);
            crate({-64, -23}, 23);
            helm(art, t, squall, true);
            merchantHull();
        }
        weather(t, squall, art.reducedMotion);
    } else {
        float impact = ease(13, 13.32f, t);
        float wreck = ease(13.17f, 14.9f, t);
        seascape(t, 1, 390, 1050, false);
        breaker(t, 431, 34, rgb(0x155772), rgb(0x51adc0));
        float roll = -11 * impact + 19 * wreck + motion * (1 - wreck) * std::sin(t * 2.4f) * 6;
        V pos{292 + 92 * std::min(t - 9, 4.f) - 21 * impact,
              427 - 11 * impact + 54 * wreck + motion * 19 * std::cos(t * 2.4f)};
        merchant(art, pos, 1, roll, t, wreck);
        V bow = pos + turn({227, 57}, roll * rad);
        spray(bow, 61, t * 1.35f);
        reef({883 + 39 * std::max(0.f, 13 - t), 545}, 1);
        breaker(t, 503, 20, rgb(0x0b425b), rgb(0x218899));
        if (t > 13) {
            float v = sat((t - 13) / 1.4f);
            Random sprayRng{4195};
            for (int i = 0; i < 89; ++i) {
                float u = sat(v * sprayRng.get(.95f, 1.92f));
                V q = V{877, 486} + V{sprayRng.get(-287, 154) * u,
                                      125 * u - u * (1 - u) * sprayRng.get(390, 1140)};
                if (i % 9 == 0) {
                    V d = dir(i + 7 * u) * (1 - u);
                    taper(q - d * 27, q + d * 23, 7 * (1 - u), 0, cedar);
                } else {
                    V d = unit(q - V{877, 486});
                    float w = (1 - u) * sprayRng.get(3, 13);
                    taper(q, q - d * (w * 7), w, 0, i % 3 ? foam : rgb(0x73d9d8));
                    disk(q, w, i % 3 ? foam : rgb(0x73d9d8));
                }
            }
        }
        breaker(1.24f * t, 582, 46, dark, rgb(0x287589));
        weather(t, 1, art.reducedMotion);
    }
}

// Work in the boat's space. The wrists track a fixed point on the shaft
// through the whole stroke, even as the boat rolls independently.
void row(Paint &art, float t, float grip, float jump, V from, float rest) {
    float phase = t * 3.83f;
    bool flip = grip > 0;
    V hand{10 + 6 * std::cos(phase), -18 + 4 * std::sin(phase)};
    V blade = hand + dir(1.32f + .79f * std::cos(phase)) * (69 + 12 * std::sin(phase));
    if (flip) {
        hand.x = -hand.x;
        blade.x = -blade.x;
    }
    V start = mix({-59, -52}, hand, grip), end = mix({17, 45}, blade, grip);
    start = mix(start, {-59, -52}, rest);
    end = mix(end, {17, 45}, rest);
    V seat{13, 9};
    V feet = mix(from, seat, jump) - V{0, jump * (1 - jump) * 176};
    float air = 4 * jump * (1 - jump);
    dinghyInterior();
    bool rowing = grip == 1 && rest == 0;
    V handle = rowing ? start + unit(end - start) * 15 : start;
    {
        Frame actor(feet);
        if (flip) {
            rlDrawRenderBatchActive();
            rlScalef(-1, 1, 1);
            rlDisableBackfaceCulling();
        }
        CaptainPose pose;
        pose.crouch = ease(.79f, 1, jump) * (1 - rest);
        pose.hang = air * .85f;
        pose.rowing = rowing;
        pose.lean = 4 * air + (3 + 5 * std::cos(phase)) * grip * (1 - rest);
        pose.grip = std::max(grip, air) * (1 - rest);
        V localHand = flip ? V{seat.x - hand.x, hand.y - seat.y} : hand - seat;
        V boatRight = hand + unit(blade - hand) * 12;
        V localRight = flip ? V{seat.x - boatRight.x, boatRight.y - seat.y} : boatRight - seat;
        pose.left = mix({-27, -49}, localHand, grip);
        pose.right = mix({32, -54}, localRight, grip);
        pose.look = .45f * (1 - jump);
        art.captain(pose);
        if (flip) {
            rlDrawRenderBatchActive();
            rlEnableBackfaceCulling();
        }
    }
    dinghyHull();
    // Let the blade pass in front of the boat, keeping the handle beneath the hands.
    dinghyOar(handle, end);
}
void escape(Paint &art, float t) {
    float move = ease(17.15f, 19.8f, t), motion = art.reducedMotion ? .15f : 1.f;
    seascape(t, 1, 374, 840, false);
    breaker(t, 461, 28, rgb(0x205676), rgb(0x409ba8));
    V ground{334 - move * 517, 330 + motion * 7 * std::sin(t * 2)};
    float k = 2.48f;
    {
        Frame camera(ground, k, 7);
        Frame stern(-station);
        sternLight(t);
        beam({-254, -83}, {-305, -159}, 1, hull);
        helm(art, t, 1, false);
        // Near edge of the broken quarterdeck.
        quad({-300, -32}, {-122, -32}, {-174, 160}, {-355, 181}, ink);
        for (int i = 0; i < 9; ++i) {
            V a{-126.f - i * 5, -24.f + i * 19};
            quad(a, a - V{182, 0}, a + V{-182, 16}, a + V{-4, 16}, i % 2 ? hull : timber);
            taper(a, a + V{24 - i * 4.f, -17}, 7, 0, cedar);
        }
        beam({-304, -30}, {-127, -30}, 3, cedar);
        beam({-284, -32}, {-284, 83}, 6, timber);
        for (int i = 0; i < 5; ++i) {
            V a{-247.f + 26 * i, -22};
            V b = a + V{14, 0};
            quad(a, b, b + V{8, 24}, a + V{8, 24}, ink);
            quad(a + V{3, 3}, b - V{1, -3}, b + V{5, 21}, a + V{9, 21}, gold);
            stroke(a + V{3, 12}, b + V{4, 12}, 2, hull);
        }
        beam({-260, 6}, {-123, 6}, 2, gold);
    }
    float jump = sat((t - 15.94f) / 1.06f);
    float splash = std::sin(pi * sat((t - 17) * 1.8f));
    V boat{765 + 166 * move, 492 + 18 * splash + motion * 15 * std::sin(t * 3.6f)};
    float roll = motion * std::cos(t * 3.6f) * 5;
    {
        Frame f(boat, k, roll);
        V from = turn((ground - boat) * (1 / k), -roll * rad);
        row(art, t, ease(17.15f, 17.9f, t), jump, from, 0);
    }
    if (splash > 0)
        spray(boat + V{-153, 28}, splash * 102, t);
    breaker(t, 541, 15, rgb(0x0e4a64), rgb(0x37adad));
    breaker(1.3f * t, 612, 32, dark, rgb(0x246786));
    weather(t, 1 - move * .74f, art.reducedMotion);
}

void palm(V anchor, float scale, float t) {
    Frame f(anchor, scale);
    V top{-86, -276};
    for (int i = 0; i < 14; ++i) {
        auto pt = [&](float u) { return mix({}, top, u) + V{24 * std::sin(pi * u), 0}; };
        V a = pt(i / 14.f), b = pt((i + 1) / 14.f);
        limb(a, b, 20 - i * .59f, 18 - i * .6f, ink);
        taper(a, b, 15 - i * .54f, 12 - i * .54f, hull);
        taper(a - V{10, 0}, b - V{8, 0}, 5, 2, cedar);
    }
    for (int s : {-1, 1})
        for (int i = 0; i < 4; ++i) {
            V d = dir(-1.38f + i * .64f + .05f * std::sin(t * 3 + i));
            d.x *= s;
            V joint = top + d * 119;
            V end = joint + d * 72 + V{0, 81};
            Color frond = i % 2 ? rgb(0x106865) : rgb(0x194954);
            tri(top, joint - V{0, 25}, end, frond);
            for (int j = 0; j < 8; ++j) {
                V p = mix(top, joint, j / 8.f);
                taper(p, p + (end - joint) * .81f, 17, 0, frond);
            }
            taper(top, joint, 6, 0, rgb(0x71b660));
        }
    for (V p : {V{1, 30}, {-15, 11}, {14, 4}})
        disk(top + p, 15, hull);
}
void ashore(Paint &art, float t) {
    float travel = ease(19.2f, 23.85f, t), rest = ease(23.85f, 24.65f, t);
    seascape(t - 19, 0, 362, 387, true);
    gulls(t - 19, 337, 229);
    breaker(t, 455, 10, turquoise, mint);
    breaker(t, 556, 14, rgb(0x129388), foam);
    float drift = 329 * (1 - travel);
    for (int i = 0; i < 5; ++i) {
        V p{1443 + drift * 1.5f, 626.f + 12 * i};
        Color color = std::array{foam, rgb(0xe6895e), rgb(0xffb669), rgb(0xffce7f), rgb(0xffd588)}[i];
        if (!i)
            p.x += 13 * std::sin(3 * t);
        oval(p, 767, 202, color);
    }
    Random rng{658};
    for (int i = 0; i < 80; ++i) {
        V p{drift + rng.get(951, 1354), rng.get(523, 700)};
        oval(p, rng.get(1, 11), rng.get(1, 4), i % 2 ? cream : cedar);
    }
    oval({1184 + drift, 505}, 84, 14, Fade(hull, .29f));
    palm({1211 + drift, 496}, 1.14f, t);
    float k = 1.14f + 1.14f * travel;
    V boat{247 + 568 * travel, 405 + 121 * travel};
    float tilt = std::lerp(11.f, .37f / rad, rest);
    float roll = (art.reducedMotion ? 0 : 4 * std::sin(t * 3) * (1 - travel)) - tilt * travel;
    boat.y += 7 * wave(boat.x, t) * (1 - travel);
    oval(boat + V{0, 43}, k * 99, k * 19, Fade(ink, .29f));
    {
        Frame f(boat, k, roll);
        row(art, t, 1, 1, {}, rest);
    }
    if (travel < 1) {
        float foamSize = std::min(1.f, (1 - travel) * 4);
        V wake = boat + turn(V{-51, 21} * k, roll * rad);
        for (int i = 0; i < 4; ++i)
            taper(wake + V{0, i * 3.f}, wake - V{(142 + 46 * std::cos(i + t * 4)) * foamSize, 0},
                  4 * foamSize, 0, Fade(i % 2 ? mint : foam, foamSize));
        if (foamSize > .15f)
            spray(boat + turn(V{65, 13} * k, roll * rad), foamSize * 43, 1.3f * t);
    }
    for (int i = 0; i < 9; ++i) {
        V p{1123.f + i * 29 + drift, 661.f + i % 3 * 6};
        V d = dir(-2.85f + i * .23f);
        taper(p, p + d * (98 + i % 4 * 29), 49, 0, i % 2 ? ink : rgb(0x114958));
    }
}
} // namespace

void Paint::opening(float t) {
    if (t < 15)
        passage(*this, t);
    else if (t < 19.5f)
        escape(*this, t);
    else
        ashore(*this, t);
}
} // namespace salt
