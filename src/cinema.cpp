#include "client.hpp"
#include "cinema.hpp"

namespace salt {
namespace {
using namespace film;
void cloud(V center, float scale, Color shade, Color light) {
    Frame frame(center, scale);
    oval({0, 9}, 148, 20, shade);
    for (auto puff : std::array<V, 5>{{{-94, 33}, {60, 48}, {-49, 55}, {4, 78}, {96, 26}}}) {
        V p{puff.x, -puff.y * .34f};
        oval(p, puff.y, puff.y * .78f, shade);
        oval(p - V{6, 9}, puff.y * .94f, puff.y * .69f, light);
    }
    oval({-17, 2}, 112, 13, light);
}
void sea(float t, float horizon, bool still) {
    DrawRectangleGradientV(0, 0, 1280, int(horizon) + 2, rgb(0x258fcc), rgb(0xffdf91));
    V star{967, horizon - 123};
    for (int i = 0; i < 13; ++i) {
        float a = i * 2 * pi / 13;
        tri(star, star + dir(a) * 1480, star + dir(a + .19f) * 1480, Fade(cream, .085f));
    }
    for (int i = 5; i > 0; --i)
        disk(star, 68 + i * 22, Fade(sun, .12f));
    disk(star, 69, rgb(0xfff5be));
    Random rng{207};
    for (int i = 0; i < 16; ++i) {
        float x = std::fmod(5200 + i * 423.f - t * (still ? 3 : 11), 1720.f) - 220;
        float y = i < 8 ? horizon - rng.get(12, 95) : rng.get(23, 123) - 51;
        float k = i < 8 ? .6f : 1.3f;
        cloud({x, y}, k * rng.get(.6f, 1.48f), rgb(0xffc591), rgb(0xffefd2));
    }
    for (int i = 0; i < 12; ++i) {
        float x = i * 128 - 117 - t * 4;
        float height = rng.get(18, 81);
        V peak{x + 76, horizon - height};
        tri({x - 42, horizon}, peak, {x + 193, horizon}, rgb(0x67a99f));
        tri({x - 42, horizon}, peak, {x + 71, horizon}, rgb(0x488b90));
    }
    DrawRectangleGradientV(0, int(horizon), 1280, 740 - int(horizon), rgb(0x38c3c0), rgb(0x0a597b));
    for (int i = 0; i < 199; ++i) {
        float y = rng.get(horizon, 721);
        float depth = (y - horizon) / (721 - horizon);
        float x = std::fmod(rng.get(4096, 5536) - (12 + depth * 92) * t, 1440.f) - 70;
        V p{x, y + std::sin(t * 3 + i) * 2};
        Color glint = std::abs(x - star.x) < 40 + depth * 150 ? sun : foam;
        taper(p, p + V{rng.get(8, 49) * (1 + depth), 0}, 1 + depth * 1.8f, 0,
              Fade(glint, rng.get(.12f, .69f)));
    }
    for (int i = 0; i < 6; ++i) {
        V p{183 + i * 45.f + 48 * t, 172 + 56 * std::sin(i * .9f + t * .4f)};
        for (int s : {-1, 1}) {
            V joint = p + V{s * 10.f, -6 + 4 * std::sin(i + t * 6)};
            taper(p, joint, 2.2f, 1.6f, dark);
            taper(joint, joint + V{s * 9.f, 3 + 7 * std::sin(i + t * 6)}, 1.6f, 0, dark);
        }
    }
}
void swell(float t, float y, float height, Color water, bool still) {
    auto wave = [&](float x) {
        float phase = x * .022f + t * (still ? .64f : 2.8f);
        return V{x, y + height * (.8f * std::sin(phase) + .34f * std::sin(phase * 2 + t))};
    };
    for (int i = 0; i < 160; ++i) {
        V a = wave(i * 8), b = wave(i * 8 + 8);
        quad(a, b, {b.x, 729}, {a.x, 729}, water);
        quad(a, b, b + V{0, 16}, a + V{0, 16}, Fade(mint, .16f));
        if (a.y < y)
            stroke(a, b, 4, Fade(foam, .84f));
        if (i % 7 == 0)
            taper(a + V{0, 35}, b + V{32, 37}, 2, 0, Fade(foam, .28f));
    }
}
} // namespace
void film::spray(V p, float size, float t) {
    Random rng{2819};
    for (int i = 0; i < 53; ++i) {
        float u = std::fmod(t + rng.get(), 1.f);
        V q = p + V{rng.get(-1, 1) * u, -u * (1 - u) * rng.get(.8f, 4.f)} * size;
        oval(q, (1 - u) * 12, (1 - u) * 7, Fade(i % 3 ? bone : mint, .84f));
    }
}
void film::crate(V p, float r, float angle) {
    Frame f(p, r / 20, angle);
    DrawRectangle(-21, -21, 42, 42, ink);
    DrawRectangle(-18, -18, 36, 36, timber);
    for (int i : {-12, 0, 12})
        stroke({float(i), -17}, {float(i), 17}, 2, hull);
    stroke({-15, 15}, {15, -15}, 5, cedar);
    stroke({-17, -17}, {17, -17}, 5, cream);
    for (int s : {-1, 1})
        stroke({-16, s * 16.f}, {16, s * 16.f}, 4, cedar);
}
namespace {
void crew(V feet, float scale, float t) {
    Frame f(feet, scale);
    V hip{0, -31}, chest{5, -54}, head{10, -71};
    Color skin = rgb(0xc36b47);
    for (int s : {-1, 1}) {
        V knee = hip + V{10 + s * 9.f, 14};
        V boot{s * 12.f, -4};
        beam(hip, knee, 6, rgb(0x2b4266));
        beam(knee, boot, 4, hull);
        stroke(boot, boot + V{9, 0}, 8, ink);
        stroke(knee, knee + V{-3, 7}, 7, cream);
    }
    beam(hip, chest, 11, coral);
    stroke(hip - V{1, 4}, chest + V{6, 3}, 5, cedar);
    disk(hip + V{4, -5}, 4.5f, sun);
    disk(head, 15, ink);
    disk(head, 12, skin);
    disk(head + V{8, 1}, 2.6f, ink);
    taper(head + V{4, -4}, head + V{12, -3}, 2, 1, ink);
    Color band = rgb(0xe34836);
    quad(head + V{-15, -2}, head + V{-10, -15}, head + V{4, -16}, head + V{18, -7}, band);
    tri(head - V{14, 10}, head - V{1, 0}, head + V{-19, 9}, band);
    stroke(head - V{13, 5}, head + V{14, -6}, 3, sun);
    limb(chest - V{8, 2}, chest + V{10, 1}, 5, 5, coral);
    for (int s : {-1, 1}) {
        V hand = chest + V{s * 11.f + 5, 21 - 8.f * s};
        if (s == 1)
            hand = chest + V{23 + std::sin(t * 7) * 8, -35};
        V elbow = mix(hand, chest, .53f) + V{-5, 8};
        beam(chest, elbow, 4, skin);
        beam(elbow, hand, 3, skin);
        disk(hand, 4, cream);
    }
}
void canvas(V origin, float width, float height, float t, Color cloth, Color border) {
    Frame f(origin);
    auto node = [&](float x, float v) {
        float curve = std::sin(v * pi);
        float billow = curve * (18 + 5 * std::sin(t * 3 + v * 4));
        return V{x * width * (1 + .1f * curve) + billow + 12 * v,
                 height * v - (9 + v * 19) * (1 - x * x)};
    };
    for (int i = 0; i < 10; ++i) {
        float x = i * .2f - 1;
        for (int j = 0; j < 10; ++j) {
            float v = .1f * j;
            Color c = !i || i == 9 || j == 9 || !j ? border : cloth;
            Color shade = blend(c, ink, (i % 2) * .042f + .07f * (i < 3) + .27f * (j >= 8));
            quad(node(x, v), node(x + .2f, v), node(x + .2f, v + .1f), node(x, v + .1f), shade);
        }
        stroke(node(-1, i * .1f), node(-1, (i + 1) * .1f), 3, ink);
        stroke(node(1, i * .1f), node(1, (i + 1) * .1f), 3, ink);
        stroke(node(x, 1), node(x + .2f, 1), 3, ink);
    }
    beam({-width - 14, 0}, {width + 14, -2}, 3, hull);
    V sigil = node(0, .52f);
    float r = height * .22f;
    for (int i = 0; i < 8; ++i) {
        V axis = dir(i * pi * .25f);
        taper(sigil, sigil + axis * (i % 2 ? r * .63f : r), r * .21f, 0, border);
    }
    disk(sigil, r * .28f, sun);
}

// The deck runs from x=-265 to 245 at y=0. Keep a clear landing area aft.
void ship(V deck, float k, float roll, float t) {
    Frame f(deck, k, roll);
    Color cloth = rgb(0xfde6ac);
    Color trim = rgb(0x086d79);
    beam({-118, 0}, {0, -286}, 1, hull);
    beam({203, 0}, {305, -64}, 5, timber);
    beam({249, 20}, {305, -64}, 1, ink);
    {
        for (float x : {-231.f, 129.f, 298.f})
            stroke({0, -284}, {x, x > 260 ? -63.f : 8.f}, 2.8f, dark);
        beam({0, 4}, {0, -319}, 7, timber);
        stroke({-2, -2}, {-2, -316}, 3, cedar);
        for (int i = 0; i < 8; ++i) {
            float u = i / 8.f;
            V a = mix({-110, 0}, {0, -286}, u);
            stroke(a, {-u * 4, a.y}, 2, hull);
        }
        tri({0, -318}, {-127, -296 + 10 * std::sin(t * 5)}, {0, -277}, trim);
        taper({-10, -307}, {-78, -297}, 4, 0, sun);
        disk({0, -318}, 6, sun);
        canvas({-2, -260}, 83, 191, t, cloth, trim);
        tri({113, -219}, {125, -44}, {272, -68}, ink);
        tri({118, -209}, {131, -50}, {262, -72}, cloth);
        tri({128, -192}, {139, -62}, {251, -76}, trim);
        tri({139, -151}, {148, -69}, {234, -81}, cloth);
        beam({110, 0}, {110, -233}, 4, cedar);
        stroke({110, -231}, {305, -64}, 2, ink);
        stroke({-225, -32}, {-134, -37}, 6, cedar);
        stroke({-133, -39}, {-133, 0}, 6, hull);
    }
    for (int i = 0; i < 4; ++i)
        crate({40.f + (i % 3) * 39 + 40 * (i / 3), -17.f - 35 * (i / 3)}, 19, 2.f * (i % 2));
    crew({-88, -1}, .9f, t);
    crew({162, -9}, .81f, t);
    auto vertex = [](float x, float v) {
        float lift = std::pow(std::abs(x), 4.f);
        return V{(x * 268 + x * x * 7) * (1 - v * .24f), v * 98 - lift * (35 - 27 * v)};
    };
    for (int i = 0; i < 24; ++i) {
        float x = i / 12.f - 1, b = x + 1 / 12.f;
        for (int j = 0; j < 6; ++j) {
            float y = j / 6.f, z = (j + 1) / 6.f;
            auto c = std::array{cedar, hull, timber, hull, rgb(0x56333a), ink}[j];
            quad(vertex(x, y), vertex(b, y), vertex(b, z), vertex(x, z),
                 blend(c, ink, .05f * ((i + j) % 3)));
            stroke(vertex(x, y), vertex(b, y), 2, ink);
        }
        stroke(vertex(x, 0), vertex(b, 0), 8, ink);
        stroke(vertex(x, 0), vertex(b, 0), 3, sun);
    }
    for (int i = -11; i <= 11; i += 2) {
        V port = vertex(i / 12.f, .41f);
        disk(port, 10, cedar);
        disk(port, 8, dark);
        disk(port + V{-1, -1}, 4, cream);
    }
    for (int s : {-1, 1})
        beam(vertex(s, 0), vertex(s, 1), 3, timber);
}
void glider(V p, float k, float bank, float t, float spread) {
    Frame f(p, k, bank);
    float span = 66 + spread * 116;
    V peak{0, -71 - spread * 54};
    for (float s : {-1.f, 1.f}) {
        V tip{span * s, -25 + 5 * std::sin(t * 4 + s)};
        V inner{0, -58};
        for (int i = 0; i < 8; ++i) {
            auto hem = [&](float u) {
                return mix(inner, tip, u) + V{0, -24 * std::sin(pi * u)};
            };
            V a = hem(i / 8.f), b = hem((i + 1) / 8.f);
            tri(peak, a, b, i == 7 ? cream : i % 2 ? sailBlue : rgb(0x5182e3));
            quad(a, b, mix(b, peak, .13f), mix(a, peak, .13f), i == 7 ? coral : sun);
            stroke(a, b, 3, ink);
            if (i % 2 == 0)
                stroke(a, peak, 1.7f, ink);
        }
        beam(peak, tip, 2.3f, cedar);
        stroke(tip, {s * 34, 0}, 2, ink);
        stroke(peak, {s * 33, 0}, 2, ink);
    }
    beam({-83, 0}, {72, 0}, 2.6f, timber);
    quad({62, 0}, {74, -7}, {96, 0}, {74, 7}, dark);
    tri({66, 0}, {75, -5}, {91, 0}, foam);
    tri({66, 0}, {75, 5}, {91, 0}, mint);
    for (int i = 0; i < 4; ++i)
        stroke({45.f + 4 * i, 4}, {42.f + 4 * i, -4}, 3, sun);
}
void rescue(Paint &art, float t, bool still, bool landed) {
    float dive = ease(6, 11, t);
    float approach = ease(8.6f, 11.8f, t);
    float horizon = std::lerp(175.f, 388.f, dive);
    sea(t, horizon, still);
    V deck{std::lerp(958.f, 740.f, approach) + 27 * std::sin(t * .9f),
           486 + (still ? 0 : 6 * std::sin(t * 3))};
    float k = .31f + .87f * approach;
    float roll = still ? 0 : std::sin(t * 1.8f) * 2;
    float bob = still ? 0 : std::sin(t * 2.7f);
    ship(deck, k, roll, t);
    V landing = deck + turn({-167 * k, -4}, roll * rad);
    spray(deck + V{209, 71} * k, k * 52, t * 1.5f);
    swell(t, deck.y + k * 77, k * 12, rgb(0x0d7991), still);
    for (int j = 0; j < 15; ++j) {
        V p{(j * 347 % 1352) - 55.f - dive * 185 + 32 * std::sin(t * .27f + j),
            (j * 223 % 285) + 151.f - 593 * dive};
        cloud(p, 1.08f + .24f * (j % 3), rgb(0x95b6e7), rgb(0xe7fcff));
    }
    float launch = ease(5.75f, 7.64f, t);
    float fold = ease(11.52f, 12.3f, t);
    if (launch < 1) {
        Frame cliff({-714 * launch, 88 * launch});
        for (int i = 0; i < 10; ++i)
            cloud({i * 85.f - 176, 619 + 48.f * (i % 3)}, 1.91f, rgb(0x6a90d2), rgb(0xb1dbfd));
        oval({122, 515}, 517, 119, rgb(0x9dc8fa));
        oval({118, 487}, 517, 111, bone);
        for (int i = 0; i < 7; ++i)
            cloud({i * 91.f - 50, 592 + 18 * std::sin(i * 3.f)}, .79f, rgb(0xa5cefa), foam);
        oval({424, 441}, 99, 16, Fade(ink, .19f * (1 - launch)));
    }
    float lift = ease(4.7f, 5.72f, t);
    float rig = ease(2.75f, 4.96f, t);
    float lean = ease(2.2f, 3, t) * (1 - lift);
    float swing = std::sin(pi * ease(6, 12, t));
    V from{398 + 49 * lift + swing * 186, 438 - 119 * launch + swing * 59 + 8 * bob * launch};
    V feet = mix(from, landing, ease(9.9f, 12, t));
    float scale = 1.73f - .89f * launch + .34f * ease(9.6f, 12, t);
    float bank = launch * (still ? 0 : 6 * std::sin(t * 2)) * (1 - approach);
    {
        Frame actor(feet, scale);
        CaptainPose pose;
        pose.crouch = lean;
        pose.lean = 8 * lean;
        pose.hang = launch * (1 - ease(11, 12, t));
        pose.look = .3f * (1 - lift);
        pose.cape = 1 - ease(2.4f, 3.08f, t);
        pose.grip = 1 - fold;
        if (t < 3.08f) {
            V hand = mix({24, -33}, {28, -10}, lean);
            V axis = turn({0, -1}, .14f + 1.39f * lean);
            beam(hand - axis * 35, hand + axis * 93, 1.8f, timber);
            V tip = hand + axis * 93;
            tri(tip - perp(axis) * 5, tip + perp(axis) * 5, tip + axis * 19, mint);
            pose.left = hand - axis * 9;
            pose.right = hand + axis * 9;
        } else if (fold < 1) {
            V joint = mix({28, -10}, {0, -85}, lift);
            glider(joint + V{-323 * fold, 25 * fold}, 1 - fold * .76f, bank + 18 * fold, t, rig);
            V arm = turn({10 + lift * 10, 0}, bank * rad);
            pose.left = joint - arm;
            pose.right = joint + arm;
        }
        art.captain(pose);
    }
    if (!still && t > 6.45f && t < 9.3f)
        for (int i = 0; i < 6; ++i) {
            float u = sat((t - 6.45f - i * .17f) / 1.85f);
            cloud({1385 - 1772 * u, 854 - 985 * u + 161 * std::sin(i * 3.6f)}, 1.52f,
                  rgb(0xadcbfc), rgb(0xe6fbff));
        }
    if (t > 12 && !landed)
        for (int i = 0; i < 7; ++i) {
            V d = dir(-.55f - i * .36f);
            V center = deck + V{-100, -103};
            float u = sat((t - 12) * 1.6f);
            taper(center + d * (36 + 19 * u), center + d * (36 + 53 * u), 4, 0,
                  Fade(sun, std::sin(pi * u)));
        }
}
} // namespace

void Client::cinema() {
    bool intro = g.stage == Stage::Opening;
    bool saved = g.stage == Stage::Won;
    float t = saved ? 14 + std::fmod(uiTime, 60.f) : std::max(0.f, g.timer + art.alpha - 1) * step;
    if (intro)
        art.opening(t);
    else
        rescue(art, t, save.reduced, saved);
    if (saved)
        return;
    // The two short acts share their letterbox and scannable captions.
    DrawRectangle(0, 0, 1280, 45, dark);
    DrawRectangle(0, 645, 1280, 75, dark);
    DrawRectangle(0, 644, 1280, 2, rgb(0xc59054));
    art.label(intro ? "I     /     THE WRECK" : "II     /     THE LAST CROSSING", {43, 23}, 17,
              sun, 0, false, 2);
    art.label("Enter    Skip", {1237, 23}, 18, cream, 1);
    struct Line {
        float start, end;
        const char *words;
    };
    constexpr Line voyage[] = {
        {0, 4.5f, "Three days from port, my hold was full of silk."},
        {4.5f, 9, "Then the wind turned."},
        {9.6f, 13.5f, "I saw the reef too late."},
        {15, 19.5f, "One little boat was still afloat."},
        {20, 25, "At first light, I found land."},
    };
    constexpr Line flight[] = {
        {0, 2.9f, "Far below, I spotted a merchant ship."},
        {2.9f, 6, "My cape for a sail. My spear for a spar."},
        {6, 12, "One chance to catch the wind."},
        {12, 14, "They saw me. I was going home."},
    };
    auto captions = [&](auto &lines) {
        for (auto &line : lines)
            if (t >= line.start && t < line.end) {
                float opacity = ease(0, .24f, std::min(t - line.start, line.end - t));
                art.label(line.words, {640, 681}, 30, Fade(cream, opacity));
            }
    };
    if (intro)
        captions(voyage);
    else
        captions(flight);
    float fade = 1 - ease(0, .55f, t);
    if (intro)
        fade = std::max({fade, ease(24.5f, 25, t), 1 - ease(0, .55f, std::abs(t - 19.5f))});
    if (fade > 0)
        DrawRectangle(0, 45, 1280, 600, Fade(dark, fade));
}
} // namespace salt
