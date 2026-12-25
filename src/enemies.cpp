#include "game.hpp"
namespace salt {
using enum Mode;
// The collision point stays on the landing tile. Draw the approach from
// projected ground, a separate vertical arc and a perspective scale.
Entrance Enemy::entrance(float interpolation) const {
    Entrance pose;
    if (!arriving())
        return pose;
    const bool rex = kind == Dinosaur::Rex;
    float frame = std::max(0.f, age - 1 + interpolation);
    float end = touchdown(), start = end - (rex ? 68.f : flyer() ? 94.f : 76.f);
    float t = sat((frame - start) / (end - start)), remaining = 1 - t;
    float arc = 4 * t * remaining;
    V from = rex ? rexPerch : flyer() ? V{550, -244} : V{798.f + rank * 24, -201.f + rank * 21};
    pose.offset = (from - project(p)) * remaining;
    pose.scale = 1 - (rex ? .54f : .29f) * remaining;
    if (flyer()) {
        pose.height = 307 * remaining * remaining + 33 * arc;
        pose.bank = arc * (45 * t - 32);
    } else {
        pose.height = arc * (rex ? 114.f : 126.f);
        pose.tuck = arc;
        pose.crouch = std::sin(pi * sat((frame - end) / 23));
        if (rex && frame < start)
            pose.crouch = .55f * std::sin(pi * frame / start);
        pose.bank = (t - .5f) * arc * 24;
    }
    float callLength = (bossCall(kind) == Bellow ? 128.f : 169.f) / callPitch(kind);
    float call = sat((frame - callTick - rank * 4) / callLength);
    pose.roar = std::sin(pi * std::sqrt(call));
    return pose;
}
// Turn the whole skeleton about its planted feet. Attack geometry stays anchored
// to lock, so the red warning and the damaging tip share the same arc.
V Enemy::sweepFacing(float frame) const {
    auto ease = [](float t) { return t * t * (3 - 2 * t); };
    float half = sweepArc() * .5f;
    float t = sat(frame / std::max(duration, 1));
    if (mode == Wind)
        return turn(lock, std::lerp(sweepStart, -half, ease(t)));
    if (mode == Rest)
        return turn(lock, std::lerp(half, move == Hammer ? 2 * pi : 0.f, ease(sat(t * 1.45f))));
    return turn(lock, (t - .5f) * sweepArc());
}
float Enemy::sweepReach(float frame) const {
    float t = sat(frame / std::max(duration, 1));
    return mode == Wind ? sat(t * 1.3f) : mode == Rest ? sat(1 - t * 2) : 1.f;
}
void Game::windup(Enemy &e, Move move) {
    e.move = move;
    e.state(Wind, e.windTime(move));
    e.used = false;
    e.attack = ++serial;
    e.target = prey(e);
    if (e.obscured && steaming())
        e.seeking = true;
    V target = unit(prey(e) - e.p);
    e.lock = move == Tide ? (e.kind == Dinosaur::Stego ? -target : e.face) : target;
    if (e.sweeping()) {
        V first = turn(e.lock, -.5f * e.sweepArc());
        float angle = std::atan2(cross(first, e.face), dot(first, e.face));
        e.sweepStart = -.5f * e.sweepArc() + angle;
    } else
        e.face = e.lock;
    e.first = false;
    if (move == Leap)
        e.target = constrain(e.target, e.radius());
    emit(std::array{Hiss,    Whistle, Snort,   Snort, Whistle, Whistle, Hiss,   Hiss,  Snort,
                    Whistle, Snort,   Hiss,    Snort, Hiss,    Hiss,    Snort,  Snort, Snort,
                    Hiss,    Snort,   Whistle, Hiss,  Whistle, Whistle, Whistle}[e.type],
         e.p);
}
static int hostile(const Game &g) {
    return int(std::count_if(g.shots.begin(), g.shots.end(), [](auto &s) { return !s.returned; }));
}
static bool reserve(const Game &g, Move move, float range) {
    auto arrival = [](Move m, float d) {
        return m == Bite ? 18 : int(std::max(0.f, d - 65) * patterns[m].active / patterns[m].length);
    };
    int taken = 0;
    for (auto &b : g.pack) {
        if (b.type == Pipe || b.type == Dilo || b.type == Cryo || (b.mode != Wind && b.mode != Commit))
            continue;
        if (++taken >= (g.level >= 3 ? 2 : 1))
            return false;
        int eta = (b.mode == Wind ? b.duration - b.age : 0) + arrival(b.move, len(b.p - g.prey(b)));
        if (std::abs(eta - patterns[move].wind - arrival(move, range)) < 24)
            return false;
    }
    return true;
}
void Game::think(Enemy &e, bool skip) {
    ++e.age;
    if (e.arriving()) {
        if (skip || e.age >= e.duration) {
            e.state(Approach);
            return;
        }
        if (e.age == e.touchdown()) {
            emit(e.flyer() ? Whistle : Drum, e.p);
            if (!e.flyer())
                emit(Splash, e.p);
        }
        // The pack shares a single call, after the last raptor has landed.
        if (e.age == callTick && !e.rank)
            emit(bossCall(e.kind), e.p);
        return;
    }
    if (e.mode == Dead)
        return;
    if (e.bar)
        --e.bar;
    if (e.open)
        --e.open;
    if (e.flash)
        --e.flash;
    e.kick = e.kick * .83f;
    if (e.mode != Commit)
        e.p += e.kick;
    V to = prey(e) - e.p, f = unit(to, e.face);
    float range = len(to), speed = species[e.type].speed * e.pace;
    const float terrain = island.biome == Biome::Jungle && !e.airborne() && inPool(e.p) ? mudSpeed : 1.f;
    auto walk = [&](V d, float pace) {
        e.p += unit(navigate(e, d), {}) * (step * pace * terrain);
        float angle = std::atan2(cross(e.face, f), dot(e.face, f));
        e.face = turn(e.face, std::clamp(angle, -.09f, .09f));
    };
    auto shoot = [&](float offset) {
        if (hostile(*this) >= (e.type == Quetz            ? 14
                               : e.type != King           ? 5
                               : e.kind == Dinosaur::Yuty ? 14
                                                          : 9))
            return;
        V v = turn(e.lock, offset), p = e.p + v * std::min(range * .6f, e.type == King ? 80.f : 33.f);
        shots.push_back(
            {p, p, v * (patterns[e.move].length * std::sqrt(e.pace)), ++serial, e.damage(e.move)});
        shots.back().source = e.type;
        shots.back().kind = e.kind;
        emit(Pearl, p, v);
    };
    if ((e.type == King || e.type == Quetz) && !e.returning && !e.phase &&
        e.hp <= (e.kind == Dinosaur::Breakwater ? species[King].hp : e.maxHP) / 2) {
        e.phase = true;
        e.rainDue = true;
        e.state(Shed, e.kind == Dinosaur::Breakwater ? 117 : 78);
        e.open = 0;
        shots.clear();
        emit(bossCall(e.kind), e.p);
        emit(Splash, e.p, {}, 6);
    }
    const auto &a = patterns[e.move];
    switch (e.mode) {
    case Enter:
        if (e.returning) {
            if (range > 215)
                walk(f, speed * .76f);
        } else if (range > 210 && (room || wave || e.age < 54))
            walk(f, room == 0 && wave == 0 ? 148 : 110);
        else if (e.type == Reed && e.age < e.duration)
            e.face = turn(f, .46f * std::sin(pi * e.age / e.duration));
        if (e.age >= e.duration)
            e.state(Approach);
        break;
    case Approach:
    case Circle: {
        // On the ice, finish traversing the patch before starting another wind-up.
        if (e.glide.active())
            break;
        if (steaming() && inPool(e.p)) {
            // Clear the nearest rim before searching or taking another swing.
            f = navigate(e, f);
            walk(f, speed * 1.15f);
            break;
        }
        // Newly spawned patrols behind a vent have no sighting yet. Search
        // the perimeter instead of treating the entry beach as a live target.
        if (e.seeking) {
            V point = dir(e.id * 1.37f + e.flank * e.age * .004f);
            V toward = unit(V{point.x * 340, point.y * 219} - e.p, e.face);
            f = toward;
            walk(toward, speed);
            break;
        }
        // Investigate the last visible point. Melee hunters close the gap instead of
        // strafing an invisible target. Existing windups and projectiles stay committed.
        if (e.obscured && range > 145 && e.type != Pipe && e.type != Dilo && e.type != Cryo &&
            e.type != Sucho) {
            walk(f, speed);
            break;
        }
        // If the line to the hunter crosses a gap, find a flank before winding
        // up. A leaper can take a shortcut only with a solid landing zone.
        if (gapAhead(e, prey(e))) {
            bool jump = (e.type == Guan || e.type == Allo) && range <= 321 &&
                        !gapAhead(e, constrain(prey(e), e.radius()), true);
            if (!jump || e.age < 24 || !reserve(*this, Leap, range))
                walk(f, speed);
            else
                windup(e, Leap);
            break;
        }
        if (e.type == King) {
            if (e.kind != Dinosaur::Breakwater) {
                bool burst = e.rainDue;
                e.rainDue = false;
                if (!e.first && !burst && e.age < (e.phase ? 8 : 19)) {
                    walk(f, speed * .55f);
                    break;
                }
                bool behind = range < 222 && dot(e.face, f) < .12f;
                // Reorient a side-on Stegosaurus to put its tail across the escape lane.
                if (e.kind == Dinosaur::Styraco) {
                    if (e.move == Rush || (range < 177 && e.move != Gore))
                        windup(e, Gore);
                    else if (e.move == Eruption || (e.phase && e.move == Gore))
                        windup(e, Rush);
                    else
                        windup(e, Eruption);
                } else if (e.kind == Dinosaur::Trike && range < 188 && e.move != Gore)
                    windup(e, Gore);
                else if (e.kind == Dinosaur::Trike && (e.move == Gore || burst))
                    windup(e, Rush);
                else if (e.kind == Dinosaur::Anky && range < 235 && e.move != Hammer)
                    windup(e, Hammer);
                else if (e.kind == Dinosaur::Anky && (burst || (range > 265 && e.move != Frost)))
                    windup(e, Frost);
                else if (e.kind == Dinosaur::Bary && range < 225 && e.move != HookClaw)
                    windup(e, HookClaw);
                else if (e.kind == Dinosaur::Bary && (burst || (range > 210 && e.move != Venom)))
                    windup(e, Venom);
                else if (e.kind == Dinosaur::Yuty && (burst || (range > 145 && e.move != Blizzard)))
                    windup(e, Blizzard);
                else if (e.kind == Dinosaur::Yuty && range < 170 && e.move != Jaws)
                    windup(e, Jaws);
                else if (e.kind == Dinosaur::Carno && (burst || (e.move != Eruption && e.move != Bite)))
                    windup(e, Eruption);
                else if (e.kind == Dinosaur::Carno)
                    windup(e, Rush);
                else if (e.kind == Dinosaur::Stego && range < 217 && e.move != Tide) {
                    windup(e, Tide);
                } else if (behind && e.move != Tide)
                    windup(e, Tide);
                else if (e.kind == Dinosaur::Rex && range < 218 && e.move != Jaws)
                    windup(e, Jaws);
                else if (e.kind == Dinosaur::Bronto && range < 192 && e.move != Stomp)
                    windup(e, Stomp);
                else if (e.kind == Dinosaur::Spino && (burst || (range > 180 && e.move != Torrent)))
                    windup(e, Torrent);
                else if (e.kind == Dinosaur::Stego && (burst || (range > 155 && e.move != Quills)))
                    windup(e, Quills);
                else if (e.kind == Dinosaur::Spino && range <= 185 && e.move != Jaws)
                    windup(e, Jaws);
                else if (e.first || range > 305 || (range < 135 && e.move == Shove) || burst)
                    windup(e, Rush);
                else if (range < 147)
                    windup(e, Shove);
                else
                    walk(f + perp(f) * (.18f * e.flank), speed * (e.phase ? 1.92f : 1.47f));
                break;
            }
            if (e.rainDue) {
                e.rainDue = false;
                windup(e, Rain);
                break;
            }
            if (e.age < (e.phase ? 15 : 36) && !e.first) {
                if (range < 235 && dot(f, e.face) < .17f && e.move != Tide)
                    windup(e, Tide);
                else
                    walk(f, speed * .45f);
                break;
            }
            if (e.first || (range > 260 && e.move != Rush && (!e.phase || e.move == Rain || roll() % 2)))
                windup(e, Rush);
            else if (e.phase && range > 160 && e.move != Rain)
                windup(e, Rain);
            else if (range < 235 && dot(f, e.face) < .17f && e.move != Tide)
                windup(e, Tide);
            else if (e.move == Shove && range < 185)
                windup(e, Rush);
            else if (range < 148)
                windup(e, Shove);
            else
                walk(f, speed * (e.phase ? 1.55f : 1.23f));
            break;
        }
        if (e.type >= Ptero) {
            V side = perp(f) * e.flank;
            auto orbit = [&](float radius, float lateral) {
                walk(f * std::clamp((range - radius) * .024f, -1.f, 1.f) + side * lateral, speed);
            };
            auto commit = [&](Move next, float limit, int delay) {
                if (range > limit || e.age < delay || !reserve(*this, next, range))
                    return false;
                windup(e, next);
                return true;
            };
            switch (e.type) {
            case Proto:
                if (!commit(range < 150 ? Gore : Skull, 318, 28))
                    orbit(126, .28f);
                break;
            case Ovi:
                if (range < 139 && commit(Dart, 140, 14))
                    break;
                if (range < 400 && e.age >= 39 && hostile(*this) < 2)
                    windup(e, Frost);
                else
                    orbit(245, .8f);
                break;
            case Troodon:
                if (!commit(e.move == Pounce ? Claw : Pounce, e.move == Pounce ? 142 : 278, 16)) {
                    if (e.age > 48 && range > 155)
                        e.move = Bite;
                    orbit(104, .42f);
                }
                break;
            case Archae:
                if (!commit(e.move == Dive ? Drop : Dive, 336, 24))
                    orbit(203, 1.1f);
                break;
            case Rhampho:
                if (range < 384 && e.age > 41 && hostile(*this) < 3)
                    windup(e, e.move == Torrent ? Dive : Torrent);
                else
                    orbit(244, .67f);
                break;
            case Quetz:
                if (e.age < (e.phase ? 12 : 27))
                    orbit(228, .82f);
                else if (e.first || e.move == Dive)
                    windup(e, e.phase ? Blizzard : Quills);
                else if (e.move != Eruption && range > 351)
                    windup(e, Eruption);
                else if (range > 367)
                    walk(f, speed * 1.3f);
                else
                    windup(e, Dive);
                break;
            case Ptero:
                if (!commit(Dive, 366, 40))
                    orbit(241, .79f);
                break;
            case Gull:
                if (!commit(Drop, 312, 52))
                    orbit(176, 1.04f);
                break;
            case Dilo:
            case Cryo: {
                bool cold = e.type == Cryo;
                if (range < 456 && e.age > 26 && hostile(*this) < (cold ? 2 : 3))
                    windup(e, cold ? Frost : Venom);
                else
                    orbit(cold ? 258 : 318, cold ? .34f : .67f);
                break;
            }
            case Compy:
                if (!commit(Dart, 152, 12))
                    walk(f + side * (range > 190 ? .91f : .27f), speed);
                break;
            case Pachy:
                if (!commit(Skull, 340, 20))
                    walk(f + side * .14f, speed);
                break;
            case Sail:
                if (!commit(Flame, 206, 16))
                    orbit(157, .26f);
                break;
            case Guan:
                if (!commit(Leap, 321, 24))
                    orbit(150, .49f);
                break;
            case Croc:
                if (!commit(Ambush, 244, 34))
                    walk(f + side * .12f, speed * (range < 245 ? .2f : 1.f));
                break;
            case Theri:
                if (!commit(Claw, 141, 11))
                    walk(f + side * std::sin(e.age * .048f) * .79f, speed);
                break;
            case Utah:
                // The second swing punishes a dodge back into the landing lane.
                if (e.move == Pounce && range < 142)
                    windup(e, Claw);
                else if (!commit(Pounce, 277, 14))
                    walk(f + side * (range > 260 ? .78f : .13f), speed);
                break;
            case Kentro:
                if (range < 195)
                    windup(e, Hammer);
                else if (range < 438 && e.move != Quills && hostile(*this) < 2)
                    windup(e, Quills);
                else
                    walk(f, speed);
                break;
            case Allo:
                if (range < 201 && e.move != Jaws)
                    windup(e, Jaws);
                else if (!commit(Leap, 334, 18))
                    walk(f + side * .25f, speed);
                break;
            case Sucho:
                if (range < 199 && e.move != HookClaw)
                    windup(e, HookClaw);
                else if (range < 135 && e.move == HookClaw)
                    windup(e, Bite);
                else if (range < 438 && e.age > 24 && hostile(*this) < 3)
                    windup(e, Venom);
                else
                    orbit(208, .54f);
                break;
            case Raptor: {
                int alive = 0;
                bool busy = false;
                for (auto &ally : pack)
                    if (ally.type == Raptor && ally.hp > 0) {
                        ++alive;
                        if (ally.mode == Wind || ally.mode == Commit)
                            busy = true;
                    }
                e.phase = alive < 3;
                // The closest free lane commits while the others circle to cover escape routes.
                int delay = e.first ? e.rank * 21 : alive == 1 ? 5 : 18;
                if (!busy && commit(Pounce, 282, delay))
                    break;
                float radius = busy ? 178.f + 31 * e.rank : 130.f;
                walk(f * std::clamp((range - radius) * .018f, -1.f, 1.f) + side * (busy ? 1.f : .4f),
                     speed * (alive == 1 ? 1.27f : 1.f));
                break;
            }
            default: break;
            }
            break;
        }
        if (e.type == Pipe) {
            if (range < 490 && hostile(*this) < 3 && e.age >= 19)
                windup(e, Spit);
            else
                walk(f * std::clamp((range - 325) * .03f, -1.f, 1.f) + perp(f) * (.55f * e.flank),
                     speed);
            break;
        }
        Move move = e.type == Ram ? Bash : Bite;
        float reach = e.type == Ram ? 375 : 175;
        if (range < reach && reserve(*this, move, range)) {
            windup(e, move);
            break;
        }
        if (range < reach + 40) {
            e.mode = Circle;
            walk(perp(f) * e.flank + f * ((range - reach + 10) * .03f), speed * .76f);
        } else {
            e.mode = Approach;
            walk(f + perp(f) * ((range > 310 ? .38f : .15f) * e.flank), speed);
        }
        break;
    }
    case Wind:
        if (e.age * a.wind <= a.track * e.duration) {
            V target = e.move == Leap ? constrain(prey(e), e.radius()) : prey(e);
            // Hold the last safe aim if the hunter jumps over a hole mid-tell.
            if (e.move != Leap || !gapAhead(e, target, true)) {
                e.target = target;
                e.face = e.lock = f;
            }
        }
        if ((e.move == Rush || e.move == Stomp) && (e.age == 12 || e.age == 38))
            emit(Drum, e.p);
        if (e.age >= e.duration) {
            e.state(Commit, a.active);
        }
        break;
    case Commit:
        if (e.age > e.duration) {
            int recovery = e.type == Raptor && e.phase ? 52 : a.rest;
            if (((e.type == Utah || e.type == Troodon) && e.move == Pounce) ||
                (e.type == Allo && e.move == Leap) || (e.type == Sucho && e.move == HookClaw))
                recovery = 15;
            e.state(Rest, std::lround(recovery / std::min(1.65f, e.pace * (e.phase ? 1.12f : 1.f))));
            break;
        }
        if (e.move == Leap) {
            e.p = mix(e.p, e.target, 1.f / (e.duration - e.age + 1));
            if (e.age == e.duration - 5)
                emit(Splash, e.target);
        } else if (e.move == Eruption) {
            if (e.age == 1) {
                emit(Drum, e.target, {}, 3);
                for (int i = -1; i <= 1; ++i)
                    emit(Splash, e.impact(i));
            }
        } else if (e.move == Venom) {
            if (e.age == 1 || e.age == 28)
                shoot((e.age == 1 ? -1 : 1) * 7 * rad);
        } else if (e.move == Frost) {
            int n = e.type == King ? 2 : 1;
            for (int i = -n; i <= n; ++i)
                shoot(i * 23 * rad);
        } else if (e.move == Blizzard) {
            if (e.age == 1 || e.age == 46)
                for (int i = -3; i <= 3; ++i)
                    shoot((i * 18 + (e.age == 1 ? 0 : 9)) * rad);
        } else if (e.move == Claw || e.move == Gore || e.move == HookClaw || e.move == Flame) {
            if (e.age == 1)
                emit(e.move == Flame ? Hiss : Heavy, e.p, e.lock);
        } else if (e.move == Quills) {
            int spread = e.phase ? 4 : 3;
            for (int i = -spread; i <= spread; ++i)
                shoot(i * 15 * rad);
        } else if (e.move == Torrent && (e.age - 1) % 8 == 0)
            shoot(((e.age - 1) / 8 - 3) * e.flank * 11 * rad);
        else if (e.move == Stomp && e.age == 1) {
            emit(Drum, e.p, {}, 6);
            emit(Splash, e.p);
        } else if (e.move == Jaws && e.age == 8)
            emit(Heavy, e.p, e.lock);
        else if (e.move == Spit)
            shoot(0);
        else if (e.move == Rain && (e.age - 1) % 18 == 0)
            shoot(((e.age - 1) / 18 - 1) * 19 * rad);
        else if (e.move == Bite || e.charging() || e.move == Dive || e.move == Pounce ||
                 e.move == Dart || e.move == Ambush) {
            V next = e.p + e.lock * (terrain * a.length / a.active);
            // Brake before a newly targeted gap or an overshoot. Never bend a
            // locked charge toward the player after its telegraph.
            if (gapAhead(e, next + e.lock * 8)) {
                e.state(Rest, a.rest);
                emit(Splash, e.p, -e.lock);
            } else if (boundary(next, e.radius()) >= 1 && e.charging()) {
                e.p = constrain(next, e.radius());
                emit(Splash, e.p, e.lock, 6);
                if (e.type == King) {
                    e.open = 90;
                    e.state(Down, 90);
                } else
                    e.state(Rest, a.rest);
            } else
                e.p = next;
        }
        break;
    case Rest:
        if (e.type == Compy || e.type == Raptor)
            walk(-f + perp(f) * e.flank, speed * .76f);
        else if (e.type == Pachy && e.age < 30)
            e.p += unit(navigate(e, e.lock)) * (3.f * (1 - e.age / 30.f));
        else if (e.type == Dilo || e.type == Cryo)
            walk(perp(f) * e.flank * .8f + f * ((range - 285) * .013f), speed * .61f);
        else if (e.type == Pipe)
            walk(perp(f) * e.flank + f * std::clamp((range - 315) * .025f, -1.f, 1.f), speed);
        else if (e.age < 14 && e.move != Tide && e.move != Rain)
            e.p += unit(navigate(e, e.lock), {}) * (2 * (1 - e.age / 14.f));
        if (e.age >= e.duration) {
            e.state(Approach);
            e.flank *= -1;
        }
        break;
    case Shed:
        // Open a spread of firing angles after the molting tell.
        if (e.age > 20 && e.age < 100 && range < 312) {
            V retreat = unit(-f - unit(e.p) * .64f, -f);
            if (boundary(e.p + retreat * 26, e.radius()) > .98f)
                retreat = unit(-e.p + perp(f) * (190 * e.flank));
            walk(retreat, 237);
        }
        if (e.age >= e.duration)
            e.state(Approach);
        break;
    case Down:
        if (e.age >= e.duration)
            e.state(Approach);
        break;
    case Dead: break;
    }
    if (e.mode == Approach || e.mode == Circle || e.mode == Rest) {
        V beforeSeparation = e.p;
        for (auto &b : pack)
            if (&b != &e && b.hp > 0 && b.airborne() == e.airborne()) {
                float overlap = b.radius() + e.radius() - len(e.p - b.p);
                if (overlap > 0)
                    e.p += unit(e.p - b.p) * std::min(overlap * .4f, 2.f);
            }
        // Separate physical bodies, never the remembered target. A stale
        // sighting inside a vent must not shove a retreating hunter back in.
        V away = e.obscured ? e.p - h.p : -to;
        float gap = e.radius() + body - len(away);
        if (gap > 0 && !h.airborne() && !e.airborne() && !h.ground.fall)
            e.p += unit(away, -e.face) * std::min(gap * .36f, 3.f);
        // Crowd spacing must not push an animal over the lip. Preserve real knockback.
        if (island.biome == Biome::Cloud && !e.flyer() && !inPool(beforeSeparation) && inPool(e.p))
            e.p = beforeSeparation;
    }
    slide(e.glide, e.prev, e.p, e.airborne());
    e.p = constrain(e.p, e.radius());
    if (e.sweeping()) {
        V next = e.sweepFacing(float(e.age));
        e.gait += 3.4f * len(next - e.face);
        e.face = next;
        e.tail = -next;
    } else {
        float bend = std::atan2(cross(e.tail, -e.face), dot(e.tail, -e.face));
        e.tail = turn(e.tail, std::clamp(bend * .1f, -.16f, .16f));
    }
    e.gait += len(e.p - e.prev) * (e.armored() ? .039f : .106f);
}
} // namespace salt
