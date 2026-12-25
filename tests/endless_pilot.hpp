#pragma once
#include "game.hpp"
namespace salt {
// A cautious spear build for repeatable, input-only regression runs.
inline int draft(const Game &g) {
    if (!g.full() && (g.abilityOffer == Ability::Dash || g.abilityOffer == Ability::Deflect ||
                      g.abilityOffer == Ability::Spin))
        return 1;
    if (g.offer[1] == Edge || g.offer[1] == Mending)
        return 1;
    if (g.offer[0] == Edge || g.offer[0] == Mending)
        return 0;
    return g.offer[1] == Heart || g.offer[1] == Ward ? 1 : 0;
}
inline Input voyage(const Game &g) {
    auto &h = g.h;
    if (g.spear.stranded)
        return {.move = unit(g.spear.p - h.p), .aim = {1, 0}};
    if (g.story() && g.atFork())
        return {.move = {1, -h.p.y * .008f}};
    // Line up east of the ice fields. Seeking a precise Y inside one just
    // sends the pilot sliding back and forth over the same patch.
    if (g.stage == Stage::Path && g.island.biome == Biome::Tundra && g.lane < 0) {
        if (g.atFork()) {
            if (h.p.x < 292)
                return {.move = {1, -h.p.y * .002f}};
            return {.move = {1, 0}};
        }
        if (h.p.x < 451 && std::abs(h.p.y) < 148)
            return {.move = {1, 0}};
        return {.move = std::abs(h.p.y) > 30 ? V{0, -h.p.y} : V{1, 0}};
    }
    if (g.climbing())
        return {.move = {1, -h.p.y * .005f}};
    if (g.atFork()) {
        int lane = (g.level / 5 + 1) % 3;
        float y = pathY(lane, 330);
        return {.move = g.lane >= 0 || std::abs(h.p.y - y) < 23 ? V{1, 0}
                        : h.p.x > 245                           ? V{-1, 0}
                                                                : V{0, y - h.p.y}};
    }
    if (g.stage == Stage::Path && h.p.x < 360 && std::abs(h.p.y) < 190)
        return {.move = {1, 0}};
    if (g.stage == Stage::Path)
        return {.move = std::abs(h.p.y) > 32 ? V{0, -h.p.y} : V{1, 0}};
    if (g.stage != Stage::Fight)
        return {};
    float range = 1e5f;
    V toward{};
    for (auto &e : g.pack) {
        float d = len(e.p - h.p);
        if (e.hp > 0 && d < range) {
            range = d;
            toward = unit(e.p - h.p);
        }
    }
    Input in{.move = range > 151 + g.extraReach ? toward : V{}, .aim = toward};
    in.skip = true;
    if (h.action == Action::Free || h.riposte)
        in.press = range < 369;
    else if (h.action == Action::Raise) {
        // Against alternating bites a full charge can be interrupted forever.
        // Switch to shorter thrusts when a room has taken unusually long.
        bool quick = g.roomAge > 45 * hz && range < 150;
        in.release = h.age >= (quick ? brace : charged) && range < 196 + g.extraReach;
    }
    auto key = [&](Ability a) {
        if (!g.equipped(a) || h.cooldown(a))
            return;
        in.dodge = g.slots[0] == a;
        in.guard = g.slots[1] == a;
        in.line = g.slots[2] == a;
        in.press = false;
    };
    if (range < 153 && h.action == Action::Free)
        key(Ability::Spin);
    for (auto &e : g.pack) {
        if (e.hp <= 0)
            continue;
        V d = e.p - h.p;
        if (e.obscured && len(d) > 220)
            continue;
        if ((e.mode == Mode::Wind &&
             e.age * patterns[e.move].wind >= patterns[e.move].track * e.duration) ||
            (e.mode == Mode::Commit && !e.used &&
             (e.move == Jaws || e.move == Bite || e.move == Shove || e.move == Stomp ||
              e.move == Pounce || e.move == Dive || e.move == Leap || e.move == Flame ||
              e.move == Gore || e.move == HookClaw || e.move == Claw || e.move == Ambush ||
              e.move == Dart))) {
            int until = e.duration - e.age;
            if (e.move == Eruption) {
                in.move = -e.lock;
                if (until < 20 && len(h.p - e.target) < 110)
                    key(Ability::Dash);
            } else if (e.move == Drop || e.move == Leap) {
                V away = h.p - e.target;
                if (len(away) < patterns[e.move].length + 32)
                    in.move = unit(away, -unit(d));
            } else if (e.move == Hammer || e.move == Tide) {
                in.move = len(d) < 180 ? unit(d) : -unit(d);
            } else if (e.move == Stomp || e.move == Shove || e.move == Gore || e.move == HookClaw ||
                       e.move == Flame || e.move == Claw) {
                in.move = -unit(d);
                if (until < 14 && len(d) < 191)
                    key(Ability::Dash);
            } else if (e.move == Rush || e.move == Bash || e.move == Bite || e.move == Jaws ||
                       e.move == Spit || e.move == Pounce || e.move == Skull || e.move == Dive ||
                       e.move == Dart || e.move == Ambush || e.move == Frost || e.move == Venom) {
                V side = perp(e.lock);
                in.move = side * (dot(e.p, side) > 0 ? -1.f : 1.f);
                if (e.mode == Mode::Wind && until < 8 && len(d) < 178)
                    key(Ability::Dash);
                if (e.move == Jaws || e.move == Bite) {
                    if (e.mode == Mode::Wind && until < 15 && g.equipped(Ability::Dash))
                        key(Ability::Dash);
                    else if ((e.mode == Mode::Wind && until <= 2) && g.equipped(Ability::Deflect)) {
                        in.aim = unit(d);
                        key(Ability::Deflect);
                    }
                }
            }
        }
        if (e.charging() && segment(e.p, e.p + e.lock * 160, h.p) < 72 && len(d) < 160) {
            in.move = perp(e.lock);
            key(Ability::Dash);
        }
    }
    for (auto &shot : g.shots)
        if (!shot.returned && len(shot.p - h.p) < 48 && g.equipped(Ability::Deflect)) {
            in.aim = unit(-shot.v);
            key(Ability::Deflect);
        }
    return in;
}
} // namespace salt
