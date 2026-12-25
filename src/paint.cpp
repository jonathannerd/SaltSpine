#include "paint.hpp"
#include "rlgl.h"
namespace salt {
void Paint::init() {
    initMask();
    frame = LoadRenderTexture(2560, 1440);
    SetTextureFilter(frame.texture, TEXTURE_FILTER_BILINEAR);
    auto font = [](const char *file, int size) {
        auto base = std::string(GetApplicationDirectory());
        if (!DirectoryExists((base + "assets").c_str()))
            base += "../Resources/";
        auto f = LoadFontEx((base + "assets/" + file).c_str(), size, nullptr, 0);
        SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
        return f;
    };
    text = font("Barlow-SemiBold.ttf", 56);
    display = font("AlegreyaSC-Bold.ttf", 150);
}
void Paint::close() {
    if (maskProgress >= 0)
        UnloadShader(mask);
    for (auto m : map)
        if (m.id)
            UnloadRenderTexture(m);
    UnloadRenderTexture(frame);
    UnloadFont(text);
    UnloadFont(display);
}
void Paint::begin(const Game &g) {
    // Keep only the two adjacent islands in memory. Prepare the far shore during the draft.
    auto prepare = [&](int level) {
        int slot = level % 2;
        auto &old = cache[slot];
        if (cachedSeed[slot] == g.routeSeed && cachedLevel[slot] == level && old.biome == g.island.biome)
            return;
        cachedSeed[slot] = g.routeSeed;
        cachedLevel[slot] = level;
        old = level == g.level ? g.island : g.preview(level, g.island.biome);
        bake(slot);
    };
    prepare(g.level);
    if (g.level > 1 && cam.center.x < -92)
        prepare(g.level - 1);
    else if (g.room != 3 && (g.stage == Stage::Choice || g.stage == Stage::Path))
        prepare(g.level + 1);
    BeginTextureMode(frame);
    ClearBackground(ink);
    BeginMode2D({{}, {}, 0, 2});
}
void Paint::end(Viewport v) {
    EndMode2D();
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(frame.texture, {0, 0, 2560, -1440},
                   {v.edge.x, v.edge.y, 1280 * v.scale, 720 * v.scale}, {}, 0, WHITE);
    EndDrawing();
}
void Paint::capture(const char *file) {
    Image img = LoadImageFromTexture(frame.texture);
    ImageFlipVertical(&img);
    ImageResize(&img, 1280, 720);
    ExportImage(img, file);
    UnloadImage(img);
}
void Paint::label(const std::string &msg, V p, float size, Color c, float align, bool serif,
                  float spacing) {
    Font f = serif ? display : text;
    auto dim = MeasureTextEx(f, msg.c_str(), size, spacing);
    p.x -= dim.x * align;
    p.y -= size * .5f;
    DrawTextEx(f, msg.c_str(), rv(p), size, spacing, c);
}
void Paint::cord(const Game &g, bool marks) {
    auto &l = g.line;
    if (!l.on)
        return;
    V a = project(l.base), b = project(g.h.p), n = perp(unit(b - a));
    bool taut = false;
    for (auto &e : g.pack)
        if (e.grace) {
            taut = true;
            if (marks) {
                V p = project(e.contact);
                for (int s : {1, -1}) {
                    stroke(p + n * (9 * s), p + n * (19 * s), 6, ink);
                    stroke(p + n * (9 * s), p + n * (19 * s), 3, sun);
                }
            }
        }
    if (marks)
        return;
    Color col = len(l.base - g.h.p) > strain ? red : l.boost ? mint : taut ? bone : sun;
    for (int j = 0; j < 2; ++j) {
        V last = a;
        for (int i = 1; i <= 24; ++i) {
            float t = i / 24.f;
            V p = mix(a, b, t) + n * (taut ? 0 : 4 * std::sin(t * pi) * std::sin(t * 10 + time * 6));
            stroke(last, p, j ? 2.6f : 5, j ? col : ink);
            last = p;
        }
    }
    if (l.boost) {
        V knot = mix(a, b, std::fmod(time * 2, 1.f));
        disk(knot, 10, rgb(0x89f8ec, 108));
        disk(knot, 5, bone);
    }
    oval(a, 11, 4, rgb(0x182432, 120));
    limb(a, a - V{4, 30}, 3, 5, ink);
    taper(a, a - V{4, 30}, 1, 3.5f, cream);
    for (int i = 0; i < 3; ++i)
        stroke(a - V{8, 24.f - i * 3}, a + V{2, -21.f + i * 3}, 2, i == 1 ? red : sun);
}
namespace {
void plume(const Pool &vent, float time, float pressure) {
    V base = project(vent.p);
    float r = vent.r;
    float phase = std::abs(vent.p.x * .053f + vent.p.y * .07f);
    float surge =
        std::pow(.5f + .5f * std::sin(time * (1.85f + .47f * std::cos(phase)) + phase * 2.37f), 2.f);
    float height = std::lerp(24.f, 64 + r * .85f + surge * 94, pressure);
    Color cool = rgb(0x90b6ca), blueWhite = rgb(0xc5dfe6), snow = rgb(0xf4fbef);
    V top = base + V{r * .19f * std::sin(time * 1.6f + phase) - 10, -height};
    // The opaque body persists between bursts. Only the loose spray fades.
    oval(base, r * .98f, r * .68f, cool);
    taper(base, top, r * .88f, r * .4f, blueWhite);
    for (int i = 0; i < 29; ++i) {
        float u = std::fmod(phase + i * .387f + time * .56f, 1.f);
        float s = i % 2 ? 1 : -1;
        V center =
            mix(base, top, u) + V{s * r * (.62f - u * .37f + .09f * std::sin(3 * i + time * 3)), 0};
        float radius = r * (.31f + .063f * std::sin(1.4f * i) + .04f * u) * sat((1 - u) * 7);
        disk(center, radius, i % 2 ? rgb(0xb4d1df) : rgb(0xe0eeec));
        disk(center - V{4, 6}, radius * .85f, i % 2 ? blueWhite : snow);
    }
    for (int i = 0; i < 17; ++i) {
        float offset = std::sin(i * 1.75f + phase);
        float u = std::fmod(time * 1.1f + i * .318f + phase, 1.f);
        V start = base + V{r * offset * .5f, 14};
        V end = top + V{r * offset * .28f, 28 * std::cos(i * 2.4f) + 14 * std::sin(time * 4 + i)};
        taper(start, end, 8, 1.2f, i % 3 ? snow : rgb(0xafdae4));
        taper(mix(start, end, u), mix(start, end, u + .13f), 3, 0, WHITE);
    }
    // Broad overlapping banks at the base and broken clouds at the tip of the jet.
    for (int layer = 0; layer < 3; ++layer) {
        for (int i = 0; i < 13; ++i) {
            float a = phase + i * 2.4f;
            V center = base + V{std::cos(a) * r * .68f, std::sin(a) * r * .39f};
            float radius = r * (.29f + .067f * std::sin(time * 3 + i * 3 + phase));
            center += V{std::sin(a + time) * 5, -9.f * layer + 5 * std::cos(2 * time + a)};
            if (layer == 0)
                oval(center, radius * 1.2f, radius, cool);
            if (layer == 1)
                oval(center, radius * 1.17f, radius, blueWhite);
            if (layer == 2)
                oval(center, radius * .93f, radius * .85f, i % 3 ? snow : rgb(0xdceeed));
        }
    }
    for (int i = 0; i < 18; ++i) {
        float u = std::fmod(phase + i * .43f + time * .78f, 1.f);
        float size = r * (.17f + .105f * std::sin(2.4f * i)) * std::sin(pi * u);
        V q = top + V{std::sin(2.47f * i) * r * (u + .26f), 21 - 49 * std::sin(u * pi)};
        oval(q, size, size * .88f, Fade(snow, .91f - u * .68f));
    }
    for (int i = 0; i < 57; ++i) {
        float f = std::fmod(time * .88f + phase + .137f * i, 1.f);
        float side = std::sin(13.72f * i);
        float h = height * (.51f + .76f * std::abs(std::cos(2.83f * i)));
        V drop = base + V{side * f * 2 * r, -4 * h * f * (1 - f)};
        taper(drop, drop + V{-side * 3, 29 * (.5f - f)}, 2.6f, 0, Fade(snow, 1 - f * f));
    }
}
} // namespace
void Paint::world(const Game &g) {
    EndMode2D();
    V kick = dir(time * 1025.f) * (shake * 72);
    if (!reducedMotion && !g.paused) {
        for (const auto &e : g.pack) {
            if (!e.arriving())
                continue;
            float ticks = e.age + alpha - 1;
            float impact = sat((ticks - e.touchdown()) / 30);
            if (ticks >= e.touchdown() && !e.flyer()) {
                float strength = (e.type == Raptor ? 4.f : 9.f) * (1 - impact) * (1 - impact);
                kick += V{std::sin(ticks * .74f) * .58f, std::cos(ticks * .51f)} * strength;
            }
            if (!e.rank) {
                float tremor = e.entrance(alpha).roar;
                kick += V{std::sin(ticks * .58f), std::cos(ticks * .72f)} *
                        (4.f * tremor * sat((callTick + 70 - ticks) / 30));
            }
        }
    }
    BeginMode2D({rv(V{1280, 760} + kick), rv(project(cam.center)), 0, cam.zoom * 2});
    sea(g);
    ground(g);
    if (g.room == 3 && g.island.boss == Dinosaur::Rex) {
        // A basalt shelf on the far rim gives the rex a visible launch point.
        for (int j = -2; j <= 2; ++j) {
            V q = rexPerch + V{j * 35.f, 5.f * std::abs(j)};
            V top = q - V{0, 13}, base = q + V{0, 21};
            quad(q - V{22, 0}, top, q + V{23, 0}, base, rgb(0x553353));
            tri(q - V{22, 0}, base, q - V{21, -15}, rgb(0x351e41));
            tri(q + V{22, 0}, base, q + V{20, 16}, rgb(0x231733));
            taper(q - V{21, 0}, top, 2, 1, rgb(0xf57a41));
        }
        oval(rexPerch, 61, 8, rgb(0x301d36));
        taper(rexPerch - V{57, 3}, rexPerch + V{55, -3}, 4, .1f, rgb(0x984249));
    }
    if (g.room == 3 && g.stage == Stage::Fight &&
        (g.island.biome == Biome::Beach || g.island.biome == Biome::Swamp)) {
        bool storm = !g.pack.empty() && g.pack.front().phase;
        if (storm)
            DrawRectangle(-1100, -600, 2200, 1200, rgb(0x1e3057, 36));
        Random sky{301};
        for (int i = 0; i < (storm ? 160 : 68); ++i) {
            float x = std::fmod(sky.get(0, 1600) + time * 130, 1600.f) - 800;
            float y = std::fmod(sky.get(0, 900) + time * 617, 900.f) - 450;
            taper({x, y}, {x + 5, y + 20}, .9f, 0, rgb(0xd1fffc, 118));
        }
    }
    for (int i = 0; i < 28; ++i) {
        V p{std::fmod(71.f * i + time * 16, 1400.f) - 700, 298 * std::sin(i * 23.6f + time * .14f)};
        float scale = sat(std::sin(time * 2 + i * 4.6f));
        taper(p, p + V{6, 2}, 1.9f * scale, 0, rgb(0xfff9b5, int(scale * 192)));
    }
    V hp = project(mix(g.h.prev, g.h.p, alpha));
    if (g.climbing())
        hp.y -= g.stairHeight(hp.x);
    if (!g.h.airborne() && g.inPool() && len(g.h.vel) > 40) {
        V trail = project(unit(g.h.vel));
        if (g.island.biome == Biome::Tundra) {
            for (int i : {-1, 1}) {
                V foot = hp + perp(trail) * (i * 8);
                taper(foot, foot - trail * len(g.h.vel) * .19f, 2.7f, 0, Fade(bone, .87f));
            }
        }
        if (g.island.biome == Biome::Jungle) {
            for (int i = 0; i < 6; ++i) {
                float f = std::fmod(time * 2.9f + i * .39f, 1.f);
                V drop =
                    hp - trail * (f * 30) + V{(i % 2 ? 1.f : -1.f) * f * 20, -15 * std::sin(f * pi)};
                disk(drop, 4 * (1 - f), rgb(0x673539));
            }
        }
    }
    if (!g.h.ground.fall && !(g.dropping() && g.h.p.x > 490)) {
        oval(hp + V{10, 2}, 28, 9, rgb(0x382b51, 70));
        oval(hp, 17, 5, rgb(0x1c182b, 95));
    }
    auto &h = g.h;
    if (h.airborne() || h.action == Action::Diving) {
        bool rising = h.action == Action::Jumping;
        V target = project(rising ? h.landing(h.aim, h.aimDistance) : h.diveTarget);
        float progress = rising ? 0 : sat(float(h.age - diveTime) / 12);
        oval(target, diveRadius, diveRadius * .75f, Fade(mint, .11f * (1 - progress)));
        arc(target, diveRadius, diveRadius * .75f, 0, 2 * pi, 4, Fade(dark, .62f * (1 - progress)));
        arc(target, diveRadius, diveRadius * .75f, 0, 2 * pi, 2, Fade(mint, 1 - progress));
        for (int j = 0; j < 8; ++j) {
            V d = project(dir(j * pi * .25f + time * 1.3f));
            taper(target + d * (diveRadius - 14), target + d * diveRadius, 1, 4,
                  Fade(cream, 1 - progress));
        }
        if (!rising) {
            float r = diveRadius * (.3f + .78f * progress);
            arc(target, r, r * .75f, 0, 2 * pi, 7, Fade(cream, 1 - progress));
        }
    }
    std::vector<const Enemy *> order;
    bool overlap = false;
    for (auto &e : g.pack) {
        V p = project(mix(e.prev, e.p, alpha));
        if (e.arriving()) {
            const auto pose = e.entrance(alpha);
            V floor = p + pose.offset;
            float scale = pose.scale * (1 + pose.height * .0017f);
            float opacity = 1 - sat(pose.height / 300);
            oval(floor, e.radius() * 1.49f * scale, e.radius() * .49f * scale,
                 rgb(0x231932, int(104 * opacity)));
            float since = e.age + alpha - 1 - e.touchdown();
            if (since >= 0 && since < 46) {
                float u = since / 46;
                float radius = e.radius() * (.55f + 1.8f * std::sqrt(u));
                for (int j = 0; j < 12; ++j) {
                    float a = j * pi / 6;
                    arc(p, radius, radius * .51f, a, a + .39f, 5 - 4 * u, Fade(cream, .82f * (1 - u)));
                    if (!reducedMotion && !e.flyer()) {
                        V q =
                            p + project(dir(a)) * radius - V{0, (j % 2 ? 36.f : 24.f) * 4 * u * (1 - u)};
                        taper(q, q + dir(a) * 10, 3, 0, Fade(cream, 1 - u));
                    }
                }
            }
            continue;
        }
        if (e.ground.fall) {
            order.push_back(&e);
            continue;
        }
        if (len(hp - p) < e.radius() * 2 + 56)
            overlap = true;
        if (e.mode == Mode::Dead) {
            const auto pose = e.defeat(alpha);
            V floor = p + pose.ground;
            oval(floor, e.radius() * 1.69f, e.radius() * .54f, Fade(ink, .39f * (1 - pose.fade)));
            order.push_back(&e);
            continue;
        }
        oval(p + V{9, 3}, e.radius() * 1.65f, e.radius() * .56f, rgb(0x302137, 88));
        oval(p, e.radius(), e.radius() * .37f, rgb(0x231932, 104));
        if (e.glide.active()) {
            V v = project(unit(e.glide.delta));
            for (int s : {-1, 1}) {
                V a = p + perp(v) * (s * e.radius() * .46f);
                taper(a, a - v * 61, 3, 0, Fade(bone, .87f));
            }
        }
        if (e.airborne()) {
            arc(p, 22, 13, 0, pi * 2, 4, ink);
            arc(p, 22, 13, 0, pi * 2, 2, sun);
            for (float s : {-1.f, 1.f})
                taper(p + V{0, -7}, p + V{8 * s, 1}, 1.8f, .8f, cream);
        }
        warning(e);
        order.push_back(&e);
    }
    if (g.h.action == Action::Dash) {
        V v = project(g.h.lock);
        for (int i = 1; i <= 5; ++i) {
            float r = 6 + i * 3;
            arc(hp - v * (i * 14), r, r * .65f, 0, 2 * pi, 1, Fade(mint, 1 - i * .12f));
        }
    }
    cord(g, false);
    std::sort(order.begin(), order.end(), [](auto a, auto b) { return a->p.y < b->p.y; });
    bool drawn = false;
    // Draw each cloud at its front edge. Actors behind it still exist and move normally.
    std::vector<Pool> vents;
    auto depthOf = [](const Pool &p) { return p.p.y + p.r; };
    if (g.steaming() && !g.fallen() && g.stage != Stage::Finish) {
        vents = g.island.pools;
        std::sort(vents.begin(), vents.end(), [&](auto a, auto b) { return depthOf(a) > depthOf(b); });
    }
    // The rex springs from the far ledge before the jets burst to full height.
    // Dense ground steam still covers the vents throughout the entrance.
    float pressure = !reducedMotion && g.ventRound ? sat((g.ventTick + alpha) / 7.5f) : 1.f;
    if (!g.pack.empty() && g.pack.front().arriving() && g.pack.front().kind == Dinosaur::Rex) {
        const auto &rex = g.pack.front();
        pressure = sat((rex.age + alpha - 1 - rex.touchdown() + 30) / 45);
        pressure = pressure * pressure * (3 - 2 * pressure);
    }
    auto steamBefore = [&](float y) {
        while (!vents.empty() && depthOf(vents.back()) < y) {
            plume(vents.back(), reducedMotion ? 0 : time, pressure);
            vents.pop_back();
        }
    };
    V raised = hp - V{0, g.h.height() + (g.climbing() ? 0 : g.pathLift())};
    auto sink = [&](V p, int ticks, auto draw) {
        if (!ticks) {
            draw(p);
            return;
        }
        float t = 1 - float(ticks) / fallTicks;
        V down = p + V{0, 36 * t};
        rlPushMatrix();
        rlTranslatef(down.x, down.y, 0);
        float k = 1 - .94f * t;
        rlScalef(k, k, 1);
        rlTranslatef(-p.x, -p.y, 0);
        draw(p);
        rlPopMatrix();
        arc(p, 18 + 27 * t, 8 + 16 * t, 0, 2 * pi, 2, Fade(bone, 1 - t));
    };
    auto drawHunter = [&]() { sink(raised, h.ground.fall, [&](V p) { hunter(g, p); }); };
    for (auto e : order) {
        if (!drawn && !g.fallen() && ((!g.h.airborne() && !overlap) || !vents.empty()) && e->p.y > g.h.p.y) {
            steamBefore(g.h.p.y);
            drawHunter();
            drawn = true;
        }
        steamBefore(e->p.y);
        sink(project(mix(e->prev, e->p, alpha)), e->ground.fall, [&](V p) { beast(*e, p); });
    }
    if (overlap && !drawn && !g.fallen()) {
        arc(hp, 21, 12, 0, 2 * pi, 5, ink);
        arc(hp, 21, 12, 0, 2 * pi, 2, mint);
    }
    if (!drawn) {
        steamBefore(g.h.p.y);
        drawHunter();
    }
    steamBefore(1000);
    // Stage airborne entrances above the scenery, including the geyser spray.
    for (const auto &e : g.pack) {
        if (!e.arriving())
            continue;
        auto pose = e.entrance(alpha);
        V position = project(e.p) + pose.offset - V{0, pose.height};
        rlPushMatrix();
        rlTranslatef(position.x, position.y, 0);
        rlRotatef(pose.bank, 0, 0, 1);
        rlScalef(pose.scale, pose.scale, 1);
        beast(e, {});
        rlPopMatrix();
    }
    if (g.island.biome == Biome::Volcano && g.inPool() && !g.fallen() && g.stage != Stage::Finish) {
        // A small navigation mark keeps footing legible inside the spray.
        arc(hp, 12, 7, 0, 2 * pi, 4, ink);
        arc(hp, 12, 7, 0, 2 * pi, 2, mint);
        V d = project(g.h.aim);
        taper(hp + d * 13, hp + d * 24, 4, 0, ink);
    }
    effects(g);
    cord(g, true);
    EndMode2D();
    BeginMode2D({{}, {}, 0, 2});
}
} // namespace salt
