#include "game.hpp"
namespace salt {
using enum Action;
static void decay(int &i) {
    i = std::max(0, i - 1);
}

void Game::strike(Swing s, int credit) {
    h.action = Strike;
    h.swing = s;
    h.blade = blades[s];
    h.lock = h.aim;
    h.age = 1;
    ++h.swings;
    if (s == Thrust) {
        float fraction = sat(float(credit - brace) / (charged - brace));
        h.blade.reach = std::lerp(minThrust, blades[Thrust].reach, fraction);
        h.blade.power = 18 + int((blades[Thrust].power - 18) * fraction);
    } else if (s == Counter) {
        h.riposte = 0;
    } else
        h.age += std::min(credit, h.blade.start);
    h.blade.reach += extraReach;
    h.combo = s >= Hook ? 0 : s + 1;
    h.comboLeft = 0;
}
void Game::intent(Input in) {
    decay(h.dashCD);
    decay(h.guardCD);
    decay(h.riposte);
    decay(h.inv);
    if (h.comboLeft && !--h.comboLeft)
        h.combo = 0;
    h.aim = unit(in.aim, h.aim);
    h.aimDistance = in.aimDistance;
    ++h.age;
    if (h.action == Strike && h.remaining() < 0) {
        h.comboLeft = comboWindow;
        h.action = Free;
        if (h.buffered) {
            in.press = true;
            in.release |= h.released;
            h.buffered = h.released = false;
        }
    }
    if ((h.action == Dash && h.age > dashTime) || (h.action == Guard && h.age > guardTime) ||
        (h.action == Hurt && h.age > hurtTime) || (h.action == Absorbing && h.age > absorbTime) ||
        (h.action == Parrying && h.age > 29) || (h.action == Blocking && h.age > blockTime) ||
        (h.action == Jumping && h.age >= jumpTime) || (h.action == Diving && h.age > diveTime + 12))
        h.action = Free;
    bool recover = h.action == Strike && h.remaining() < h.blade.end / 2;
    bool loose = h.action == Free || h.action == Raise;
    bool afterSwing = h.action == Strike && h.age > h.blade.start + h.blade.live;
    if (in.press && h.riposte && (loose || h.action == Guard)) {
        strike(Counter);
    } else if (in.dodge && !h.dashCD && (loose || recover)) {
        h.action = Dash;
        h.age = 1;
        h.lock = unit(in.move, h.aim);
        h.dashCD = dashCooldown;
        h.buffered = h.released = false;
        h.combo = 0;
        evaded = true;
        emit(Splash, h.p, -h.lock);
    } else if (in.guard && !h.guardCD && (loose || afterSwing || h.action == Guard)) {
        h.action = Guard;
        h.age = 1;
        h.lock = h.aim;
        h.guardCD = guardCooldown;
        h.buffered = h.released = false;
        h.combo = 0;
        emit(Swipe, h.p, h.lock);
    } else if (h.action == Strike) {
        if (in.press && h.remaining() < bufferWindow)
            h.buffered = true;
        if (in.release && h.buffered)
            h.released = true;
    } else {
        if (in.press && h.action == Free) {
            h.action = Raise;
            h.age = 1;
        }
        if (h.action == Raise) {
            if (h.age == charged)
                emit(Click, h.p, h.aim);
            if (in.release)
                strike(h.age >= brace ? Thrust : Swing(h.combo), h.age);
        }
    }
    float speed = runSpeed * (1.f + .01f * speedBonus);
    bool ice = island.biome == Biome::Tundra && !h.airborne() && inPool();
    if (ice && !h.glide.active())
        h.glide.delta = h.vel * step;
    if (!h.airborne() && inPool()) {
        switch (island.biome) {
        case Biome::Beach:
        case Biome::Swamp: speed *= 1.22f; break;
        case Biome::Jungle: speed *= mudSpeed; break;
        case Biome::Tundra: break;
        default: break;
        }
    }
    if (h.action == Blocking)
        speed *= .28f;
    if (h.action == Raise && h.age >= brace)
        speed *= .6f;
    if (h.action == Strike)
        speed *= h.live() ? .35f : .7f;
    if (h.action == Guard)
        speed *= .6f;
    if (h.action == Dash) {
        float x = float(h.age - 1) / dashTime;
        h.vel = {};
        h.p += h.lock * (dashLength * (2 * (1 - x) - 1.f / dashTime) / dashTime);
    } else if (h.action == Diving) {
        if (h.age <= diveTime)
            h.p = mix(h.p, h.diveTarget, 1.f / (diveTime + 1 - h.age));
    } else if (h.action == Hurt) {
        h.p += h.vel * step;
        h.vel = h.vel * .84f;
    } else {
        V dv = unit(in.move, {}) * speed - h.vel;
        bool steering = len(in.move) > .01f;
        float acceleration = runSpeed / (steering ? 8.f : 6.f);
        h.vel += unit(dv, {}) * std::min(len(dv), acceleration);
        h.p += h.vel * step;
        if (h.live()) {
            if (h.age == h.blade.start + 1) {
                emit(h.swing == Counter ? Perfect : h.swing == Thrust ? Heavy : Swipe, h.p, h.lock);
            }
            h.p += h.lock * (h.blade.advance / h.blade.live);
        }
    }
    moved |= len(in.move) > 0;
    V momentum = h.glide.delta;
    slide(h.glide, h.prev, h.p, h.airborne());
    if (ice && dot(momentum, momentum) > 0)
        h.vel = momentum * hz;
    followPath();
    if (!h.glide.active())
        h.gait += len(h.p - h.prev) * .088f;
    h.cape = mix(h.cape, -unit(h.vel + h.aim * 90, h.aim), .085f);
}

void Game::resetLine(int cooldown) {
    line = {};
    line.cool = cooldown;
    for (auto &e : pack)
        e.grace = 0;
}
void Game::contacts() {
    if (!line.on)
        return;
    if (len(h.p - line.base) >= breaking) {
        emit(Break, h.p);
        resetLine(recall);
        return;
    }
    for (auto &e : pack) {
        decay(e.grace);
        if (!ready() || e.hp <= 0 || e.arriving() || e.airborne()) {
            e.grace = 0;
            continue;
        }
        float r = e.footR() + line.radius();
        V p = e.foot(), before = p + (e.prev - e.p);
        bool on = segment(line.base, h.p, p) <= r;
        bool passed = distance(line.base, h.p, before, p) <= r ||
                      distance(line.base, line.previousEnd, before, p) <= r;
        if (on || passed) {
            e.contact = near(line.base, h.p, p);
            e.grace = on ? lineGrace + 1 : std::max(e.grace, lineGrace);
        }
    }
    line.previousEnd = h.p;
}
void Game::trip() {
    if (line.cool || h.action == Hurt)
        return;
    if (!line.on) {
        resetLine();
        line.on = true;
        line.base = line.previousEnd = h.p;
        planted = true;
        emit(Plant, h.p);
        return;
    }
    if (len(h.p - line.base) < minLine) {
        resetLine(recall);
        emit(Break, h.p);
        return;
    }
    if (!ready())
        return;
    int count = 0;
    for (auto &e : pack) {
        if (!e.grace || e.hp <= 0 || e.airborne())
            continue;
        ++count;
        if (!e.armored())
            e.state(Mode::Down, stagger);
        else if (e.charging()) {
            e.open = exposedTime;
            e.state(Mode::Down, exposedTime);
        } else if (e.mode == Mode::Rest)
            e.state(Mode::Down, std::max(30, e.duration - e.age));
        hurt(e, line.boost ? chargedTripDamage : tripDamage, unit(e.p - h.p), e.armored(), true);
    }
    emit(count > 1 ? Double : Snap, h.p, line.base - h.p, count ? 4 : 0);
    if (count) {
        score.trips += count;
        if (count > 1)
            ++score.multi;
    }
    resetLine(count ? caught : missed);
}

void Game::hurt(Enemy &e, int amount, V direction, bool big, bool pierce) {
    if (e.hp <= 0 || e.arriving() || e.ground.fall)
        return;
    bool shell = false;
    if (!pierce && e.armored()) {
        if (e.open)
            amount = std::lround(amount * 1.5f);
        else if (dot(e.face, unit(h.p - e.p)) >= std::cos(armorHalf * rad) && e.kind != Dinosaur::Rex &&
                 e.kind != Dinosaur::Spino) {
            amount = std::lround(amount * .7f);
            shell = true;
        }
    }
    e.hp -= amount;
    e.bar = 125;
    e.flash = 10;
    e.kick = direction * knockback(e.armored() ? .4f : big ? fullStrikeKick : 1.5f);
    emit(shell ? Armor : Flesh, e.p, direction, big ? 8 : 3);
    if (e.hp <= 0) {
        // Keep the lethal pose separate from AI movement and ordinary hit flashes.
        e.lastLift = e.flyer() ? e.flightLift() : e.airborne() ? 1.f : 0.f;
        e.deathPush = unit(direction, -e.face);
        e.flash = e.bar = e.open = 0;
        e.glide = {};
        e.clearingGap = false;
        bool lastBoss = room == 3 && std::none_of(pack.begin(), pack.end(),
                                                  [](const Enemy &other) { return other.hp > 0; });
        e.state(Mode::Dead, lastBoss ? bossFallTicks : enemyFallTicks);
        emit(Kill, e.p, direction, e.type == King ? 8 : 4);
        if (score.ticks - score.last > chainWindow)
            score.chain = 0;
        score.links += std::min(125, 25 * score.chain);
        score.best = std::max(score.best, ++score.chain);
        score.last = score.ticks;
        ++score.defeated;
        score.kills += species[e.type].value;
    }
}
static bool overlaps(const Enemy &e, V a, V b, float r) {
    if (e.ground.fall)
        return false;
    if (e.type == King)
        return distance(a, b, e.p - e.face * torsoBack, e.p + e.face * torsoFront) <= r + torsoRadius;
    return segment(a, b, e.p) <= r + e.radius();
}
void Game::cast() {
    spear.prev = spear.p;
    if (!spear.flying) {
        if (len(spear.p - h.p) <= (spear.stranded ? 42 : 30)) {
            spear = {};
            emit(Pick, h.p);
        }
        return;
    }
    V next = spear.p + spear.aim * (1030 * step);
    spear.p = constrain(next, body);
    for (auto &e : pack) {
        if (e.hp <= 0 || e.arriving() || e.ground.fall)
            continue;
        if (overlaps(e, spear.prev, spear.p, 10)) {
            hurt(e, power(throwDamage), spear.aim, true, true);
            emit(Click, h.p);
            spear = {};
            return;
        }
    }
    if (boundary(next, body) >= 1) {
        spear.flying = false;
        emit(Plant, spear.p);
    }
}
void Game::attacks() {
    if (h.action == Diving && h.age == diveTime) {
        emit(Heavy, h.p, h.lock, 4);
        emit(Splash, h.p);
        for (auto &e : pack)
            if (!e.airborne() && overlaps(e, h.p, h.p, diveRadius))
                hurt(e, power(diveDamage), unit(e.p - h.p, h.lock), true);
    }
    if (spear.out)
        cast();
    for (auto &e : pack) {
        if (e.hp <= 0)
            continue;
        if (h.live() && e.struck != h.swings &&
            !(e.airborne() && (h.swing == Spin || h.swing == Hook))) {
            int samples = (h.swing == Hook || h.swing == Spin) ? 4 : 0;
            for (int i = 0; i <= samples; ++i) {
                V v = h.lock;
                if (samples)
                    v = turn(v, std::lerp(h.arc(-1), h.arc(), float(i) / samples));
                if (!overlaps(e, h.p + v * 10, h.p + v * h.blade.reach, h.blade.radius))
                    continue;
                e.struck = h.swings;
                hurt(e, power(h.blade.power), v, h.blade.power >= blades[Thrust].power);
                if (samples && !e.armored())
                    e.kick = v * knockback(5.f);
                break;
            }
        }
        for (auto &s : shots)
            if (s.returned && s.life > 0 && e.hp > 0 && overlaps(e, s.prev, s.p, 8)) {
                hurt(e, s.power, unit(s.v), true, true);
                s.life = 0;
            }
    }
}

static V reflectedVelocity(const Game &g, const Shot &shot) {
    const auto &h = g.h;
    float speed = len(shot.v) * reflectSpeed;
    // With the cursor inside the guard, keep throwing outward along the aim.
    if (h.aimDistance <= deflectRadius)
        return h.aim * speed;
    V target = h.p + h.aim * h.aimDistance;
    // Lead only a foe directly under the reticle. The shot flies straight after release.
    for (const auto &foe : g.pack) {
        if (foe.hp <= 0 || foe.arriving() || len(foe.p - target) > foe.radius())
            continue;
        float flight = std::min(.35f, len(foe.p - shot.p) / std::max(1.f, speed));
        V lead = (foe.p - foe.prev) * (flight * hz);
        target = foe.p + unit(lead, {}) * std::min(42.f, len(lead));
        break;
    }
    V direction = target - shot.p;
    return (dot(direction, h.aim) > 0 ? unit(direction, h.aim) : h.aim) * speed;
}

void Game::defend(Enemy *e, Shot *s, V side, int damage, bool block, Species source) {
    bool safe = h.action == Dash && h.age >= safeFrom && h.age <= safeUntil;
    bool guard = block && h.blocks(side);
    if (e)
        e->used = true;
    if (h.action == Blocking) {
        if (e && e->charging()) {
            e->state(Mode::Down, 58);
            e->open = 58;
            e->kick = unit(e->p - h.p, h.lock) * knockback(3.f);
        }
        emit(Armor, h.p, unit(side), 4);
        return;
    }
    if (e && h.parries(side) && !e->groundHazard()) {
        ++score.perfects;
        h.action = Free;
        h.inv = std::max(h.inv, 16);
        V direction = unit(e->p - h.p, h.lock);
        e->state(Mode::Down, 62);
        hurt(*e, parryPower(), direction, true, true);
        e->kick = direction * knockback(2 * fullStrikeKick);
        emit(Parry, h.p, direction, 9);
        return;
    }
    if (guard || (safe && h.age <= perfectUntil)) {
        ++score.perfects;
        if (!spear.out)
            h.riposte = counterTime;
        if (line.on)
            line.boost = true;
        emit(guard ? Parry : Perfect, guard && s ? s->p : h.p, h.aim, 7);
        if (guard) {
            guarded = true;
            h.guardCD = 0;
            if (e && !e->armored())
                e->state(Mode::Down, 50);
            if (s) {
                s->returned = true;
                s->v = reflectedVelocity(*this, *s);
                s->life = pearlLife;
                s->power = pearlDamage;
                s->prev = s->p;
            }
        }
        return;
    }
    if (safe || h.inv)
        return;
    h.inv = hitProtection;
    int soak = std::min(h.shield, damage);
    h.shield -= soak;
    damage -= soak;
    if (!damage) {
        emit(Armor, h.p, {}, 4);
        return;
    }
    cause = source;
    causeKind = e ? e->kind : s ? s->kind : Dinosaur::Breakwater;
    h.hp = std::max(0, h.hp - damage);
    harmed = true;
    score.chain = 0;
    h.vel = unit(side) * (e && e->move == HookClaw ? 460.f : -370.f);
    h.action = Hurt;
    h.age = 0;
    h.combo = 0;
    h.buffered = h.released = false;
    emit(Ouch, h.p, -unit(side), 5);
}
// Spend one catch across both horizontal projectiles and falling shells.
void Game::absorb() {
    Shot *shot = nullptr;
    Enemy *bird = nullptr;
    float closest = absorbRadius;
    for (auto &s : shots) {
        if (s.returned || s.life <= 0)
            continue;
        float d = segment(s.prev - h.prev, s.p - h.p, {});
        if (d <= closest) {
            shot = &s;
            closest = d;
        }
    }
    for (auto &e : pack) {
        if (e.move != Drop || e.used || e.hp <= 0 ||
            (e.mode != Mode::Wind && e.mode != Mode::Commit))
            continue;
        // Intercept at chest height. At impact, the shell's whole splash is catchable.
        bool landing = e.mode == Mode::Commit && e.age > 0;
        float distance = len(h.p - e.target);
        float radius = landing ? patterns[Drop].length + body : absorbRadius;
        if (e.shellHeight() > absorbHeight || distance > radius || ((bird || shot) && distance >= closest))
            continue;
        bird = &e;
        closest = distance;
    }
    if (!bird && !shot)
        return;
    V origin = bird ? bird->target : shot->p;
    V lift{0, bird ? -bird->shellHeight() : 0};
    if (bird)
        bird->used = true;
    else
        shot->life = 0;
    int healed = std::min(absorbHeal, h.maxHP - h.hp);
    h.hp += healed;
    h.action = Free;
    events.push_back({Absorbed, origin, lift, 5, healed});
}
void Game::incoming() {
    if (h.action == Absorbing)
        absorb();
    // Collect first. Every successful defense resolves before any remaining damage.
    struct Contact {
        Enemy *e;
        Shot *s;
        V side;
        int power;
        bool block;
        Species type;
    };
    std::vector<Contact> hits;
    for (auto &e : pack) {
        if (e.mode != Mode::Commit || e.age == 0 || e.used || e.hp <= 0)
            continue;
        V delta = h.p - e.p, side = -e.lock;
        bool hit = false;
        switch (e.move) {
        case Bite: hit = e.age >= 15 && segment(e.p, e.p + e.lock * 35, h.p) <= body + 16; break;
        case Skull:
        case Bash:
        case Rush:
            hit = segment(e.prev, e.p + e.lock * (e.type == King ? 58 : 30), h.p) <=
                  body + (e.type == King ? bossLane : ramLane);
            break;
        case Dive:
        case Dart:
        case Pounce:
        case Ambush:
            hit = (!e.airborne() && segment(e.prev, e.p + e.lock * 17, h.p) <= body + e.lungeRadius());
            break;
        case Drop:
            if (e.age == 1) {
                emit(Drum, e.target, {}, 3);
                emit(Splash, e.target);
            }
            [[fallthrough]];
        case Leap:
        case Eruption: {
            int n = e.move == Eruption ? 1 : 0;
            if (e.move != Leap || e.age >= patterns[Leap].active - 5)
                for (int i = -n; i <= n; ++i)
                    hit |= len(h.p - e.impact(i)) <= patterns[e.move].length + body;
            side = -delta;
            break;
        }
        case HookClaw:
        case Gore:
        case Flame:
        case Claw:
        case Shove:
            hit = len(delta) <= patterns[e.move].length + body &&
                  dot(unit(delta), e.lock) >= std::cos(e.fanWidth() * .5f * rad);
            side = -delta;
            break;
        case Jaws:
            hit = e.age >= 8 && e.age <= 19 &&
                  segment(e.p + e.lock * 25, e.p + e.lock * patterns[Jaws].length, h.p) <= body + 36;
            break;
        case Stomp:
            hit = len(h.p - e.p) <= patterns[Stomp].length + body;
            side = -delta;
            break;
        case Hammer:
        case Tide:
            side = e.p - h.p;
            hit = segment(e.club(e.age - 1), e.club(e.age), h.p) <= clubRadius + body;
            break;
        default: break;
        }
        if (hit && (!h.airborne() || e.move == Dive))
            hits.push_back({&e, nullptr, side, e.damage(e.move), patterns[e.move].block, e.type});
    }
    for (auto &s : shots) {
        if (s.returned || s.life <= 0)
            continue;
        // Sweep in the moving hunter's frame. Only a real body contact can cause damage.
        V from = s.prev - h.prev, to = s.p - h.p;
        float distance = segment(from, to, {});
        // Aim the guard at the visible shot, including oblique shots in a spread.
        // Use the approach direction for point-blank hits that already crossed the center.
        V side = -s.v;
        if (distance > hitRadius) {
            if (!h.guarding() || distance > deflectRadius || dot(from, s.v) >= 0)
                continue;
            side = h.blocks(to) ? to : from;
            if (!h.blocks(side))
                continue;
        }
        hits.push_back({nullptr, &s, side, s.power, true, room == 3 ? King : s.source});
    }
    std::stable_partition(hits.begin(), hits.end(), [&](const Contact &c) {
        return (c.block && h.blocks(c.side)) || (c.e && !c.e->groundHazard() && h.parries(c.side));
    });
    for (auto &c : hits) {
        defend(c.e, c.s, c.side, c.power, c.block, c.type);
        if (c.s && !c.s->returned)
            c.s->life = 0;
    }
    std::erase_if(shots, [](auto &s) { return s.life <= 0; });
}

// Evaluate after damage and healing so a fatal hit never plays a warning.
void Game::updateHealthCue() {
    if (!h.lowHealth())
        healthWarned = false;
    else if (needsHealthCue() && !healthWarned) {
        emit(LowHealth, {});
        healthWarned = true;
    }
}

void Game::fall() {
    stage = Stage::Fall;
    timer = 0;
    h.inv = h.riposte = 0;
    h.vel = {};
    h.glide = {};
    h.action = Free;
    resetLine();
    shots.clear();
    // An already thrown spear falls where it was, never back into the hunter's hands.
    spear.flying = false;
    spear.prev = spear.p;
    emit(Fail, h.p);
}
void Game::advanceDefeat(Enemy &e) {
    ++e.age;
    if (e.age == e.impactTick())
        emit(e.finale() ? Crash : Thump, e.p);
}
void Game::tick(Input in) {
    events.clear();
    if (paused || stage == Stage::Choice || stage == Stage::Lost || stage == Stage::Won)
        return;
    ++timer;
    if (cinematic()) {
        playScene(in.skip);
        return;
    }
    h.prev = h.p;
    if (stage == Stage::Finish || stage == Stage::Fall) {
        if (pitLoss && h.ground.fall)
            playerTerrain();
        for (auto &e : pack) {
            e.prev = e.p;
            decay(e.flash);
            if (e.mode == Mode::Dead)
                advanceDefeat(e);
        }
        if (stage == Stage::Finish) {
            if (timer == 30) {
                h.action = Free;
                h.age = 0;
                h.vel = {};
            }
            if (room == 3 && timer == 147)
                emit(Win, h.p);
            if (timer >= finishTicks()) {
                if (story() && level == storyLevels) {
                    stage = Stage::Rescue;
                    timer = 0;
                } else
                    rewards();
            }
        } else {
            if (timer == kneeTick || timer == proneTick)
                emit(Thump, h.p);
            if (timer == spearDropTick && !spear.out)
                emit(SpearDrop, h.p);
            if (timer >= hunterFallTicks)
                stage = Stage::Lost;
        }
        return;
    }
    if (descent > 0) {
        if (!--descent)
            emit(Splash, h.p, {}, 3);
        return;
    }
    if (island.biome == Biome::Volcano)
        cycleVents();
    if (stage == Stage::Path) {
        // Once launched there is no platform to stand on until the far end.
        if (dropping() && lane >= 0 && h.p.x >= 490)
            in.move = {1, 0};
        if (!h.ground.fall)
            intent({in.move, in.aim});
        playerTerrain();
        if (!h.hp) {
            fall();
            return;
        }
        if (h.p.x >= exitX())
            crossBridge();
        updateHealthCue();
        return;
    }
    if (room != 3 || pack.empty() || pack[0].mode != Mode::Enter)
        ++score.ticks;
    ++roomAge;
    if (score.ticks - score.last > chainWindow)
        score.chain = 0;
    for (int &cd : h.cool)
        decay(cd);
    if (!h.ground.fall) {
        abilities(in);
        intent(in);
    }
    if (!h.ground.fall && h.action != Dash && !h.airborne() && !h.glide.active()) {
        // Soft separation, capped per tick. Never magnetize the scout to a rush.
        for (auto &e : pack) {
            if (e.hp <= 0 || e.arriving() || e.airborne() || e.mode == Mode::Commit ||
                e.mode == Mode::Down)
                continue;
            V away = h.p - e.p;
            float inside = body + e.radius() - len(away);
            if (inside > 0)
                h.p = constrain(h.p + unit(away, -e.face) * std::min(1.35f, inside * .12f), body);
        }
    }
    playerTerrain();
    decay(line.cool);
    if (line.on)
        ++line.age;
    for (auto &e : pack) {
        e.prev = e.p;
        if (e.mode == Mode::Dead) {
            advanceDefeat(e);
            continue;
        }
        bool hidden = h.ground.fall || blocked(e.p, h.p);
        // An attack already tracking the last sighting spends the one blind attempt.
        if (hidden && !e.obscured && steaming() && (e.mode == Mode::Wind || e.mode == Mode::Commit))
            e.seeking = true;
        e.obscured = hidden;
        if (!e.obscured) {
            e.lastSeen = h.p;
            e.seeking = false;
        }
        if (!e.ground.fall && (!e.clearingGap || e.hp <= 0))
            think(e, in.skip);
        creatureTerrain(e);
    }
    for (auto &s : shots) {
        s.prev = s.p;
        s.p += s.v * step;
        --s.life;
    }
    // Integrate the locked motion before testing the new rope and the swept feet.
    contacts();
    if (in.line)
        trip();
    attacks();
    bool boosted = line.boost;
    if (!h.ground.fall)
        incoming();
    else
        std::erase_if(shots, [](auto &s) { return s.life <= 0; });
    if (!boosted && line.boost)
        for (auto &e : pack)
            if (ready() && !e.airborne() && e.hp > 0 &&
                segment(line.base, h.p, e.foot()) <= line.radius() + e.footR()) {
                e.grace = lineGrace + 1;
                e.contact = near(line.base, h.p, e.foot());
            }

    std::erase_if(pack, [](auto &e) { return e.mode == Mode::Dead && e.age > e.duration; });
    if (!h.hp) {
        fall();
        return;
    }
    if (!h.ground.fall)
        advance();
    updateHealthCue();
}
} // namespace salt
