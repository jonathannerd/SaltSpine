#include "paint.hpp"
namespace salt {
void Paint::warning(const Enemy &e) {
    if (e.move == Drop && e.used)
        return;
    bool lunging = e.mode == Mode::Commit &&
                   (e.move == Bite || e.move == Jaws || e.groundHazard() || e.move == Dart ||
                    e.move == Dive || e.move == Pounce || e.move == Ambush || e.move == Claw ||
                    e.move == Gore || e.move == HookClaw || e.move == Hammer);
    if ((e.mode != Mode::Wind || e.age < 5) && !e.charging() && !lunging)
        return;
    auto a = patterns[e.move];
    V p = project(e.p), v = project(e.lock), n = project(perp(e.lock));
    float u = e.mode == Mode::Wind ? float(e.age) / e.duration : 1;
    Color hot = u < .76f ? red : rgb(0xfa381c);
    auto rail = [&](V from, V to) {
        stroke(from, to, 5, ink);
        stroke(from, to, 3, hot);
    };
    switch (e.move) {
    case Jaws: {
        V start = p + v * 25, end = p + v * a.length;
        quad(start + n * 36, end + n * 36, end - n * 36, start - n * 36, rgb(0xc92028, 115));
        oval(end, 36, 27, rgb(0xc92028, 97));
        for (int s : {-1, 1}) {
            rail(start + n * (36 * s), end + n * (36 * s));
            for (int j = 0; j < 6; ++j) {
                V q = mix(start, end, j / 6.f) + n * (36 * s);
                tri(q, q + v * 18, q + v * 10 - n * (16 * s), cream);
            }
        }
        V pos = mix(start, end, u);
        stroke(pos - n * 36, pos + n * 36, 4, sun);
        break;
    }
    case Leap:
    case Drop:
    case Eruption: {
        int count = e.move == Eruption ? 1 : 0;
        for (int i = -count; i <= count; ++i) {
            V q = project(e.impact(i));
            float r = a.length;
            oval(q, r, r * .75f, rgb(0xcc2034, 95));
            arc(q, r, r * .75f, 0, pi * 2, 5, ink);
            arc(q, r, r * .75f, 0, pi * 2, 3, hot);
            float progress =
                e.move == Leap ? .5f * (u + (e.mode == Mode::Commit ? sat(e.age / 42.f) : 0)) : u;
            arc(q, r * progress, r * .75f * progress, 0, pi * 2, 3, bone);
            if (e.mode == Mode::Commit && e.move == Eruption) {
                for (int j = 0; j < 13; ++j) {
                    V base = q + project(dir(j * 2.4f)) * (r * (j % 4) * .26f);
                    V tip = base - V{9, (59 + 27 * std::sin(j * 7.f)) * std::sin(pi * e.age / a.active)};
                    taper(base, tip, 13, 0, red);
                    taper(base, mix(base, tip, .75f), 8, 0, sun);
                }
            } else if (e.move == Drop) {
                V shell = q - V{0, e.shellHeight()};
                oval(q, 9, 4, ink);
                disk(shell, 10, ink);
                disk(shell, 7, cream);
                disk(shell - V{2, 2}, 4, sun);
            }
        }
        break;
    }
    case Dive:
    case Pounce:
    case Dart:
    case Ambush: {
        float r = e.lungeRadius();
        float left = a.length * (lunging ? 1 - e.age / float(a.active) : 1);
        V end = p + v * (left + 17);
        V start = p + v * (e.move == Dive ? std::max(0.f, left - a.length * 30 / 38) : 0);
        quad(start + n * r, start - n * r, end - n * r, end + n * r, rgb(0xda3132, 89));
        for (int s : {-1, 1}) {
            rail(start + n * (r * s), end + n * (r * s));
            rail(end + n * (r * s) - v * 19, end + v * 6);
        }
        V mark = mix(start, end, u);
        stroke(mark - n * r, mark + n * r, 3, bone);
        break;
    }
    case Stomp: {
        float r = a.length;
        oval(p, r, r * .75f, rgb(0xd3292a, 79));
        for (int j = 0; j < 30; ++j) {
            float t = j * 2 * pi / 30;
            arc(p, r, r * .75f, t, t + .16f, 6, ink);
            arc(p, r, r * .75f, t, t + .16f, 3, hot);
        }
        arc(p, r * u, r * .75f * u, 0, pi * 2, 4, bone);
        break;
    }
    case Bite: {
        V end = p + v * (a.length * (lunging ? 1 - float(e.age) / a.active : 1) + 32);
        tri(p, end + n * 28, end - n * 28, rgb(0xcb2227, 98));
        for (float s : {1.f, -1.f})
            rail(p, end + n * (28 * s));
        V q = mix(p, end, u);
        stroke(q - n * 20, q + n * 20, 4, bone);
        break;
    }
    case Hammer:
    case Gore:
    case Claw:
    case HookClaw:
    case Flame:
    case Shove:
    case Tide: {
        bool sweep = e.move == Tide || e.move == Hammer;
        float r = a.length, inner = sweep ? r - 2 * clubRadius : 0;
        float angle = std::atan2(e.lock.y, e.lock.x) + (sweep ? pi : 0);
        float span = sweep ? e.sweepArc() : e.fanWidth() * rad;
        for (int j = 0; j < 48; ++j) {
            V d = project(dir(angle + span * (j / 48.f - .5f))),
              b = project(dir(angle + span * ((j + 1) / 48.f - .5f)));
            quad(p + d * inner, p + b * inner, p + b * r, p + d * r, rgb(0xd62b1d, 105));
            if (!sweep || j % 5 != 0) {
                rail(p + d * r, p + b * r);
                if (sweep)
                    rail(p + d * inner, p + b * inner);
            }
            if (!j || j == 47)
                rail(p + b * inner, p + b * r);
            if (lunging && e.move == Flame) {
                float spark = .74f + .26f * std::cos(1.5f * j + time * 26);
                taper(p + d * 29, p + d * r * spark, 6, 0, rgb(0xf94411, 210));
                taper(p + d * 25, p + d * r * (spark * .74f), 5, 0, rgb(0xffdd41, 208));
            }
            if (lunging && (e.move == Claw || e.move == Gore || e.move == HookClaw) &&
                j < 48 * e.age / e.duration)
                for (int k = 0; k < 3; ++k)
                    stroke(p + d * (r - 13 * k), p + b * (r - 13 * k), 4, cream);
            float radius = std::lerp(inner, r, u);
            stroke(p + d * radius, p + b * radius, 3, bone);
        }
        break;
    }
    case Skull:
    case Bash:
    case Rush: {
        float length = a.length * (e.charging() ? 1 - float(e.age) / e.duration : 1);
        length += e.type == King ? 58 : 30;
        while (length > 8 && boundary(e.p + e.lock * length, 0) > 1.05f)
            length -= 6;
        float r = e.type == King ? bossLane : ramLane;
        quad(p - n * r, p + n * r, p + v * length + n * r, p + v * length - n * r, rgb(0xd82f18, 72));
        for (float j : {-1.f, 1.f}) {
            V b = p + n * (j * r);
            for (float k = 0; k < length; k += 33)
                rail(b + v * k, b + v * std::min(k + 22, length));
            for (float k = 66; k < length; k += 62) {
                V q = p + v * k;
                rail(q + n * (j * 4), q + n * (j * r * .66f) - v * 14);
            }
        }
        V mark = p + v * (length * u);
        stroke(mark - n * r, mark + n * r, 4, cream);
        break;
    }
    default:
        int count = e.move == Blizzard || e.move == Torrent ? 3
                    : e.move == Quills                      ? (e.phase ? 4 : 3)
                    : e.move == Frost && e.type == King     ? 2
                                                            : 1;
        for (int i = -count; i <= count; ++i) {
            if ((e.move == Spit && i) || (e.move == Venom && i == 0))
                continue;
            V d = project(turn(e.lock, i * rad *
                                           (e.move == Venom      ? 7
                                            : e.move == Frost    ? 23
                                            : e.move == Blizzard ? 18
                                            : e.move == Torrent  ? 11
                                            : e.move == Quills   ? 15
                                                                 : 19)));
            for (int j = 0; j < 7; ++j) {
                V q = p + d * (66.f + j * 33);
                oval(q, 5, 4, ink);
                oval(q, 3, 2, cream);
            }
            V spot = p + d * (66 + 189 * u);
            arc(spot, 13, 10, 0, 2 * pi, 5, ink);
            arc(spot, 13, 10, 0, 2 * pi, 3, sun);
        }
        break;
    }
}
static V absorbBadge(const Camera &cam, V player, float lift = 0) {
    // Keep the timer and heal label clear of the top HUD near the northern shore.
    bool below = cam.screen(player).y < 118 + 110 * cam.zoom;
    return project(player) + V{0, below ? 54 + lift : -101 - lift};
}
void Paint::absorbField(const Hunter &h, V p) {
    const float elapsed = sat(float(h.age - 1) / absorbTime);
    constexpr float r = absorbRadius;
    const float ry = project({0, r}).y;
    // Keep the actual catch boundary fixed. Only the arrows move inward.
    oval(p, r, ry, rgb(0x063f50, 158));
    arc(p, r, ry, 0, 2 * pi, 7, ink);
    arc(p, r, ry, 0, 2 * pi, 4, mint);
    float phase = reducedMotion ? .4f : elapsed;
    for (int i = 0; i < 6; ++i) {
        V d = dir(i * pi / 3);
        V tip = p + project(d) * (r * (.68f - .28f * phase));
        for (int sign : {-1, 1}) {
            V end = tip + project(d * 8 + perp(d) * (sign * 6.f));
            stroke(tip, end, 5, ink);
            stroke(tip, end, 3, bone);
        }
    }
}
void Paint::absorbFeedback(const Hunter &h) {
    V player = mix(h.prev, h.p, alpha);
    if (h.action == Action::Absorbing) {
        // A heart with a draining rim shows the remaining catch window.
        V badge = absorbBadge(cam, player);
        float elapsed = sat(float(h.age - 1) / absorbTime);
        disk(badge, 17, dark);
        arc(badge, 14, 14, -.5f * pi, (1.5f - 2 * elapsed) * pi, 2.5f, mint);
        heart(badge, 8, mint);
    }
    if (absorb.age >= .86f)
        return;
    V p = project(player);
    float t = absorb.age;
    if (!reducedMotion && t < .32f) {
        // Draw the captured shot curling from its real impact point into the hunter.
        V chest = p - V{0, 44};
        auto path = [&](float u) { return mix(absorb.from, chest, u) + V{12, -15} * (4 * u * (1 - u)); };
        if (t < .16f) {
            float u = t / .16f;
            for (int i = 0; i < 8; ++i) {
                float v = std::max(0.f, u - .075f * i);
                disk(path(v), 7 - i * .75f, Fade(mint, 1 - i * .115f));
            }
            disk(path(u), 8 - u * 4, bone);
        }
        float progress = t / .32f;
        float r = absorbRadius * (1 - progress);
        arc(p, r, r * .75f, 0, 2 * pi, 4, Fade(mint, 1 - progress));
        for (int i = 0; i < 7; ++i) {
            V d = dir(2 * pi * i / 7 + progress);
            V start = mix(p + project(d) * absorbRadius, chest, progress);
            taper(start, start + d * 10, 2.5f, .5f, Fade(mint, 1 - progress));
        }
    }
    const float fade = sat((.86f - t) / .19f);
    const bool healed = absorb.healed != 0;
    const float lift = reducedMotion ? 0 : 15 * sat(t / .54f);
    V badge = absorbBadge(cam, player, lift);
    float half = healed ? 49 : 52;
    DrawRectangleRounded({badge.x - half, badge.y - 15, half * 2, 30}, .85f, 8, Fade(dark, .95f * fade));
    if (healed)
        heart(badge - V{30, 0}, 8, Fade(mint, fade));
    label(healed ? TextFormat("+%d HP", absorb.healed) : "Absorbed", badge + V{healed ? 11.f : 0.f, -1},
          21, Fade(mint, fade));
}
void Paint::impact(const Event &ev, bool reduced) {
    if (ev.cue == Absorbed) {
        absorb = {project(ev.p) + ev.v, 0, ev.healed};
        return;
    }
    if (ev.cue == Crash && !reduced)
        shake = .15f;
    if (ev.stop >= 5 && !reduced)
        shake = .095f;
    if (ev.cue == Double)
        bonus = 1.25f;
    if (ev.cue == Ouch)
        damage = .31f;
    if (ev.cue == Splash || ev.cue == Perfect || ev.cue == Double)
        particles.push_back({project(ev.p), {}, 0, 0, 0, .52f, mint, 64.f});
    int count = 0;
    Color col = cream;
    switch (ev.cue) {
    case Double:
        count = 45;
        col = mint;
        break;
    case Parry:
    case Perfect:
        count = 24;
        col = mint;
        break;
    case Kill: count = 32; break;
    case Snap:
    case Splash:
        count = 14;
        col = bone;
        break;
    case Armor:
    case Plant:
        count = 9;
        col = sun;
        break;
    case Ouch:
    case Flesh:
        count = 13;
        col = red;
        break;
    case Win:
        count = 62;
        col = bone;
        break;
    default: return;
    }
    if (reduced)
        count /= 2;
    for (int i = 0; i < count && particles.size() < 360; ++i) {
        V v = dir(random.get(0, 2 * pi)) * random.get(45, 211) + project(unit(ev.v, {})) * 77;
        particles.push_back({project(ev.p), v, ev.cue == Splash ? 0.f : 24.f, random.get(65, 205), 0,
                             random.get(.19f, .52f), i % 3 ? col : bone, 0});
    }
}
void Paint::animate(float dt) {
    time += dt;
    absorb.age = std::min(1.f, absorb.age + dt);
    shake = std::max(0.f, shake - dt);
    damage = std::max(0.f, damage - dt);
    bonus = std::max(0.f, bonus - dt);
    for (auto &p : particles) {
        p.age += dt;
        p.p += p.v * dt;
        p.z += p.vel * dt;
        p.vel -= 820 * dt;
    }
    std::erase_if(particles, [](auto &p) { return p.age >= p.life; });
}
void Paint::effects(const Game &g) {
    if (g.spear.out) {
        auto &s = g.spear;
        V p = project(mix(s.prev, s.p, alpha));
        V f = s.flying ? unit(project(s.aim)) : unit(V{-.35f, 1}), n = perp(f);
        if (s.flying) {
            taper(p, p - f * 132, 10, 0, Fade(cream, .65f));
            p.y -= 22;
        } else if (g.fallen()) {
            f = unit(project(s.aim));
            n = perp(f);
        } else {
            float r = 22 + 5 * std::sin(time * 6);
            oval(p, 32, 21, rgb(0x0b8281, 139));
            arc(p, r, r * .7f, 0, 2 * pi, 4, mint);
            arc(p, 29, 20, 0, 2 * pi, 2, bone);
            V q = p - f * 97 + V{0, 4 * std::sin(time * 7)};
            tri(q - V{9, 8}, q + V{9, -8}, q + V{0, 6}, ink);
            tri(q - V{6, 7}, q + V{6, -7}, q + V{0, 3}, sun);
        }
        stroke(p - f * 83, p, 6, ink);
        stroke(p - f * 80, p - f * 20, 2, sun);
        quad(p, p - f * 18 + n * 7, p - f * 25, p - f * 18 - n * 7, ink);
        tri(p - f * 3, p - f * 18 + n * 5, p - f * 22, bone);
        tri(p - f * 3, p - f * 18 - n * 5, p - f * 22, mint);
    }
    for (auto &s : g.shots) {
        V p = project(mix(s.prev, s.p, alpha));
        Color c = s.returned                                            ? mint
                  : s.source == Dilo                                    ? rgb(0xb7eb36)
                  : s.source == Cryo || g.island.biome == Biome::Tundra ? rgb(0x5794e7)
                                                                        : rgb(0xff762b);
        taper(p, p - project(unit(s.v)) * 46, 9, 0, Fade(c, .69f));
        disk(p, 12, ink);
        disk(p, 9.5f, c);
        disk(p + V{-2, -2}, 6, bone);
        disk(p + V{-3, -3}, 2, sun);
    }
    for (auto &p : particles) {
        float a = 1 - p.age / p.life;
        if (p.ring) {
            float r = p.ring * (1 - a * a);
            arc(p.p, r, r * .75f, 0, 2 * pi, a * (p.ring > 100 ? 26 : 4), Fade(p.c, a));
        } else {
            V pt = p.p - V{0, std::max(0.f, p.z)};
            taper(pt, pt - unit(p.v - V{0, p.vel}) * 9, 3 * a, 0, Fade(p.c, sat(a * 3)));
        }
    }
    for (auto &e : g.pack) {
        if (e.hp <= 0 || (g.island.biome == Biome::Volcano && g.inPool(e.p)))
            continue;
        if ((e.bar && e.type != King) || e.returning) {
            V p = project(e.p) - V{21, e.type == King     ? 158.f
                                       : e.airborne()     ? 126.f
                                       : e.type == Raptor ? 98.f
                                       : e.type == Pipe   ? 116.f
                                       : e.type == Ram    ? 107.f
                                                          : 82.f};
            if (e.returning) {
                const char *name = e.type == Raptor ? "Velociraptor" : dinosaurs[int(e.kind)];
                V center = p + V{21, -15};
                float w = MeasureTextEx(text, name, 17, .5f).x * .5f + 9;
                stroke(center - V{w, 0}, center + V{w, 0}, 21, ink);
                label(name, center, 17, sun);
            }
            stroke(p, p + V{42, 0}, 7, ink);
            stroke(p, p + V{42.f * e.hp / e.maxHP, 0}, 3, e.open ? mint : sun);
        }
        if (e.open) {
            V p = project(e.p);
            float w = e.radius() + 10;
            arc(p, w, w * .68f, 0, pi, 4, ink);
            arc(p, w, w * .68f, 0, pi, 2, mint);
        }
    }
    absorbFeedback(g.h);
    if (overlay) {
        auto ring = [](V p, float r, Color col) { arc(project(p), r, r * .75f, 0, 2 * pi, 1.6f, col); };
        ring(g.h.p, body, mint);
        stroke(project(g.h.p), project(g.h.p + g.h.aim * 180), 2, mint);
        if (g.h.live()) {
            V d = (g.h.swing == Hook || g.h.swing == Spin) ? turn(g.h.lock, g.h.arc()) : g.h.lock;
            stroke(project(g.h.p), project(g.h.p + d * g.h.blade.reach), g.h.blade.radius * 2,
                   Fade(BLUE, .45f));
        }
        for (auto &e : g.pack) {
            ring(e.p, e.radius(), sun);
            ring(e.foot(), e.footR(), RED);
            if (e.grace)
                disk(project(e.contact), 6, mint);
            if (e.type == King)
                stroke(project(e.p - e.face * 40), project(e.p + e.face * 58), 86, Fade(GREEN, .36f));
            const char *states[] = {"enter", "approach", "circle", "wind", "commit",
                                    "rest",  "down",     "shed",   "dead"};
            label(TextFormat("%s %d", states[int(e.mode)], e.age), project(e.p) + V{0, 34}, 23, ink);
        }
    }
}
} // namespace salt
