#include "endless_pilot.hpp"
#include "game.hpp"
#include "music.hpp"
#include "save.hpp"
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
using namespace salt;
#define CHECK(expr)                                                                                     \
    do {                                                                                                \
        if (!(expr)) {                                                                                  \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr);                                \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
static Game arena(V enemy = {90, 0}) {
    Game g;
    g.start(173);
    g.pack.resize(1);
    g.island.pools.clear();
    g.slots = {Ability::Dash, Ability::Deflect, Ability::Cord};
    g.h.p = g.h.prev = {};
    g.h.aim = {1, 0};
    auto &e = g.pack.front();
    e.p = e.prev = enemy;
    e.state(Mode::Down, 600);
    return g;
}
static void wait(Game &g, int t) {
    while (t-- > 0)
        g.tick({});
}
static void first() {
    Viewport vp(1600, 1200);
    Camera c{{35, -27}, .85f};
    for (V p : {V{}, V{490, 305}, V{-530, -365}, V{430, -260}}) {
        V screen = c.screen(p);
        CHECK(len(c.ground(vp.design(screen * vp.scale + vp.edge)) - p) < .001f);
    }
    CHECK(len(vp.aim({0, 0}, c, {}, {0, 1}) - V{0, 1}) == 0);
    V v = unit({2, -3});
    CHECK(len(vp.aim(c.screen(v * 80) * vp.scale + vp.edge, c, {}, {1, 0}) - v) < .001f);
    auto g = arena();
    g.tick({.press = true, .release = true});
    wait(g, 13);
    CHECK(g.pack[0].hp == 14);
    wait(g, 14);
    g.tick({.press = true, .release = true});
    wait(g, 10);
    CHECK(g.stage == Stage::Finish && g.pack.front().mode == Mode::Dead);
    wait(g, enemyFallTicks);
    CHECK(g.stage == Stage::Choice);
    g = arena({-80, 0});
    g.tick({.press = true, .release = true});
    wait(g, 14);
    CHECK(g.pack[0].hp == 26);
    g = arena();
    g.tick({.line = true});
    g.h.p = {140, 0};
    wait(g, 12);
    CHECK(g.pack[0].grace);
    g.tick({.line = true});
    CHECK(g.pack[0].hp == 10 && g.line.cool == caught);
    g = arena({300, 0});
    for (int i = 0; i < 10; ++i)
        g.tick({.move = {1, 1}});
    CHECK(std::abs(len(g.h.vel) - runSpeed) < .01);
    g.tick({.guard = true});
    g.shots.push_back({g.h.p, g.h.p, {-315, 0}, 100, 5});
    g.tick({});
    CHECK(g.h.riposte && g.shots[0].returned);
    g.tick({.press = true});
    CHECK(g.h.swing == Counter && !g.h.riposte);
}
static void dashReward() {
    Game g;
    g.start(6);
    CHECK(!g.equipped(Ability::Dash));
    for (int i = 0; i < 5000 && (g.stage == Stage::Fight || g.stage == Stage::Finish); ++i)
        g.tick(voyage(g));
    CHECK(g.stage == Stage::Choice && g.abilityOffer == Ability::Dash);
    CHECK(g.choose(1) && g.slots[0] == Ability::Dash);
    for (int i = 0; i < 700 && g.stage == Stage::Path; ++i)
        g.tick(voyage(g));
    CHECK(g.level == 2 && g.stage == Stage::Fight);
    V before = g.h.p;
    g.tick({.move = {1, 0}, .dodge = true});
    CHECK(g.h.action == Action::Dash && g.h.dashCD == dashCooldown && g.h.p.x > before.x);
}
static void swings() {
    auto g = arena({350, 0});
    Wheel wheel;
    auto tick = [&](Input i) {
        g.tick(i);
        return true;
    };
    wheel.frame(.002, {.press = true}, tick);
    wheel.frame(.002, {.release = true}, tick);
    CHECK(g.h.swings == 0);
    wheel.frame(.005, {}, tick);
    CHECK(g.h.swings == 1);
    wait(g, 15);
    g.tick({.press = true, .release = true});
    wait(g, 11);
    CHECK(g.h.swings == 2 && g.h.swing == Advance);
    wait(g, 90);
    CHECK(g.h.swings == 2);
    for (int length : {17, 18, 46, 66, 125}) {
        g = arena({400, 0});
        g.tick({.press = true});
        wait(g, length - 2);
        g.tick({.release = true});
        CHECK(g.h.swing == (length >= 18 ? Thrust : Jab));
        if (length == 18)
            CHECK(g.h.blade.power == 18);
        if (length >= 66)
            CHECK(g.h.blade.power == 42);
        wait(g, 90);
        CHECK(g.h.swings == 1);
    }
    g = arena({400, 0});
    g.tick({.press = true});
    wait(g, 26);
    g.tick({.dodge = true});
    wait(g, 30);
    g.tick({.release = true});
    CHECK(!g.h.swings);
    CHECK(std::abs(g.h.p.x - dashLength) < .001f);
    for (int extra : {47, 48}) {
        g = arena({400, 0});
        g.tick({.press = true, .release = true});
        while (g.h.action != Action::Free)
            g.tick({});
        wait(g, extra - 1);
        g.tick({.press = true, .release = true});
        CHECK(g.h.swing == (extra < 48 ? Advance : Jab));
    }
    g = arena({80, 0});
    Enemy b = g.pack[0];
    b.p = b.prev = {162, 0};
    b.id = 23;
    g.pack.push_back(b);
    for (auto &e : g.pack)
        e.hp = 100;
    g.tick({.press = true});
    wait(g, 64);
    g.tick({.release = true});
    wait(g, 16);
    CHECK(g.pack[0].hp == 58 && g.pack[1].hp == 58);
    wait(g, 26);
    CHECK(g.pack[0].hp == 58 && g.pack[1].hp == 58);
    g = arena({0, -110});
    g.h.combo = 2;
    g.tick({.press = true, .release = true});
    wait(g, 24);
    CHECK(g.pack[0].hp == 26);
    g = arena(dir(65 * rad) * 98);
    g.h.combo = 2;
    g.tick({.press = true, .release = true});
    wait(g, 24);
    CHECK(g.pack[0].hp == 3);
}
static Shot pearl(V p) {
    return {p, p, {-315, 0}, 77, 5};
}
static void defense() {
    for (int age : {1, 2, 9, 10, 15, 16, 17, 18, 24, 25}) {
        for (bool dodge : {false, true}) {
            Game g = arena({340, 0});
            g.h.action = dodge ? Action::Dash : Action::Guard;
            g.h.age = age - 1;
            g.shots.push_back(pearl(g.h.p));
            g.tick({});
            bool good = dodge ? age >= 2 && age <= 9 : age <= 24;
            bool safe = dodge ? age >= 2 && age <= 17 : age <= 24;
            CHECK(g.h.hp == (safe ? 30 : 25));
            CHECK(bool(g.h.riposte) == good);
            CHECK(g.score.perfects == int(good));
            if (good && !dodge)
                CHECK(g.shots.size() == 1 && g.shots.front().returned && g.shots[0].power == 28);
        }
    }
    auto g = arena({350, 0});
    g.tick({.dodge = true});
    wait(g, 30);
    CHECK(!g.h.riposte);
    g = arena({350, 0});
    g.tick({.guard = true});
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(g.shots.size() == 1 && g.shots[0].returned);
    CHECK(std::abs(len(g.shots[0].v) - 425.25f) < .01f);
    g.tick({.press = true});
    g.tick({.release = true});
    wait(g, 40);
    CHECK(g.h.swings == 1 && g.h.hp == fullHP && g.score.perfects == 1);
    g = arena({350, 0});
    g.tick({.guard = true});
    auto rear = pearl({});
    rear.v = {315, 0};
    g.shots.push_back(rear);
    g.tick({});
    CHECK(g.h.hp == 25);
    g = arena({350, 0});
    g.shots.push_back(pearl({}));
    g.shots.push_back(pearl({}));
    g.tick({.press = true});
    CHECK(g.h.hp == 25 && g.h.action == Action::Hurt);
    g = arena({40, 0});
    auto &e = g.pack[0];
    e.state(Mode::Commit, 24);
    e.age = 14;
    e.lock = {-1, 0};
    g.h.action = Action::Dash;
    g.h.age = 2;
    g.tick({});
    wait(g, 21);
    CHECK(g.score.perfects == 1 && g.h.hp == 30);
    g.tick({.press = true});
    g.tick({.release = true});
    CHECK(g.h.swing == Counter && g.h.swings == 1);
}
static Game rope(V point = {100, 0}) {
    auto g = arena(point);
    g.line.on = true;
    g.line.age = 16;
    g.line.base = {200, 0};
    g.contacts();
    return g;
}
static void lines() {
    auto g = rope();
    CHECK(g.pack[0].grace > 0);
    g.trip();
    CHECK(g.score.trips == 1 && g.pack[0].hp == 10 && g.pack[0].duration == 96);
    g = rope({100, 58});
    CHECK(!g.pack[0].grace);
    g.trip();
    CHECK(g.line.cool == missed && !g.score.trips);
    g = rope();
    auto copy = g.pack.front();
    copy.id = 88;
    copy.p = {58, 2};
    g.pack.push_back(copy);
    g.h.hp = 23;
    g.tick({.line = true});
    CHECK(g.score.multi == 1 && g.score.trips == 2 && g.h.hp == 23 && g.line.cool == caught);
    CHECK(!g.pack[0].grace && !g.pack[1].grace && !g.line.on);
    // Keep this recharge test independent of hit stun from the two recovering enemies.
    for (auto &enemy : g.pack)
        enemy.state(Mode::Down, caught + 1);
    wait(g, caught - 1);
    g.trip();
    CHECK(!g.line.on && g.line.cool == 1);
    g.tick({.line = true});
    CHECK(g.line.on && !g.line.cool);
    for (int i : {5, 6}) {
        g = rope({100, 44});
        auto &e = g.pack[0];
        e.prev = {100, -44};
        g.contacts();
        CHECK(e.grace == 6);
        e.prev = e.p;
        for (int j = 0; j < i; ++j)
            g.contacts();
        CHECK(bool(e.grace) == (i < 6));
        g.trip();
        CHECK(bool(g.score.trips) == (i < 6));
    }
    g = rope();
    g.h.p = {200, 0};
    g.trip();
    CHECK(g.line.cool == recall && !g.line.on);
    g = rope();
    g.h.p = {-321, 0};
    g.contacts();
    CHECK(!g.line.on && g.line.cool == recall);
    wait(g, recall);
    g.trip();
    CHECK(g.line.on && !g.pack[0].grace);
    g = rope({100, 31});
    CHECK(!g.pack[0].grace);
    g.tick({.guard = true});
    g.shots.push_back(pearl({}));
    g.tick({});
    CHECK(g.line.boost && g.pack[0].grace);
    g.trip();
    CHECK(g.pack[0].hp == 0);
    g = rope({66, 0});
    auto &enemy = g.pack[0];
    enemy.type = Ram;
    enemy.hp = 92;
    enemy.move = Bash;
    enemy.state(Mode::Commit, 67);
    enemy.lock = {-1, 0};
    g.tick({.line = true});
    CHECK(enemy.open == 150 && enemy.hp == 76 && g.h.hp == 30);
    g = rope({70, 0});
    g.pack[0].type = King;
    g.pack[0].hp = 540;
    g.pack[0].move = Rush;
    g.pack[0].lock = {-1, 0};
    g.pack[0].state(Mode::Commit, 100);
    g.tick({.line = true});
    CHECK(g.pack[0].open == 150 && g.h.hp == 30);
}
static void animals() {
    auto g = arena();
    auto &e = g.pack[0];
    e.type = Ram;
    e.hp = 92;
    e.face = {-1, 0};
    g.hurt(e, 20, {1, 0});
    CHECK(e.hp == 78);
    e.face = {1, 0};
    g.hurt(e, 20, {1, 0});
    CHECK(e.hp == 58);
    e.face = {-1, 0};
    e.open = 9;
    g.hurt(e, 20, {1, 0});
    CHECK(e.hp == 28);
    g = arena();
    auto &b = g.pack[0];
    b.type = King;
    b.hp = 540;
    b.face = {-1, 0};
    g.hurt(b, 20, {1, 0});
    CHECK(b.hp == 526);
    b.open = 15;
    g.hurt(b, 20, {1, 0});
    CHECK(b.hp == 496);
    b.hp = 269;
    g.tick({});
    CHECK(b.phase && b.mode == Mode::Shed);
    wait(g, 118);
    CHECK(b.phase && b.mode == Mode::Wind && b.move == Rain);
    wait(g, 121);
    CHECK(g.shots.size() == 3);
    g = arena({300, 0});
    g.shots.push_back(pearl({-50, 0}));
    wait(g, 239);
    CHECK(!g.shots.empty());
    g.tick({});
    CHECK(g.shots.empty());
    g = arena({350, 0});
    auto &r = g.pack[0];
    r.type = King;
    r.hp = 540;
    r.p = {463, 0};
    r.move = Rush;
    r.lock = {1, 0};
    r.state(Mode::Commit, 100);
    g.tick({});
    CHECK(r.open == 90);
    Game boss;
    boss.start(9);
    boss.enter(19);
    boss.island.pools.clear(); // Isolate charge lock from geyser sight lines.
    CHECK(len(boss.h.p - boss.pack[0].p) >= 400);
    boss.tick({.skip = true});
    boss.tick({});
    CHECK(boss.pack[0].move == Rush);
    wait(boss, 51);
    V dir = boss.pack[0].lock;
    for (int i = 0; i < 68; ++i)
        boss.tick({.move = {0, 1}});
    CHECK(boss.pack[0].lock == dir);
}
static void route() {
    for (unsigned i = 0; i < 100; ++i) {
        Game g;
        g.start(i);
        for (int j = 0; j < 3; ++j) {
            CHECK(g.level == j + 1);
            for (int k = 0; k < 3 && g.stage == Stage::Fight; ++k) {
                for (auto &e : g.pack) {
                    CHECK(boundary(e.p, e.radius()) < 1.0001f);
                    CHECK(len(e.p - g.h.p) > 190);
                }
                g.pack.clear();
                g.advance();
            }
            CHECK(g.stage == Stage::Choice && g.offer[0] != g.offer[1]);
            CHECK(g.offer[0] != None && (g.offer[1] == None) == (g.abilityOffer != Ability::Empty));
            wait(g, 40);
            CHECK(!g.score.ticks);
            g.choose(i % 2);
            CHECK(g.stage == Stage::Path);
            for (int t = 0; t < 700 && g.stage == Stage::Path; ++t)
                g.tick(voyage(g));
            CHECK(g.level == j + 2 && g.stage == Stage::Fight && g.shots.empty() && !g.line.cool);
        }
    }
    Game g;
    g.start(173);
    wait(g, 3500);
    CHECK(g.stage == Stage::Lost && g.h.hp == 0);
    g.h.riposte = 18;
    g.slots[0] = Ability::Dash;
    g.upgrade(Edge);
    g.shots.push_back(pearl({}));
    g.start(173);
    CHECK(g.h.hp == 30 && g.pack.size() == 2 && !g.h.riposte && g.shots.empty() && !g.line.on &&
          !g.equipped(Ability::Dash) && g.bonusDamage == 0 && g.events.empty());
    Game fresh;
    fresh.start(173);
    CHECK(g.random == fresh.random && g.pack[0].p == fresh.pack[0].p);
}
static void timing() {
    auto run = [](int fps) {
        Game g;
        g.start(71);
        Wheel wheel;
        for (int f = 0; f < fps * 6; ++f) {
            Input in{.move = {1, 1}, .aim = {1, 0}, .press = f % fps == 0, .release = f % fps == 0};
            wheel.frame(1. / fps, in, [&](Input event) {
                g.tick(event);
                return true;
            });
        }
        return g;
    };
    auto a = run(30);
    CHECK(a.score.ticks == 720);
    for (int fps : {60, 144}) {
        auto b = run(fps);
        CHECK(b.score.ticks == 720 && b.h.p == a.h.p && b.h.hp == a.h.hp && b.h.swings == a.h.swings);
        CHECK(b.pack.front().p == a.pack.front().p && a.score.total() == b.score.total());
    }
    a.paused = true;
    V p = a.h.p;
    wait(a, 360);
    CHECK(a.score.ticks == 720 && a.h.p == p);
    Wheel w;
    int stop = 7, calls = 0;
    w.frame(8. / 120, {.press = true, .release = true}, [&](Input i) {
        if (stop > 0) {
            --stop;
            return false;
        }
        ++calls;
        CHECK(i.press && i.release);
        return true;
    });
    CHECK(calls == 1);
    w.frame(.002, {.aim = {1, 0}, .guard = true, .aimDistance = 172}, [](Input) { return false; });
    w.frame(.016, {.aim = {1, 0}, .aimDistance = 172}, [&](Input i) {
        CHECK(i.guard == (calls == 1) && i.aimDistance == 172);
        ++calls;
        return true;
    });
    CHECK(calls == 3);
}
static void records() {
    auto g = arena();
    for (int i = 0; i < 8; ++i) {
        Enemy e;
        g.hurt(e, 60, {});
        g.score.ticks += 99;
    }
    CHECK(g.score.best == 8 && g.score.links == 25 * (1 + 2 + 3 + 4 + 5 + 5 + 5));
    g.score.perfects = 2;
    g.score.multi = 1;
    g.score.ticks = 241 * 120;
    g.finish();
    CHECK(g.score.total() == 800 + 625 + 80 + 75 + 100);
    std::istringstream prior("SALT2 65 50 80 0 0 930 160 16 12000");
    Save s = Save::parse(prior);
    s.record(19, 8000);
    CHECK(s.depth == 19 && s.high == 12000);
    s.record(14, 13449);
    s.reduced = true;
    std::stringstream data;
    s.write(data);
    auto saved = Save::parse(data);
    CHECK(saved.best == 930 && saved.fastest == 160 && saved.reduced);
    CHECK(saved.depth == 19 && saved.high == 13449);
    std::istringstream legacy("SALT1 20 50 80 1 0 549 19302");
    auto old = Save::parse(legacy);
    CHECK(old.best == 549 && old.muted && old.depth == 0 && old.high == 0 && old.fastest == 19302);
    for (auto bad : {"", "SALT2 1 2 3 0 0 42 44 -1 30", "SALT2 1 2 3 0 0 42 44 1",
                     "SALT1 -1 22 31 1 0 25 49", "SALT1 1 3 5 0 0 12 4 extra", "broken"}) {
        std::istringstream stream(bad);
        auto d = Save::parse(stream);
        CHECK(d.best == 0 && d.master == 65);
    }
}
static void alternatives() {
    // Cross the first boss using only player input, varying both rewards and controls.
    for (int mode = 0; mode < 4; ++mode) {
        for (unsigned seed : {173u, 93u, 95u}) {
            Game g;
            g.start(seed);
            for (int i = 0; i < hz * 240 && g.level <= 5 && g.stage != Stage::Lost; ++i) {
                if (g.stage == Stage::Choice)
                    CHECK(g.choose(mode == 0 ? 0 : mode == 1 ? 1 : draft(g), 0));
                Input in = voyage(g);
                if (mode == 2 && g.level == 1) {
                    in.press = i % 32 == 0;
                    in.release = in.press;
                }
                if (mode == 3)
                    in.dodge = in.guard = in.line = false;
                g.tick(in);
                CHECK(g.h.hp >= 0 && g.h.hp <= g.h.maxHP);
                if (g.stage == Stage::Fight)
                    CHECK(boundary(g.h.p, body) <= 1.0001f);
            }
            CHECK(g.level == 6 && g.island.biome != Biome::Beach && g.previous == Biome::Beach);
            if (mode == 0)
                CHECK(g.slots == decltype(g.slots){});
            if (mode == 3)
                CHECK(!g.planted && !g.guarded && !g.evaded);
        }
    }
}
static void cooldowns() {
    auto g = arena({360, 0});
    g.h.riposte = counterTime;
    g.upgrade(Reach);
    g.tick({.press = true});
    CHECK(g.h.swing == Counter && g.h.blade.power == 31 && g.h.blade.reach == 158);
    g = arena({360, 0});
    g.tick({.dodge = true});
    CHECK(g.h.dashCD == dashCooldown);
    wait(g, dashCooldown - 1);
    CHECK(g.h.dashCD == 1);
    g.tick({.dodge = true});
    CHECK(g.h.age == 1);
    g = arena({360, 0});
    g.tick({.guard = true});
    wait(g, 57);
    g.tick({.guard = true});
    CHECK(g.h.action == Action::Free);
    wait(g, 1);
    g.tick({.guard = true});
    CHECK(g.h.action == Action::Guard);
    g = arena({360, 0});
    g.tick({.line = true});
    g.h.p = {48, 0};
    wait(g, 10);
    CHECK(!g.ready());
    wait(g, 2);
    CHECK(g.ready());
    g = arena({350, 0});
    g.h.shield = 5;
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(!g.h.shield && g.h.hp == fullHP);
    g = arena({350, 0});
    g.stage = Stage::Choice;
    g.offer = {Heal, Edge};
    g.h.hp = 15;
    g.choose(0);
    CHECK(g.h.hp == 25);
    g = arena();
    auto &e = g.pack[0];
    e.type = King;
    e.hp = 540;
    e.open = 18;
    g.hurt(e, 20, {1, 0});
    CHECK(e.hp == 510);
}
static void lowHealth() {
    Game g = arena({350, 0});
    auto warned = [&] {
        return std::count_if(g.events.begin(), g.events.end(),
                             [](const Event &event) { return event.cue == LowHealth; });
    };
    // A shielded hit at 10 HP and a fatal hit should both be quiet.
    g.h.maxHP = 46;
    g.h.hp = 10;
    g.h.shield = 5;
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(!warned() && g.h.hp == 10 && !g.h.lowHealth());
    g.h.inv = 0;
    g.h.shield = 4;
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(g.h.hp == 9 && g.h.lowHealth() && warned() == 1);
    g.paused = true;
    wait(g, 3 * hz);
    CHECK(!warned() && !g.needsHealthCue());
    g.paused = false;
    for (int i = 0; i < hz * 4; ++i) {
        g.tick({});
        CHECK(!warned());
    }
    // Healing via Absorb immediately re-arms the next threshold crossing.
    g.slots[0] = Ability::Absorb;
    g.h.hp = 8;
    g.shots.push_back(pearl(g.h.p));
    g.tick({.dodge = true});
    CHECK(!warned() && g.h.hp == 10 && !g.needsHealthCue());
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(g.h.hp == 5 && warned() == 1);
    g.h.inv = 0;
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(!warned() && !g.needsHealthCue() && g.stage == Stage::Fall);
    g.start(3);
    g.tick({});
    CHECK(!warned() && !g.needsHealthCue());

    // A Cloud gap can still take health after a clear.
    g.stage = Stage::Path;
    g.island.biome = Biome::Cloud;
    g.island.pools = {{g.h.p, 55}};
    g.h.hp = 6;
    g.tick({});
    CHECK(g.h.hp == 1 && warned() == 1);
    g.rewards();
    wait(g, 3 * hz);
    CHECK(g.h.lowHealth() && !g.needsHealthCue() && !warned());
}
static void defeats() {
    auto pose = [](const Enemy &e) {
        CHECK(e.mode == Mode::Dead && e.flash == 0 && e.bar == 0);
        auto d = e.defeat();
        CHECK(std::isfinite(len(d.offset)) && std::isfinite(d.tilt));
        CHECK(d.t >= 0 && d.t <= 1 && d.fade >= 0 && d.fade <= 1);
        if (!e.age)
            CHECK(!d.fold && !d.fade && !len(d.offset));
        if (e.age >= e.impactTick())
            CHECK(d.fold > .999f);
        if (e.age == e.duration)
            CHECK(d.fade > .999f);
    };
    for (int i = 0; i < SpeciesCount; ++i) {
        auto g = arena();
        auto &e = g.pack.front();
        e.type = Species(i);
        e.state(Mode::Circle);
        g.hurt(e, 99999, {1, 0}, true, true);
        g.advance();
        CHECK(!e.finale() && e.duration == enemyFallTicks);
        CHECK(e.lastLift == (e.flyer() ? 1.f : 0.f));
        pose(e);
        int impacts = 0;
        for (int t = 0; t < enemyFallTicks; ++t) {
            CHECK(g.stage == Stage::Finish);
            g.tick({});
            pose(e);
            for (auto ev : g.events)
                impacts += ev.cue == Thump;
        }
        CHECK(g.stage == Stage::Choice && impacts == 1);
    }
    // Killing one enemy should leave the rest of the fight live.
    auto live = arena();
    live.spawn(Reed, {-300, 0}, 600);
    live.hurt(live.pack.front(), 500, {1, 0});
    wait(live, enemyFallTicks + 2);
    CHECK(live.stage == Stage::Fight && live.pack.size() == 1 && live.pack.front().hp > 0);
    for (int slot = 0; slot < int(routeBosses.size()); ++slot) {
        Game g;
        g.start(9);
        g.enter(slot * 5 + 4);
        g.tick({.skip = true});
        for (auto &e : g.pack)
            g.hurt(e, 99999, {1, 0}, true, true);
        g.advance();
        CHECK(std::count_if(g.pack.begin(), g.pack.end(), [](auto &e) { return e.finale(); }) == 1);
        CHECK(g.pack.back().finale() && g.pack.back().kind == routeBosses[slot]);
        int crashes = 0, wins = 0;
        for (int t = 0; t < bossFallTicks; ++t) {
            CHECK(g.stage == Stage::Finish);
            g.tick({});
            pose(g.pack.back());
            for (auto ev : g.events) {
                if (ev.cue == Crash) {
                    CHECK(t + 1 == g.pack.back().impactTick());
                    ++crashes;
                }
                if (ev.cue == Win) {
                    CHECK(crashes == 1);
                    ++wins;
                }
            }
        }
        CHECK(crashes == 1 && wins == 1 && g.stage == Stage::Choice);
        CHECK(g.abilityOffer != Ability::Empty && g.choose(0));
    }
    for (bool thrown : {false, true}) {
        auto g = arena();
        g.h.hp = 0;
        g.spear.out = g.spear.flying = thrown;
        g.fall();
        int drops = 0, impacts = 0;
        for (int t = 1; t <= hunterFallTicks; ++t) {
            CHECK(g.stage == Stage::Fall && !g.needsHealthCue());
            g.tick({.press = true});
            for (auto ev : g.events) {
                if (ev.cue == SpearDrop) {
                    CHECK(t == spearDropTick);
                    ++drops;
                }
                if (ev.cue == Thump) {
                    CHECK(t == kneeTick || t == proneTick);
                    ++impacts;
                }
            }
        }
        CHECK(g.stage == Stage::Lost && drops == !thrown && impacts == 2);
        CHECK(g.spear.out == thrown && !g.spear.flying);
    }
}
static void fieldGuide() {
    std::istringstream prior("SALT2 54 65 18 0 1 4 0 12 0");
    Save journal = Save::parse(prior);
    CHECK(journal.reduced && journal.depth == 12 && !journal.encounters);
    auto g = arena();
    journal.sight(g.pack.front());
    CHECK(journal.seen(Reed) && !journal.seen(Pipe));
    for (int i = 0; i < 12; ++i) {
        g.enter(i * 5 + 4);
        auto &e = g.pack.front();
        auto before = journal.encounters;
        journal.sight(e);
        CHECK(!journal.seen(e.type, e.kind));
        if (i % 2)
            g.tick({.skip = true});
        else
            wait(g, e.touchdown());
        journal.sight(e);
        CHECK(journal.seen(e.type, e.kind) && journal.encounters != before);
        auto after = journal.encounters;
        journal.sight(e);
        CHECK(journal.encounters == after);
    }
    std::stringstream data;
    journal.write(data);
    auto copy = Save::parse(data);
    CHECK(copy.encounters == journal.encounters && copy.reduced && copy.depth == 12);
    CHECK(copy.seen(Reed) && !copy.seen(Pipe));
    std::istringstream bad("SALT3 54 65 18 0 1 4 0 12 0 -1");
    auto repaired = Save::parse(bad);
    CHECK(!repaired.encounters && repaired.depth == 12);
}
#include "endless.inc"
#include "highlands.inc"
#include "navigation.inc"
#include "story.inc"
int main(int argc, char **argv) {
    struct Test {
        const char *name;
        void (*fn)();
    };
    Test tests[] = {{"projection", first},
                    {"swings", swings},
                    {"defense", defense},
                    {"line", lines},
                    {"animals", animals},
                    {"route", route},
                    {"timing", timing},
                    {"records", records},
                    {"dashReward", dashReward},
                    {"alternatives", alternatives},
                    {"cooldowns", cooldowns},
                    {"islands", islands},
                    {"equipment", equipment},
                    {"throwing", throwing},
                    {"deflection", deflection},
                    {"absorbRange", absorbRange},
                    {"shellCatch", shellCatch},
                    {"parryForce", parryForce},
                    {"reactions", reactions},
                    {"bosses", bosses},
                    {"voyage", voyageTest},
                    {"wildlife", wildlife},
                    {"flight", flight},
                    {"bossCycle", bossCycle},
                    {"rarity", rarity},
                    {"bossRewards", bossRewards},
                    {"forks", forks},
                    {"hazards", hazards},
                    {"jumpDive", jumpDive},
                    {"spearBlock", spearBlock},
                    {"geyserSight", geyserSight},
                    {"momentum", momentum},
                    {"difficultyCurve", difficultyCurve},
                    {"reinforcements", reinforcements},
                    {"quicksand", quicksand},
                    {"skyGaps", skyGaps},
                    {"pyramid", pyramid},
                    {"music", musicTest},
                    {"highlandRun", highlandRun},
                    {"bossEntrances", bossEntrances},
                    {"ventCycle", ventCycle},
                    {"smokeSearch", smokeSearch},
                    {"cloudRouting", cloudRouting},
                    {"bridgeHistory", bridgeHistory},
                    {"routePreviews", routePreviews},
                    {"tierBuffs", tierBuffs},
                    {"knockback", knockback},
                    {"lowHealth", lowHealth},
                    {"defeats", defeats},
                    {"fieldGuide", fieldGuide},
                    {"tailTurns", tailTurns},
                    {"shipwreck", shipwreck},
                    {"storyRun", storyRun},
                    {"storyUnlock", storyUnlock}};
    for (auto &t : tests)
        if (argc == 1 || argv[1] == std::string(t.name)) {
            t.fn();
            std::printf("%s passed\n", t.name);
        }
    return 0;
}
