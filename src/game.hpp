#pragma once
#include "geometry.hpp"
#include <cstdint>
#include <vector>
namespace salt {
enum class Run { Story, Endless };
enum class Stage { Fight, Choice, Path, Fall, Finish, Lost, Opening, Rescue, Won };
enum class Action {
    Free,
    Raise,
    Strike,
    Dash,
    Guard,
    Hurt,
    Absorbing,
    Parrying,
    Jumping,
    Diving,
    Blocking
};
enum class Mode { Enter, Approach, Circle, Wind, Commit, Rest, Down, Shed, Dead };
enum Cue {
    Swipe,
    Heavy,
    Click,
    Flesh,
    Armor,
    Parry,
    Perfect,
    Plant,
    Snap,
    Double,
    Break,
    Ouch,
    Kill,
    Hiss,
    Whistle,
    Snort,
    Roar,
    Pearl,
    Splash,
    Pick,
    Win,
    Fail,
    DrawIn,
    Absorbed,
    Bellow,
    Screech,
    Beat,
    Drum,
    Surf,
    LowHealth,
    SpearDrop,
    Thump,
    Crash,
    CueCount
};
constexpr bool isCall(Cue c) {
    return c == Roar || c == Bellow || c == Screech;
}
constexpr Cue bossCall(Dinosaur kind) {
    using enum Dinosaur;
    switch (kind) {
    case Pack:
    case Quetzal: return Screech;
    case Stego:
    case Bronto:
    case Trike:
    case Anky:
    case Styraco: return Bellow;
    default: return Roar;
    }
}
constexpr float callPitch(Dinosaur kind) {
    constexpr std::array pitch{1.f,  1.f,   1.08f, .85f,  .99f,  .95f, 1.24f,
                               .89f, 1.11f, 1.04f, 1.15f, 1.12f, 1.03f};
    static_assert(pitch.size() == int(Dinosaur::Count));
    return pitch[int(kind)];
}
struct Event {
    Cue cue;
    V p, v;
    int stop;
    int healed = 0;
};
struct Input {
    V move{}, aim{};
    bool press = false, release = false, dodge = false, guard = false, line = false, skip = false;
    float aimDistance = 0; // Zero for directional input without a pointer.
};
struct Wheel {
    double debt = 0;
    Input pending{};
    void clear() { *this = {}; }
    // Edges survive both empty video frames and impact pauses.
    template <class Tick> void frame(double dt, Input in, Tick tick) {
        pending.move = in.move;
        pending.aim = in.aim;
        pending.aimDistance = in.aimDistance;
        pending.press |= in.press;
        pending.release |= in.release;
        pending.dodge |= in.dodge;
        pending.guard |= in.guard;
        pending.line |= in.line;
        pending.skip |= in.skip;
        debt += std::clamp(dt, 0., .1) * hz;
        while (debt >= 1. - 1e-9) {
            debt = std::max(0., debt - 1.);
            if (tick(pending))
                pending = {.move = in.move, .aim = in.aim, .aimDistance = in.aimDistance};
        }
    }
};
struct Glide {
    V delta{};
    bool active() const { return dot(delta, delta) > 1.e-8f; }
};
struct Footing {
    V safe{};
    int fall = 0, grace = 0;
};
struct Hunter {
    Footing ground{};
    Glide glide{};
    V diveTarget{};
    float diveHeight = 0;
    bool airborne() const {
        return action == Action::Jumping || (action == Action::Diving && age < diveTime);
    }
    float height() const {
        if (action == Action::Diving)
            return diveHeight * (1 - sat(float(age) / diveTime));
        if (action != Action::Jumping)
            return 0;
        float t = sat(float(age) / jumpTime);
        return 360 * t * (1 - t);
    }
    V landing(V direction, float distance) const {
        return constrain(
            p + unit(direction, aim) * (distance > 0 ? std::min(diveRange, distance) : diveRange), body);
    }
    V p{}, prev{}, aim{1, 0}, vel{}, lock{1, 0}, cape{-1, 0};
    int hp = fullHP, maxHP = fullHP, shield = 0;
    bool lowHealth() const { return hp > 0 && hp < 10; }
    Action action = Action::Free;
    Swing swing = Jab;
    Blade blade = blades[Jab];
    int age = 0, combo = 0, comboLeft = 0, dashCD = 0, guardCD = 0, inv = 0, riposte = 0;
    int swings = 0;
    std::array<int, int(Ability::Count)> cool{};
    int cooldown(Ability a) const {
        if (a == Ability::Dash)
            return dashCD;
        if (a == Ability::Deflect)
            return guardCD;
        return cool[int(a)];
    }
    bool parries(V side) const {
        return action == Action::Parrying && age >= 2 && age <= 11 && dot(lock, unit(side)) >= .35f;
    }
    float gait = 0, aimDistance = 0;
    bool buffered = false, released = false;
    bool guarding() const { return action == Action::Guard && age >= 1 && age <= guardUntil; }
    bool blocks(V side) const {
        return guarding() && dot(lock, unit(side)) >= std::cos(guardHalf * rad);
    }
    bool live() const {
        return action == Action::Strike && age > blade.start && age <= blade.start + blade.live;
    }
    int remaining() const { return blade.start + blade.live + blade.end - age; }
    float arc(int offset = 0) const {
        return (sat(float(age - blade.start + offset) / blade.live) - (swing == Spin ? 0.f : .5f)) *
               (swing == Spin ? 360.f : sweepDegrees) * rad;
    }
};
inline constexpr V rexPerch{140, -248};
struct Entrance {
    V offset{};
    float height = 0, scale = 1, tuck = 0, crouch = 0, roar = 0, bank = 0;
};
struct DefeatPose {
    V ground{}, offset{};
    float recoil = 0, fold = 0, bounce = 0, tilt = 0, tail = 0, fade = 0, t = 0;
};
struct Enemy {
    Footing ground{};
    Glide glide{};
    V lastSeen{};
    int lastGap = -1; // Remember an unsafe lip for the rest of this encounter.
    bool obscured = false, seeking = false, returning = false, clearingGap = false;
    float pace = 1, force = 1;
    int damage(Move m) const { return int(std::lround(patterns[m].power * force)); }
    int windTime(Move m) const { return std::lround(patterns[m].wind / std::min(1.38f, pace)); }
    Species type = Reed;
    Dinosaur kind = Dinosaur::Breakwater;
    int maxHP = 0;
    int rank = 0;
    V p{}, prev{}, face{-1, 0}, tail{1, 0}, lock{}, target{}, kick{}, contact{};
    Mode mode = Mode::Enter;
    Move move = Bite;
    int id = 0, hp = 26, age = 0, duration = 0, flank = 1, attack = 0, struck = -1, grace = 0, open = 0,
        flash = 0, bar = 0;
    bool used = false, phase = false, first = true, rainDue = false;
    float gait = 0;
    bool reef = false;
    V deathPush{};
    float lastLift = 0;
    bool finale() const { return mode == Mode::Dead && duration == bossFallTicks; }
    int impactTick() const { return finale() ? 128 : 40; }
    DefeatPose defeat(float alpha = 1) const;
    float radius() const { return species[type].r; }
    bool charging() const {
        return mode == Mode::Commit && (move == Rush || move == Bash || move == Skull);
    }
    bool armored() const {
        return type == King || type == Ram || type == Pachy || type == Croc || type == Kentro ||
               type == Proto;
    }
    bool flyer() const {
        return type == Ptero || type == Gull || type == Archae || type == Rhampho || type == Quetz;
    }
    bool airborne() const {
        if (clearingGap && hp > 0)
            return true;
        if (mode == Mode::Down || mode == Mode::Dead || mode == Mode::Rest)
            return false;
        if (flyer())
            return mode != Mode::Commit || move != Dive || age < 9;
        return mode == Mode::Commit && move == Leap && age < patterns[Leap].active - 5;
    }
    bool arriving() const {
        return !returning && (type == King || type == Raptor || type == Quetz) && mode == Mode::Enter;
    }
    int touchdown() const { return type == Raptor ? 94 + rank * 13 : 109; }
    Entrance entrance(float interpolation = 1) const;
    float flightLift() const {
        if (clearingGap)
            return 1;
        if (mode == Mode::Commit)
            return move == Dive ? sat(1 - age / 9.f) : 1 - sat(float(age) / duration);
        if (mode == Mode::Approach && !first)
            return sat(age / 18.f);
        return airborne() ? 1.f : 0.f;
    }
    float flap(float time) const { return std::sin(time * (type == Gull ? 17 : 11) + id); }
    float altitude(float time) const { return 19 + flightLift() * (48 + 7 * flap(time)); }
    bool groundHazard() const {
        return move == Stomp || move == Drop || move == Leap || move == Eruption || move == Flame;
    }
    float fanWidth() const {
        return move == Flame      ? 58
               : move == Claw     ? 157
               : move == Gore     ? 129
               : move == HookClaw ? 96
                                  : shoveSpan;
    }
    float shellHeight() const {
        return mode == Mode::Wind ? 165.f * (1 - sat(float(age) / std::max(1, duration))) : 0;
    }
    V impact(int i) const { return target + perp(lock) * (i * 168.f); }
    float lungeRadius() const {
        return move == Ambush ? 27 : move == Pounce ? 23 : move == Dart ? 14 : 20;
    }
    V foot() const { return type == King ? p + face * bossFoot : p; }
    float footR() const { return type == King ? 42 : radius(); }
    float sweepStart = 0;
    bool sweeping() const {
        return (move == Hammer || move == Tide) &&
               (mode == Mode::Wind || mode == Mode::Commit || mode == Mode::Rest);
    }
    float sweepArc() const { return (move == Hammer ? 360.f : clubSpan) * rad; }
    V sweepFacing(float frame) const;
    float sweepReach(float frame) const;
    V club(float t) const {
        auto &pattern = patterns[move == Hammer ? Hammer : Tide];
        return p + turn(-lock, (sat(t / pattern.active) - .5f) * sweepArc()) *
                       (pattern.length - clubRadius);
    }
    void state(Mode m, int d = 0) {
        mode = m;
        age = 0;
        duration = d;
    }
};
struct Line {
    V base{}, previousEnd{};
    int age = 0, cool = 0;
    bool on = false, boost = false;
    float radius() const { return boost ? 14 : 10; }
};
struct Shot {
    V p, prev, v;
    int id, power, life = pearlLife;
    bool returned = false;
    Species source = Pipe;
    Dinosaur kind = Dinosaur::Breakwater;
};
struct Score {
    int kills = 0, links = 0, perfects = 0, multi = 0, clean = 0;
    int defeated = 0;
    int trips = 0, chain = 0, best = 0, last = -500, ticks = 0;
    int total() const {
        return kills + links + pointsPerfect * perfects + pointsMulti * multi + pointsClean * clean;
    }
};
struct Spear {
    V p{}, prev{}, aim{};
    bool out = false, flying = false, stranded = false;
};
struct Pool {
    V p;
    float r;
};
struct Island {
    unsigned terrain = 0;
    int theme = 0, waves = 0;
    Biome biome = Biome::Beach;
    Dinosaur boss = Dinosaur::Breakwater;
    std::vector<Pool> pools;
};
Island generate(unsigned seed, int level);
// Lanes are ordered north to south. Physics, planks and destination signs share this curve.
inline float pathY(int lane, float x) {
    return (lane - 1) * (168 + std::max(0.f, x - 330) * .41f);
}
struct Game {
    Stage stage = Stage::Fight;
    Run run = Run::Endless;
    bool story() const { return run == Run::Story; }
    bool cinematic() const { return stage == Stage::Opening || stage == Stage::Rescue; }
    void shipwreck();
    void playScene(bool skip);
    Hunter h;
    int level = 1, bossMaxHP = 0;
    Island island;
    Spear spear;
    std::array<Ability, 3> slots{};
    Ability abilityOffer = Ability::Empty, lastOffer = Ability::Empty;
    int bonusDamage = 0, extraReach = 0, speedBonus = 0, mend = 0, knockbackBonus = 0;
    float knockback(float base) const { return base * (1.f + .01f * knockbackBonus); }
    int buffAmount(Gift gift) const;
    bool full() const { return std::find(slots.begin(), slots.end(), Ability::Empty) == slots.end(); }
    bool equipped(Ability a) const { return std::find(slots.begin(), slots.end(), a) != slots.end(); }
    // Only erupting vents block sight. Warning sites share the next eruption's footprint.
    int ventTick = 0, ventRest = 0;
    unsigned ventRound = 0;
    bool steaming() const { return island.biome == Biome::Volcano && ventTick < geyserBurst; }
    int ventWarningStart() const { return geyserBurst + ventRest; }
    bool warningVents() const {
        return island.biome == Biome::Volcano && ventTick >= ventWarningStart();
    }
    void cycleVents();
    bool inPool(V p) const;
    bool inPool() const { return inPool(h.p); }
    bool blocked(V from, V to) const;
    V prey(const Enemy &e) const { return e.obscured ? e.lastSeen : h.p; }
    void sand(V &p) const;
    void playerTerrain();
    void creatureTerrain(Enemy &e);
    V navigate(const Enemy &e, V desired) const;
    bool gapAhead(const Enemy &e, V target, bool leap = false) const;
    bool pitLoss = false;
    int descent = 0;
    void slide(Glide &glide, V before, V &after, bool airborne) const;
    std::array<int, int(Dinosaur::Count)> defeated{};
    bool eligible(Dinosaur kind) const {
        int clear = defeated[int(kind)];
        return clear > 0 && level - clear >= 5;
    }
    Dinosaur causeKind = Dinosaur::Breakwater;
    unsigned routeSeed = 0;
    Biome previous = Biome::Count;
    std::array<int, int(Biome::Count)> visits{};
    // Lifetime visits select boss variants. The current tour only tracks bridge destinations.
    std::array<bool, biomeCount> toured{};
    std::array<Biome, 3> paths{};
    int lane = -1;
    bool atFork() const { return room == 3 && stage == Stage::Path; }
    bool climbing() const { return atFork() && island.biome == Biome::Desert; }
    bool dropping() const { return atFork() && island.biome == Biome::Cloud; }
    float exitX() const { return climbing() ? pyramidExit : width + bridge; }
    float stairHeight(float x) const {
        if (!climbing() || lane < 0 || x < pyramidBase)
            return 0;
        float tread = (x - pyramidBase) / ledgeWidth;
        float fraction = tread - std::floor(tread);
        // Lift onto the next stone just before crossing the riser.
        float u = sat((fraction - .57f) / .43f);
        return ledgeRise * (std::floor(tread) + u * u * (3 - 2 * u));
    }
    float pathLift() const {
        if (descent)
            return 188.f * std::pow(float(descent) / descentTicks, .74f);
        if (lane < 0)
            return 0;
        if (climbing())
            return stairHeight(h.p.x);
        if (!dropping())
            return 0;
        float t = sat((h.p.x - 490) / 290);
        return 102 * std::sin(pi * t) - 182 * t * t;
    }
    Dinosaur nextBoss(Biome biome) const {
        return routeBosses[int(biome) + (visits[int(biome)] % 2) * int(Biome::Count)];
    }
    Island preview(int n, Biome biome) const;
    void loadIsland(int index, Biome biome);
    void rollPaths();
    void crossBridge();
    void followPath();
    void swapSlots(int a, int b);
    void rewards();
    void group();
    void upgrade(Gift gift);
    void abilities(Input &in);
    void cast();
    int power(int base) const { return base + bonusDamage; }
    int parryPower() const { return 3 * power(blades[Thrust].power); }
    Line line;
    Score score;
    std::vector<Enemy> pack;
    std::vector<Shot> shots;
    std::vector<Event> events;
    unsigned seed = 0, random = 0;
    int room = 0, wave = 0, timer = 0, serial = 0, roomAge = 0;
    bool paused = false, harmed = false, moved = false, planted = false, guarded = false, evaded = false;
    Species cause = Reed;
    std::array<Gift, 2> offer{};
    void start(unsigned n, Run mode = Run::Endless);
    void tick(Input in);
    bool healthWarned = false;
    bool needsHealthCue() const {
        return !paused && (stage == Stage::Fight || stage == Stage::Path) && h.lowHealth();
    }
    void updateHealthCue();
    bool choose(int which, int replace = -1);
    void enter(int index);
    void advance();
    void spawn(Species type, V position, int delay = 45, Dinosaur veteran = Dinosaur::Breakwater);
    void emit(Cue c, V p, V v = {}, int stop = 0) { events.push_back({c, p, v, stop}); }
    void intent(Input in);
    void strike(Swing s, int credit = 0);
    void think(Enemy &e, bool skip);
    void windup(Enemy &e, Move move);
    void contacts();
    bool ready() const {
        return line.on && !line.cool && line.age >= lineArm && len(h.p - line.base) >= minLine;
    }
    void resetLine(int cooldown = 0);
    void trip();
    void hurt(Enemy &e, int amount, V direction, bool big = false, bool pierce = false);
    void attacks();
    void absorb();
    void incoming();
    void defend(Enemy *e, Shot *s, V side, int damage, bool block, Species source);
    void finish();
    void fall();
    void advanceDefeat(Enemy &e);
    int finishTicks() const { return room == 3 ? bossFallTicks : enemyFallTicks; }
    bool fallen() const { return stage == Stage::Fall || stage == Stage::Lost; }
    unsigned roll() {
        random = random * 1664525u + 1013904223u;
        return random >> 8;
    }
};
} // namespace salt
