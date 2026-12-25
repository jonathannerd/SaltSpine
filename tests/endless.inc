// Endless-mode fixtures share the simulation helpers in checks.cpp.
static Game islandArena(Ability a, V p = {320, 0}) {
    Game g;
    g.start(174);
    g.h.p = g.h.prev = {};
    g.h.aim = {1, 0};
    g.island.pools.clear();
    g.slots[0] = a;
    g.pack.resize(1);
    auto &e = g.pack[0];
    e.p = e.prev = p;
    e.hp = e.maxHP = 100;
    e.state(Mode::Down, 2000);
    return g;
}
static void islands() {
    using enum Ability;
    Game g;
    g.start(983);
    int pairs = 0, bosses = 0;
    Biome destination = Biome::Beach, last = Biome::Count;
    std::array<int, biomeCount> visits{};
    bool seen[int(Count)]{};
    for (int level = 1; level <= 1000; ++level) {
        if (g.descent)
            wait(g, descentTicks);
        CHECK(g.level == level && g.stage == Stage::Fight && g.room >= 0 && g.room <= 3);
        auto area = g.preview(level, destination);
        CHECK(area.terrain == g.island.terrain && area.theme == g.room && !area.pools.empty());
        CHECK(area.terrain != generate(982, level).terrain);
        CHECK((level % 5 == 0) == (g.room == 3));
        CHECK(g.island.biome == destination && g.previous == last && g.visits == visits);
        if (g.room == 3) {
            bool raptors = area.boss == Dinosaur::Pack;
            CHECK(g.pack.size() == (raptors ? 3u : 1u) &&
                  g.pack[0].type == (raptors                          ? Raptor
                                     : area.boss == Dinosaur::Quetzal ? Quetz
                                                                      : King));
            CHECK(g.pack[0].kind ==
                  routeBosses[int(destination) + biomeCount * (visits[int(destination)] % 2)]);
            int hp = 0;
            for (auto &e : g.pack)
                hp += e.hp;
            CHECK(hp == g.bossMaxHP);
            ++bosses;
        }
        Game same;
        same.start(983);
        same.routeSeed = g.routeSeed;
        same.visits = visits;
        same.defeated = g.defeated;
        same.loadIsland(level - 1, destination);
        CHECK(same.pack.size() == g.pack.size());
        for (size_t i = 0; i < g.pack.size(); ++i) {
            CHECK(g.pack[i].p == same.pack[i].p && g.pack[i].type == same.pack[i].type);
        }
        for (auto pool : area.pools)
            CHECK(boundary(pool.p, pool.r) < 1);
        for (int wave = 0; wave < area.waves; ++wave) {
            CHECK(g.wave == wave && g.pack.size() > 0);
            for (auto &e : g.pack) {
                CHECK(e.hp > 0 && boundary(e.p, e.radius()) < 1.0001f && len(e.p - g.h.p) >= 220);
                if (g.room != 3) {
                    auto roster = natives[int(area.biome)];
                    if (e.returning)
                        CHECK(g.eligible(e.kind) &&
                              (e.type == King || e.type == Raptor || e.type == Quetz));
                    else if (e.type >= Utah && e.type <= Sucho)
                        CHECK(level >= 6 && e.type == hunters[int(area.biome)]);
                    else
                        CHECK(std::find(roster.begin(), roster.end(), e.type) != roster.end());
                }
                e.hp = 0;
            }
            g.pack.clear();
            g.advance();
        }
        if (g.room == 3) {
            CHECK(g.stage == Stage::Finish);
            wait(g, bossFallTicks);
        }
        CHECK(g.stage == Stage::Choice && g.offer[0] != None);
        if (level % 5 == 0)
            CHECK(g.abilityOffer != Empty);
        if (g.abilityOffer != Empty) {
            seen[int(g.abilityOffer)] = true;
            CHECK(!g.equipped(g.abilityOffer) && g.offer[1] == None);
            auto previous = g.slots;
            int index = level % 3;
            bool full = g.full();
            if (full) {
                CHECK(!g.choose(1) && !g.choose(1, 3) && g.slots == previous);
                CHECK(g.stage == Stage::Choice);
            }
            CHECK(g.choose(1, index));
            CHECK(g.equipped(g.abilityOffer));
            if (full)
                for (int s = 0; s < 3; ++s)
                    CHECK(g.slots[s] == (s == index ? g.abilityOffer : previous[s]));
        } else {
            ++pairs;
            CHECK(g.offer[1] != None && g.offer[1] != g.offer[0]);
            auto slots = g.slots;
            CHECK(g.choose(level % 2) && slots == g.slots);
        }
        CHECK(!g.choose(0) && g.stage == Stage::Path);
        if (g.atFork()) {
            for (auto path : g.paths)
                CHECK(path != last && path != destination);
            last = destination;
            ++visits[int(last)];
            destination = g.paths[1];
        }
        g.h.p = {g.exitX() - 1, 0};
        g.h.vel = {runSpeed, 0};
        g.tick({.move = {1, 0}});
    }
    CHECK(g.level == 1001 && bosses == 200);
    // Only the 800 ordinary levels can roll a pair of buffs.
    CHECK(pairs > 585 && pairs < 695);
    for (int i = 1; i < int(Count); ++i)
        CHECK(seen[i]);
    auto slots = g.slots;
    g.start(g.seed);
    CHECK(g.level == 1 && g.slots != slots && !g.full() && g.h.maxHP == 30);
    CHECK(g.bonusDamage == 0 && g.extraReach == 0 && g.mend == 0);
    g.rewards();
    CHECK(g.offer[0] != None);
}
static void equipment() {
    auto g = islandArena(Ability::Empty);
    g.tick({.dodge = true, .guard = true, .line = true});
    CHECK(g.h.action == Action::Free && !g.line.on && !g.h.guardCD && !g.h.dashCD);
    g.tick({.press = true, .release = true});
    CHECK(g.h.action == Action::Strike);
    wait(g, 50);
    g.slots = {Ability::Cord, Ability::Deflect, Ability::Dash};
    g.tick({.dodge = true});
    CHECK(g.line.on && g.h.action == Action::Free);
    g.tick({.line = true});
    CHECK(g.h.action == Action::Dash && g.h.dashCD == dashCooldown);
    g.swapSlots(0, 2);
    wait(g, 30);
    g.tick({.dodge = true});
    CHECK(g.h.action == Action::Free);
    wait(g, 52);
    g.tick({.dodge = true});
    CHECK(g.h.action == Action::Dash);
    wait(g, 32);
    g.swapSlots(2, 1);
    g.tick({.line = true});
    CHECK(g.h.action == Action::Guard);
    g = islandArena(Ability::Spin);
    for (V v : {V{100, 0}, V{-100, 0}, V{0, 100}, V{0, -100}}) {
        auto e = g.pack.front();
        e.p = e.prev = v;
        g.pack.push_back(e);
    }
    g.upgrade(Edge);
    g.tick({.dodge = true});
    wait(g, 66);
    CHECK(g.pack[0].hp == 100);
    for (int i = 1; i <= 4; ++i)
        CHECK(g.pack[i].hp == 66);
    g.swapSlots(0, 2);
    g.tick({.line = true});
    CHECK(g.h.action == Action::Free);
    g.upgrade(Heart);
    g.upgrade(Ward);
    g.upgrade(Mending);
    g.upgrade(Reach);
    g.upgrade(Fleet);
    g.h.hp = 15;
    g.rewards();
    CHECK(g.h.hp == 18 && g.h.maxHP == 33 && g.h.shield == 6);
    g.enter(2);
    CHECK(g.h.hp == 18 && g.h.maxHP == 33 && g.h.shield == 6 && g.extraReach == 8 && g.speedBonus == 5);
    g.h.p = g.island.pools.front().p;
    CHECK(g.inPool());
}
static void throwing() {
    auto g = islandArena(Ability::Throw);
    g.tick({.dodge = true});
    CHECK(g.spear.out && g.spear.flying);
    g.tick({.press = true, .release = true});
    CHECK(!g.h.swings);
    wait(g, 37);
    CHECK(!g.spear.out && g.pack[0].hp == 60);
    g.tick({.press = true, .release = true});
    CHECK(g.h.action == Action::Strike);
    for (int i = 0; i < 16; ++i) {
        V v = dir(i * pi / 8);
        g = islandArena(Ability::Throw, -v * 200);
        g.slots[1] = Ability::Spin;
        g.slots[2] = Ability::Parry;
        g.tick({.aim = v, .dodge = true});
        wait(g, 175);
        CHECK(g.spear.out && !g.spear.flying && std::abs(boundary(g.spear.p, body) - 1) < .001f);
        g.tick({.press = true, .release = true, .dodge = true, .guard = true, .line = true});
        CHECK(!g.h.swings && g.h.action == Action::Free && g.spear.out);
        for (int t = 0; t < 250 && g.spear.out; ++t)
            g.tick({.move = v});
        CHECK(!g.spear.out);
        g.tick({.press = true, .release = true});
        CHECK(g.h.action == Action::Strike);
    }
}
static void deflection() {
    for (int slot = 0; slot < 3; ++slot) {
        auto g = islandArena(Ability::Deflect, {188, 0});
        g.swapSlots(0, slot);
        auto &enemy = g.pack.front();
        enemy.type = Pipe;
        g.windup(enemy, Spit);
        wait(g, patterns[Spit].wind + 1);
        CHECK(g.shots.size() == 1 && !g.shots.front().returned);
        while (!g.shots.empty() && g.shots[0].p.x > deflectRadius + 2)
            g.tick({});
        CHECK(g.shots.size() == 1 && g.shots[0].p.x > deflectRadius - 1);
        g.tick({.aim = unit(enemy.p),
                .dodge = slot == 0,
                .guard = slot == 1,
                .line = slot == 2,
                .aimDistance = len(enemy.p)});
        CHECK(g.shots.size() == 1 && g.shots[0].returned && g.shots[0].v.x > 0);
        CHECK(std::abs(len(g.shots[0].v) - 425.25f) < .01f);
        CHECK(g.h.hp == fullHP && g.h.guardCD == 0 && g.h.riposte == counterTime);
        wait(g, 65);
        CHECK(g.shots.empty() && enemy.hp == 100 - pearlDamage && g.score.perfects == 1);
    }
    // An off-center interception must still send the shot through a free-aim cursor.
    auto g = islandArena(Ability::Deflect);
    g.shots.push_back(pearl({51, 42}));
    g.tick({.aim = {1, 0}, .dodge = true, .aimDistance = 183});
    CHECK(g.shots.size() == 1 && g.shots[0].returned);
    CHECK(segment(g.shots[0].p, g.shots[0].p + g.shots[0].v, {183, 0}) < .001f);
    // Timing and alignment on the first active tick and at the outer radius.
    g = islandArena(Ability::Deflect);
    g.shots.push_back(pearl({deflectRadius + 315 * step, 0}));
    g.tick({.dodge = true});
    CHECK(g.shots.size() == 1 && g.shots[0].returned);
    g.shots.push_back({{-56, 0}, {-56, 0}, {315, 0}, 90, 5});
    g.tick({.aim = {-1, 0}, .dodge = true});
    CHECK(g.shots.size() == 2 && g.shots[1].returned && g.shots[1].v.x < 0);
    CHECK(g.h.age == 1 && g.score.perfects == 2);
    g = islandArena(Ability::Deflect);
    g.shots.push_back(pearl({deflectRadius + 3, 0}));
    g.tick({.dodge = true});
    CHECK(g.shots.size() == 1 && !g.shots[0].returned && g.h.hp == fullHP);
    g.tick({});
    CHECK(g.shots[0].returned);
    g = islandArena(Ability::Deflect);
    g.shots.push_back(pearl({58, 0}));
    g.tick({.aim = {-1, 0}, .dodge = true});
    CHECK(!g.shots.empty() && !g.shots[0].returned && g.h.hp == fullHP);
    wait(g, 18);
    CHECK(g.shots.empty() && g.h.hp == fullHP - 5 && !g.guarded);
    g = islandArena(Ability::Deflect);
    g.shots.push_back(pearl({-52, 0}));                        // Leaving behind the player.
    g.shots.push_back({{52, 0}, {52, 0}, {315, 0}, 91, 5});    // Moving away.
    g.shots.push_back({{50, 30}, {50, 30}, {0, -315}, 92, 5}); // Oblique incoming shot.
    g.tick({.dodge = true});
    CHECK(g.shots.size() == 3 && !g.shots[0].returned && !g.shots[1].returned && g.shots[2].returned);
    CHECK(g.score.perfects == 1 && g.h.hp == fullHP);
    g = islandArena(Ability::Deflect);
    g.strike(Jab);
    wait(g, blades[Jab].start + blades[Jab].live - 1);
    CHECK(g.h.live());
    g.shots.push_back(pearl({26, 0}));
    g.tick({.dodge = true});
    CHECK(g.guarded && g.h.hp == fullHP && g.shots.size() == 1 && g.shots[0].returned);
    g = islandArena(Ability::Deflect, {52, 0});
    auto &biter = g.pack.front();
    biter.move = Bite;
    biter.lock = {-1, 0};
    biter.state(Mode::Commit, patterns[Bite].active);
    biter.age = 14;
    g.tick({.dodge = true});
    CHECK(g.guarded && g.h.hp == fullHP && g.h.riposte && biter.mode == Mode::Down);
    g = islandArena(Ability::Deflect, {68, 0});
    auto &ram = g.pack.front();
    ram.type = Ram;
    ram.move = Bash;
    ram.lock = {-1, 0};
    ram.state(Mode::Commit, patterns[Bash].active);
    g.tick({.dodge = true});
    CHECK(!g.guarded && g.h.hp == fullHP - patterns[Bash].power);
}
static void checkCatch(const Game &g, int hp) {
    auto captures = std::count_if(g.events.begin(), g.events.end(),
                                  [](const Event &ev) { return ev.cue == Absorbed; });
    CHECK(captures == (hp < 0 ? 0 : 1));
    for (auto &ev : g.events)
        if (ev.cue == Absorbed)
            CHECK(ev.healed == hp);
}
static void absorbRange() {
    for (int slot = 0; slot < 3; ++slot) {
        auto g = islandArena(Ability::Absorb);
        g.swapSlots(0, slot);
        g.h.hp -= 3;
        g.shots.push_back(pearl({absorbRadius + 315 * step, 0}));
        g.tick({.aim = {-1, 0}, .dodge = slot == 0, .guard = slot == 1, .line = slot == 2});
        CHECK(g.shots.empty() && g.h.hp == fullHP - 1 && g.h.action == Action::Free);
        CHECK(g.h.cooldown(Ability::Absorb) == 7 * hz);
        checkCatch(g, 2);
        CHECK(g.events.front().cue == DrawIn && g.events.back().p.x == absorbRadius);
    }
    auto g = islandArena(Ability::Absorb);
    g.h.hp = fullHP - 1;
    g.shots.push_back(pearl({absorbRadius + 3, 0}));
    g.tick({.dodge = true});
    CHECK(g.h.hp == fullHP - 1 && g.shots.size() == 1 && g.h.action == Action::Absorbing);
    checkCatch(g, -1);
    g.tick({});
    CHECK(g.h.hp == fullHP && g.shots.empty());
    checkCatch(g, 1);
    g = islandArena(Ability::Absorb);
    g.shots.push_back(pearl({28, 0}));
    g.tick({.dodge = true});
    CHECK(g.h.hp == fullHP && g.shots.empty());
    checkCatch(g, 0);
    g = islandArena(Ability::Absorb);
    g.h.hp = 17;
    g.shots.push_back(pearl({42, 0}));
    g.shots.push_back(pearl({19, 0}));
    g.shots.push_back(pearl({34, 0}));
    g.shots.push_back(pearl({10, 0}));
    g.shots.back().returned = true;
    g.shots.push_back(pearl({6, 0}));
    g.shots.back().life = 1;
    g.tick({.dodge = true});
    CHECK(g.h.hp == 19 && g.shots.size() == 3 && g.shots.back().returned);
    CHECK(g.h.action == Action::Free && !g.h.riposte);
    g = islandArena(Ability::Absorb);
    g.h.hp = 20;
    g.tick({.dodge = true});
    wait(g, absorbTime - 2);
    g.shots.push_back(pearl({-38, 0}));
    g.tick({});
    CHECK(g.shots.empty() && g.h.hp == 22);
}
static void shellCatch() {
    CHECK(absorbTime == hz / 2);
    for (auto type : {Gull, Archae}) {
        auto g = islandArena(Ability::Absorb);
        g.h.hp = 20;
        auto &bird = g.pack.front();
        bird.type = type;
        g.windup(bird, Drop);
        wait(g, 24);
        g.tick({.dodge = true});
        CHECK(!bird.used && bird.shellHeight() > absorbHeight);
        int elapsed = 1;
        while (!bird.used && elapsed < absorbTime) {
            g.tick({});
            ++elapsed;
        }
        CHECK(elapsed > 36 && bird.used && bird.mode == Mode::Wind);
        CHECK(bird.shellHeight() > 0 && bird.shellHeight() <= absorbHeight);
        CHECK(g.h.hp == 22 && g.h.action == Action::Free);
        checkCatch(g, 2);
        wait(g, 43);
        CHECK(g.h.hp == 22 && bird.mode == Mode::Rest);
        g.windup(bird, Drop);
        CHECK(!bird.used);
        wait(g, bird.duration + 1);
        CHECK(g.h.hp == 22 - bird.damage(Drop));
    }
    auto impact = [](float distance) {
        auto g = islandArena(Ability::Absorb);
        g.h.hp = 20;
        Enemy &e = g.pack.front();
        e.type = Gull;
        g.windup(e, Drop);
        e.target = {distance, 0};
        e.state(Mode::Commit, patterns[Drop].active);
        return g;
    };
    float edge = patterns[Drop].length + body;
    auto g = impact(edge);
    g.tick({.dodge = true});
    CHECK(g.h.hp == 22 && g.pack[0].used);
    checkCatch(g, 2);
    g = impact(edge + 1);
    for (int i = 0; i < patterns[Drop].active; ++i) {
        g.tick({.dodge = !i});
        checkCatch(g, -1);
        int splashes = std::count_if(g.events.begin(), g.events.end(),
                                     [](auto &event) { return event.cue == Splash; });
        CHECK(splashes == (i == 0 ? 1 : 0));
    }
    CHECK(g.h.hp == 20);
    g = impact(3);
    g.shots.push_back(pearl({16, 0}));
    g.tick({.dodge = true});
    checkCatch(g, 2);
    CHECK(g.h.hp == 17 && g.pack.front().used);
    g = impact(12);
    g.shots.push_back(pearl({5, 0}));
    g.tick({.dodge = true});
    checkCatch(g, 2);
    CHECK(g.h.hp == 22 - g.pack[0].damage(Drop));
    g = impact(0);
    g.pack.front().move = Eruption;
    g.tick({.dodge = true});
    checkCatch(g, -1);
    CHECK(g.h.hp < 20);
}
static void parryForce() {
    for (int bonus : {0, 7, 16}) {
        auto thrust = islandArena(Ability::Parry, {76, 0});
        thrust.pack.front().hp = thrust.pack.front().maxHP = 500;
        thrust.pack.front().type = Reed;
        thrust.bonusDamage = bonus;
        thrust.knockbackBonus = bonus * 3;
        auto parry = thrust;
        thrust.strike(Thrust, charged);
        wait(thrust, thrust.h.blade.start); // Both impulses are measured on the contact tick.
        auto &a = thrust.pack.front(), &b = parry.pack.front();
        CHECK(500 - a.hp == 42 + bonus && a.kick.x > 0);
        parry.tick({.dodge = true});
        b.move = Shove;
        b.lock = b.face = {-1, 0};
        b.state(Mode::Commit, patterns[Shove].active);
        parry.tick({});
        CHECK(parry.h.hp == fullHP && b.mode == Mode::Down);
        CHECK(500 - b.hp == 3 * (500 - a.hp));
        CHECK(len(b.kick - a.kick * 2) < .001f);
        V p = a.p, q = b.p;
        wait(thrust, 30);
        wait(parry, 30);
        CHECK(len((b.p - q) - (a.p - p) * 2) < .001f);
    }
}
static void reactions() {
    auto g = islandArena(Ability::Absorb);
    g.h.hp = 24;
    g.shots.push_back(pearl(g.h.p));
    g.tick({.dodge = true});
    CHECK(g.h.hp == 26 && g.shots.empty() && g.h.cooldown(Ability::Absorb) == 840);
    g.shots.push_back(pearl(g.h.p));
    g.tick({.dodge = true});
    CHECK(g.h.hp == 21);
    g = islandArena(Ability::Absorb);
    g.shots.push_back(pearl(g.h.p));
    g.shots.push_back(pearl(g.h.p));
    g.tick({.dodge = true});
    CHECK(g.h.hp == 25);
    g = islandArena(Ability::Absorb);
    g.tick({.dodge = true});
    wait(g, absorbTime - 1);
    g.shots.push_back(pearl(g.h.p));
    g.tick({});
    CHECK(g.h.hp == 25);
    for (int t : {1, 2, 9, 11, 12, 20}) {
        g = islandArena(Ability::Parry, {82, 0});
        g.pack.front().hp = g.pack.front().maxHP = 200;
        if (t > 1)
            g.tick({.dodge = true});
        wait(g, t - 2);
        Enemy &e = g.pack.front();
        e.move = Bash;
        e.type = Ram;
        e.lock = e.face = {-1, 0};
        e.state(Mode::Commit, 67);
        e.p = e.prev = {74, 0};
        g.tick({.dodge = t == 1});
        if (t >= 2 && t <= 11) {
            CHECK(g.h.hp == 30 && e.hp == 74 && e.mode == Mode::Down && e.kick.x == 8);
            float x = e.p.x;
            wait(g, 3);
            CHECK(e.p.x > x);
        } else
            CHECK(g.h.hp == 23 && e.hp == 200);
    }
    g = islandArena(Ability::Parry, {-76, 0});
    g.tick({.dodge = true});
    auto &e = g.pack.front();
    e.move = Shove;
    e.lock = {1, 0};
    e.state(Mode::Commit, 14);
    g.tick({});
    CHECK(g.h.hp == 24);
}
static void bosses() {
    for (int i = 1; i <= 4; ++i) {
        Game g;
        g.start(988);
        g.enter(std::array{20, 60, 45, 25}[i - 1] - 1);
        g.island.pools.clear();
        auto &e = g.pack[0];
        g.tick({.skip = true});
        e.p = e.prev = {0, 0};
        e.face = e.lock = {-1, 0};
        g.h.p = {i == 2 || i == 4 ? -345.f : -142.f, 0};
        g.tick({});
        Move expected = std::array{Jaws, Quills, Stomp, Torrent}[i - 1];
        CHECK(e.mode == Mode::Wind && e.move == expected);
        wait(g, e.duration);
        CHECK(e.mode == Mode::Commit && g.h.hp == 30);
        g.h.hp = g.h.maxHP = 125;
        wait(g, e.duration);
        if (i == 2 || i == 4)
            CHECK(g.shots.size() == 7);
        else
            CHECK(g.h.hp == 125 - e.damage(expected));
        e.hp = e.maxHP / 2;
        g.tick({});
        CHECK(e.phase && e.mode == Mode::Shed);
    }
}
static void voyageTest() {
    int clears = 0, deepest = 0, losses = 0;
    for (unsigned seed : {0u, 15u, 24u, 43u, 44u, 66u, 83u, 54u, 76u, 98u}) {
        Game g;
        g.start(seed);
        for (int i = 0; i < hz * 1600 && g.stage != Stage::Lost && g.level <= 50; ++i) {
            if (g.stage == Stage::Choice)
                CHECK(g.choose(seed == 54 || seed == 83 ? (g.offer[1] == Edge || g.offer[1] == Mending ||
                                                           g.offer[1] == Heart || g.offer[1] == Ward)
                                                        : draft(g)));
            g.tick(voyage(g));
            CHECK(g.h.hp >= 0 && g.h.hp <= g.h.maxHP);
        }
        CHECK(g.level == 51 || (g.stage == Stage::Lost && g.h.hp == 0));
        deepest = std::max(deepest, g.level);
        clears += g.level - 1;
        losses += g.stage == Stage::Lost;
    }
    std::printf("%d total clears, deepest level %d, %d deaths in ten input-only hunts.\n", clears,
                deepest, losses);
    CHECK(clears >= 70 && deepest >= 15 && losses > 0);
}
static void rarity() {
    // Hold level and seed constant across biomes so only the destination can set the odds.
    constexpr std::array chances{10, 20, 30, 20, 10, 30, 30};
    for (int i = 0; i < biomeCount; ++i) {
        Game g;
        int count = 0;
        std::array<bool, 2> riptide{};
        CHECK(rewardsFor(Biome(i)).abilityPercent == chances[i]);
        for (unsigned seed = 0; seed < 10000; ++seed) {
            g.start(seed);
            g.loadIsland(10, Biome(i));
            g.rewards();
            count += g.abilityOffer != Ability::Empty;
            CHECK(g.offer[0] != None && g.offer[0] != g.offer[1]);
            CHECK((g.abilityOffer != Ability::Empty) == (g.offer[1] == None));
            for (int j : {0, 1})
                riptide[j] |= g.offer[j] == Knockback;
        }
        CHECK(riptide[0] && riptide[1]);
        CHECK(std::abs(count - chances[i] * 100) < 180);
        std::printf("%s ability offers on 10000 regular clears: %d\n", biomeNames[i], count);
    }
}
static void tierBuffs() {
    for (int i = 0; i < biomeCount; ++i) {
        const int t = std::array{0, 1, 2, 1, 0, 2, 2}[i];
        Game g;
        g.start(17);
        g.loadIsland(4, Biome(i));
        g.h.hp = 1;
        g.upgrade(Heal);
        CHECK(g.h.hp == 11 + 3 * t);
        g.upgrade(Heart);
        CHECK(g.h.hp == 16 + 5 * t && g.h.maxHP == fullHP + 3 + t);
        g.upgrade(Ward);
        CHECK(g.h.shield == 6 + 2 * t);
        g.upgrade(Fleet);
        g.upgrade(Reach);
        g.upgrade(Edge);
        g.upgrade(Mending);
        g.upgrade(Knockback);
        CHECK(g.speedBonus == 5 + 2 * t && g.extraReach == 8 + 2 * t);
        CHECK(g.bonusDamage == 2 + t && g.mend == 1 + t && g.knockbackBonus == 20 + 5 * t);
        // A boss still offers a buff from the biome just completed.
        g.start(17);
        g.loadIsland(4, Biome(i));
        g.rewards();
        auto gift = g.offer[0];
        CHECK(g.abilityOffer != Ability::Empty && g.buffAmount(gift) == cards[gift].amount[t]);
        CHECK(g.choose(0));
    }
    Game g;
    g.start(867);
    g.loadIsland(0, Biome::Jungle);
    for (int i = 0; i < 3; ++i)
        g.upgrade(Knockback);
    g.upgrade(Mending);
    g.upgrade(Fleet);
    g.loadIsland(1, Biome::Desert);
    CHECK(g.buffAmount(Knockback) == 25 && g.buffAmount(Mending) == 2);
    for (int i = 0; i < 12; ++i)
        for (Gift gift : {Edge, Reach, Fleet, Mending, Knockback})
            g.upgrade(gift);
    CHECK(g.knockbackBonus == 100 && g.bonusDamage == 24 && g.mend == 4);
    CHECK(g.speedBonus == 25 && g.extraReach == 48);
    for (int i = 0; i < 100; ++i) {
        g.loadIsland(11, Biome(i % biomeCount));
        g.rewards();
        CHECK(g.offer[0] == Heart || g.offer[0] == Ward);
        CHECK(g.offer[1] == None || g.offer[1] == Heart || g.offer[1] == Ward);
    }
    g.start(867);
    CHECK(!g.knockbackBonus && !g.bonusDamage && !g.speedBonus && !g.extraReach && !g.mend);
}
static void knockback() {
    auto compare = [](Ability ability) {
        auto plain = islandArena(ability, {80, 0});
        plain.pack.front().hp = plain.pack.front().maxHP = 250;
        auto boosted = plain;
        boosted.upgrade(Knockback);
        for (auto g : {&plain, &boosted}) {
            if (ability == Ability::Parry || ability == Ability::Block) {
                g->tick({.dodge = true});
                Enemy &e = g->pack.front();
                e.type = Ram;
                e.move = Bash;
                e.lock = e.face = {-1, 0};
                e.state(Mode::Commit, 67);
                e.p = e.prev = {74, 0};
                g->tick({});
            } else {
                g->tick(ability == Ability::Empty ? Input{.press = true, .release = true}
                                                 : Input{.dodge = true});
                for (int i = 0; i < 60 && !len(g->pack[0].kick); ++i)
                    g->tick({});
            }
        }
        auto &a = plain.pack.front();
        auto &b = boosted.pack.front();
        CHECK(a.hp == b.hp && len(a.kick) > 0);
        CHECK(len(b.kick - a.kick * 1.2f) < .001f);
        auto start = a.p;
        wait(plain, 3);
        wait(boosted, 3);
        CHECK(len(b.p - start) > len(a.p - start));
    };
    for (auto a : {Ability::Empty, Ability::Spin, Ability::Throw, Ability::Parry, Ability::Block})
        compare(a);
}
static void bossRewards() {
    using enum Ability;
    int count = 0;
    for (unsigned seed = 0; seed < 10000; ++seed) {
        Game g;
        g.start(seed);
        for (int level = 5; level <= 50; level += 5) {
            g.enter(level - 1);
            auto prior = g.lastOffer;
            g.rewards();
            CHECK(g.stage == Stage::Choice && g.offer[0] != None && g.offer[1] == None);
            auto offered = g.abilityOffer;
            CHECK(offered != Empty && offered != prior && !g.equipped(offered));
            ++count;
            auto before = g.slots;
            if ((seed + level) % 4 == 0) {
                CHECK(g.choose(0) && g.slots == before);
            } else {
                if (g.full())
                    CHECK(!g.choose(1) && g.slots == before);
                CHECK(g.choose(1, level % 3) && g.equipped(offered));
            }
        }
    }
    CHECK(count == 100000);
    std::printf("Guaranteed ability offers over 100000 boss levels: %d\n", count);
}
static void flight() {
    for (auto type : {Ptero, Gull}) {
        auto g = islandArena(Ability::Spin, {77, 0});
        Enemy &bird = g.pack[0];
        bird.type = type;
        bird.state(Mode::Wind, 200);
        bird.move = type == Ptero ? Dive : Drop;
        g.line.on = true;
        g.line.age = lineArm;
        g.line.base = {160, 0};
        g.line.previousEnd = {};
        g.contacts();
        CHECK(bird.airborne() && bird.grace == 0);
        g.trip();
        CHECK(bird.hp == 100);
        g.tick({.dodge = true});
        wait(g, 63);
        CHECK(bird.hp == 100 && bird.airborne());
        g.strike(Hook);
        wait(g, 50);
        CHECK(bird.hp == 100);
        g.strike(Thrust, charged);
        wait(g, 46);
        CHECK(bird.hp == 58);
        g.slots[2] = Ability::Throw;
        g.tick({.aim = {1, 0}, .line = true});
        wait(g, 12);
        CHECK(!g.spear.out && bird.hp == 18);
        bird.state(Mode::Rest, 100);
        CHECK(!bird.airborne());
        bird.p = bird.prev = {80, 0};
        g.strike(Spin);
        wait(g, 48);
        CHECK(g.stage == Stage::Finish && bird.mode == Mode::Dead && !bird.flash);
        wait(g, enemyFallTicks);
        CHECK(g.stage == Stage::Choice);
    }
}
static void wildlife() {
    constexpr std::array moves{Dive, Drop, Venom, Dart, Skull, Frost, Flame, Leap, Ambush, Claw, Pounce};
    for (int i = Ptero; i <= Raptor; ++i) {
        auto g = islandArena(Ability::Empty, {115, 0});
        auto &e = g.pack[0];
        e.type = Species(i);
        e.state(Mode::Approach);
        for (int t = 0; t < 160 && e.mode != Mode::Wind; ++t)
            g.tick({});
        CHECK(e.mode == Mode::Wind && e.move == moves[i - Ptero]);
        auto move = e.move;
        wait(g, e.duration);
        CHECK(e.mode == Mode::Commit && g.h.hp == 30);
        wait(g, e.duration);
        if (move == Venom || move == Frost)
            CHECK(g.shots.size() > 0 || g.h.hp < 30);
        else if (move != Dive)
            CHECK(g.h.hp < 30);
        g.tick({});
        CHECK(e.mode == Mode::Rest && !e.airborne());
    }
    auto g = islandArena(Ability::Empty, {210, 0});
    auto &e = g.pack[0];
    e.type = Ptero;
    g.windup(e, Dive);
    wait(g, e.duration + 30);
    CHECK(g.h.hp == 25);
}
static void bossCycle() {
    std::array<bool, int(Dinosaur::Count)> seen{};
    for (int level = 5; level <= 60; level += 5) {
        Game g;
        g.start(9);
        g.enter(level - 1);
        g.island.pools.clear();
        auto kind = g.island.boss;
        CHECK(!seen[int(kind)] && kind != Dinosaur::Breakwater);
        seen[int(kind)] = true;
        if (level == 20)
            CHECK(kind == Dinosaur::Rex && g.island.biome == Biome::Volcano);
        CHECK(biomeAt(level) != biomeAt(level + 1));
        g.tick({.skip = true});
        if (kind == Dinosaur::Pack) {
            CHECK(g.pack.size() == 3);
            for (int j = 0; j < 210; ++j) {
                int active = 0;
                for (auto &e : g.pack)
                    active += e.mode == Mode::Wind || e.mode == Mode::Commit;
                CHECK(active <= 1);
                g.tick({});
            }
            for (int j = 0; j < 3; ++j) {
                g.hurt(g.pack[j], 999, {1, 0});
                g.tick({});
                CHECK(g.stage == (j == 2 ? Stage::Finish : Stage::Fight));
            }
            continue;
        }
        auto &e = g.pack[0];
        e.p = e.prev = {};
        e.face = e.lock = {-1, 0};
        g.h.p = {-135, 0};
        if (kind == Dinosaur::Yuty || kind == Dinosaur::Stego || kind == Dinosaur::Spino)
            g.h.p = {-350, 0};
        if (kind == Dinosaur::Anky)
            g.h.p = {-184, 0};
        if (kind == Dinosaur::Quetzal)
            e.age = 28;
        g.tick({});
        CHECK(e.mode == Mode::Wind);
        auto move = std::array{Gore,   Pounce,   Hammer, Jaws,     Torrent, Gore,
                               Quills, HookClaw, Stomp,  Blizzard, Rush,    Quills}[level / 5 - 1];
        CHECK(e.move == move);
        if (kind == Dinosaur::Carno)
            g.windup(e, Eruption);
        wait(g, e.duration);
        wait(g, e.duration);
        CHECK(g.h.hp < 30 || !g.shots.empty());
    }
    CHECK(bossAt(75) == bossAt(5));
}

static void forks() {
    bool offered[biomeCount]{};
    for (unsigned seed = 1; seed <= 120; ++seed) {
        Game g;
        g.start(seed);
        g.enter(4);
        g.rewards();
        CHECK(g.choose(0) && g.atFork());
        std::array<unsigned, 3> layouts{};
        int distinct = 0;
        for (int lane = 0; lane < 3; ++lane) {
            Biome dest = g.paths[lane];
            CHECK(dest != Biome::Beach && dest != Biome::Count && dest != Biome::Cloud);
            offered[int(dest)] = true;
            if (std::count(g.paths.begin(), g.paths.end(), dest) == 1)
                ++distinct;
            auto run = g;
            run.h.p = {0, pathY(lane, 330)};
            for (int t = 0; t < 400 && run.level == 5; ++t)
                run.tick({.move = {1, 0}});
            CHECK(run.level == 6 && run.island.biome == dest && run.stage == Stage::Fight);
            layouts[lane] = run.island.terrain;
            while (run.level < 10) {
                run.rewards();
                CHECK(run.choose(0));
                run.h.p = {width + bridge, 0};
                run.tick({});
                CHECK(run.island.biome == dest);
            }
            CHECK(run.island.boss == routeBosses[int(dest)]);
            for (auto option : run.paths)
                CHECK(option != dest && option != Biome::Beach);
        }
        CHECK(distinct == 3 && layouts[0] != layouts[1] && layouts[0] != layouts[2] &&
              layouts[1] != layouts[2]);
        auto routes = g.paths;
        g.start(seed);
        g.enter(4);
        CHECK(g.paths == routes);
    }
    for (int i = 1; i < int(Biome::Cloud); ++i)
        CHECK(offered[i]);
    for (float start : {-430.f, -235.f, 0.f, 180.f}) {
        for (int sign : {-1, 1}) {
            Game run;
            run.start(44);
            run.enter(4);
            run.rewards();
            CHECK(run.choose(0));
            run.h.p = {start, 0};
            auto dest = run.paths[1 + sign];
            for (int i = 0; i < 1050 && run.level == 5; ++i)
                run.tick({.move = {1, float(sign)}});
            CHECK(run.level == 6 && run.island.biome == dest);
        }
    }
    Game g;
    g.start(44);
    g.enter(4);
    g.rewards();
    g.choose(0);
    g.h.p = {292, 190};
    for (int i = 0; i < 56; ++i)
        g.tick({.move = {1, 0}});
    CHECK(g.lane == 2);
    for (int i = 0; i < 70; ++i)
        g.tick({.move = {-1, 0}});
    CHECK(g.lane == -1 && g.level == 5);
}
static void hazards() {
    auto arenaWith = [](Biome b) {
        Game g = islandArena(Ability::Jump, {0, 60});
        g.island.biome = b;
        g.island.pools = {{{0, 0}, 100}};
        return g;
    };
    for (auto biome : {Biome::Jungle, Biome::Beach, Biome::Swamp, Biome::Volcano}) {
        auto g = arenaWith(biome);
        for (int i = 0; i < 14; ++i)
            g.tick({.move = {1, 0}});
        float speed = biome == Biome::Jungle ? mudSpeed : biome == Biome::Volcano ? 1 : 1.22f;
        CHECK(std::abs(g.h.vel.x - speed * runSpeed) < .1f);
    }
    auto mud = arenaWith(Biome::Jungle);
    Enemy &e = mud.pack[0];
    e.move = Bash;
    e.state(Mode::Commit, 48);
    e.lock = {1, 0};
    auto dry = mud;
    dry.island.pools.clear();
    dry.tick({});
    mud.tick({});
    CHECK(std::abs(e.p.x - dry.pack[0].p.x * mudSpeed) < .01f);
    auto ice = arenaWith(Biome::Tundra);
    ice.h.vel = {runSpeed, 0};
    wait(ice, 12);
    CHECK(ice.h.vel.x > runSpeed * .8f);
    ice.island.pools.clear();
    wait(ice, 6);
    CHECK(len(ice.h.vel) < .1f);
    auto bird = arenaWith(Biome::Jungle);
    auto &wing = bird.pack[0];
    wing.type = Ptero;
    wing.state(Mode::Approach);
    auto flyingDry = bird;
    flyingDry.island.pools.clear();
    bird.tick({});
    flyingDry.tick({});
    CHECK(wing.p == flyingDry.pack[0].p);
    auto steam = arenaWith(Biome::Volcano);
    auto &stalker = steam.pack[0];
    stalker.p = {-240, 0};
    steam.h.p = {-126, 0};
    steam.tick({});
    CHECK(!stalker.obscured);
    steam.h.p = {0, 42};
    steam.tick({});
    CHECK(stalker.obscured && (steam.prey(stalker) == V{-126, 0}));
    steam.windup(stalker, Bite);
    CHECK(stalker.target == stalker.lastSeen);
    stalker.state(Mode::Down, 1800);
    wait(steam, 210);
    CHECK(stalker.obscured && (stalker.lastSeen == V{-126, 0}));
    steam.h.p = {174, 0};
    steam.tick({});
    CHECK(stalker.obscured);
    steam.h.p = {-137, -53};
    steam.tick({});
    CHECK(!stalker.obscured && stalker.lastSeen == steam.h.p);
}
static void jumpDive() {
    // A short reproducible route to both new abilities using normal input and drafts.
    Game run;
    run.start(1988);
    for (int t = 0; t < hz * 120 && run.level <= 3 && run.h.hp > 0; ++t) {
        if (run.stage == Stage::Choice)
            CHECK(run.choose(1));
        run.tick(voyage(run));
    }
    CHECK(run.level == 4 && run.slots[0] == Ability::Jump && run.slots[1] == Ability::Block);
    for (auto move : {Stomp, Eruption, Bash, Gore, Bite, Flame}) {
        auto g = islandArena(Ability::Jump, {40, 0});
        auto &e = g.pack[0];
        e.move = move;
        e.lock = {-1, 0};
        e.state(Mode::Commit, 48);
        e.age = 14;
        auto grounded = g;
        grounded.tick({});
        CHECK(grounded.h.hp < fullHP);
        g.tick({.dodge = true});
        CHECK(g.h.airborne() && g.h.hp == fullHP);
    }
    auto g = islandArena(Ability::Jump, {135, 0});
    g.slots[1] = Ability::Block;
    g.swapSlots(0, 2);
    g.tick({.line = true});
    wait(g, jumpTime / 2 - 1);
    CHECK(g.h.height() > 85 && g.h.cooldown(Ability::Jump) > 0);
    g.tick({.aim = {1, 0}, .line = true, .aimDistance = 90});
    CHECK(g.h.action == Action::Diving);
    wait(g, diveTime - 2);
    CHECK(g.h.airborne() && g.pack[0].hp == 100);
    g.tick({});
    CHECK(!g.h.airborne() && g.pack[0].hp == 100 - diveDamage && std::abs(g.h.p.x - 90) < .01f);
    wait(g, 18);
    g.tick({.line = true});
    CHECK(g.h.action == Action::Free && g.pack[0].hp == 100 - diveDamage);
    g = islandArena(Ability::Jump);
    g.tick({.dodge = true});
    wait(g, jumpTime);
    CHECK(g.h.action == Action::Free && g.h.height() == 0);
    g = islandArena(Ability::Jump, {34, 0});
    auto &flyer = g.pack[0];
    flyer.type = Ptero;
    flyer.move = Dive;
    flyer.lock = {-1, 0};
    flyer.state(Mode::Commit, 38);
    flyer.age = 10;
    g.tick({.dodge = true});
    CHECK(g.h.hp < fullHP);
    g = islandArena(Ability::Jump);
    g.shots.push_back(pearl({}));
    g.tick({.dodge = true});
    CHECK(g.h.hp < fullHP);
}
static void spearBlock() {
    for (auto move : {Bash, Skull, Rush}) {
        auto g = islandArena(Ability::Block, {47, 0});
        g.tick({.dodge = true});
        wait(g, blockTime - 2);
        auto &e = g.pack[0];
        e.move = move;
        e.lock = {-1, 0};
        e.state(Mode::Commit, 60);
        g.shots.push_back(pearl({}));
        g.tick({});
        CHECK(e.mode == Mode::Down && !e.charging() && e.open && g.h.hp == fullHP && g.shots.empty());
        CHECK(g.h.cooldown(Ability::Block) > 4 * hz && !g.h.riposte && e.hp == 100);
        g.shots.push_back(pearl({}));
        g.tick({.dodge = true});
        CHECK(g.h.hp < fullHP);
    }
    auto g = islandArena(Ability::Block, {63, 0});
    auto &e = g.pack[0];
    e.move = Stomp;
    e.state(Mode::Commit, 20);
    g.tick({.dodge = true});
    CHECK(g.h.hp == fullHP && e.used && g.h.action == Action::Blocking);
}

static void geyserSight() {
    Game g = islandArena(Ability::Empty, {-245, 0});
    g.island.biome = Biome::Volcano;
    g.island.pools = {{{0, 0}, 76}};
    g.pack.push_back(g.pack[0]);
    auto &west = g.pack[0], &east = g.pack[1];
    east.p = {245, 0};
    g.h.p = {0, 208};
    g.tick({});
    CHECK(!west.obscured && !east.obscured);
    V visible = g.h.p;
    g.h.p = {154, 0};
    g.tick({});
    CHECK(west.obscured && !east.obscured);
    CHECK(west.lastSeen == visible && east.lastSeen == g.h.p);
    west.state(Mode::Approach);
    g.h.p = {23, 35};
    float distance = len(west.p - visible);
    g.tick({});
    CHECK(west.obscured && east.obscured && len(west.p - visible) < distance);
    CHECK(west.lastSeen == visible && (east.lastSeen == V{154, 0}));
    g.windup(west, Spit);
    g.h.p = {-42, 14};
    g.tick({});
    CHECK(west.target == visible && dot(west.lock, unit(visible - west.p)) > .999f);
    wait(g, west.duration);
    CHECK(!g.shots.empty() && dot(unit(g.shots.back().v), unit(visible - west.p)) > .999f);
    g.h.p = {-153, -74};
    g.tick({});
    CHECK(!west.obscured && west.lastSeen == g.h.p);
    g.island.biome = Biome::Beach;
    CHECK(!g.blocked({-120, 0}, {120, 0}));
    g.island.biome = Biome::Volcano;
    g.pack.clear();
    g.h.p = {320, 0};
    g.spawn(Sail, {-310, 0}, 2);
    auto &scout = g.pack.front();
    CHECK(scout.seeking);
    for (int t = 0; t < 600 && scout.seeking; ++t) {
        g.tick({});
        CHECK(!scout.seeking || scout.mode != Mode::Wind);
    }
    CHECK(!scout.seeking && scout.lastSeen == g.h.p);
}
static void momentum() {
    for (V heading : {V{1, 0}, V{0, -1}, unit({-3, 4})}) {
        Game g = islandArena(Ability::Dash, {350, 0});
        g.island.biome = Biome::Tundra;
        g.island.pools = {{{0, 0}, 90}};
        g.h.p = heading * (-91);
        g.h.vel = heading * runSpeed;
        g.tick({.move = heading});
        CHECK(g.h.glide.active());
        int t = 0;
        while (g.inPool() && ++t < 100) {
            V old = g.h.p;
            g.tick({.move = t % 3 == 0 ? V{} : -heading, .aim = perp(heading), .dodge = t == 10});
            CHECK(len(g.h.p - old - heading * (step * runSpeed)) < .001f);
            CHECK(len(g.h.vel - heading * runSpeed) < .01f);
        }
        CHECK(t > 65 && t < 85 && !g.h.glide.active() && dot(g.h.p, heading) >= 90);
        g.tick({.move = -heading});
        CHECK(len(g.h.vel) < runSpeed);
    }
    for (auto type : {Reed, Raptor, King}) {
        auto g = islandArena(Ability::Empty, {-101, 0});
        g.h.p = {360, 0};
        g.island.biome = Biome::Tundra;
        g.island.pools = {{{0, 0}, 100}};
        auto &d = g.pack[0];
        d.type = type;
        d.kind = type == King ? Dinosaur::Anky : Dinosaur::Breakwater;
        d.face = d.lock = {1, 0};
        d.state(Mode::Commit, patterns[Rush].active);
        d.move = Rush;
        g.tick({});
        V change = d.p - d.prev;
        CHECK(d.glide.active() && change.x > 0);
        d.state(Mode::Down, 220);
        d.kick = {-11, 5};
        int i = 0;
        while (g.inPool(d.p) && ++i < 90) {
            g.tick({});
            CHECK(len(d.p - d.prev - change) < .001f);
        }
        CHECK(d.p.x >= 100 && !d.glide.active());
    }
    auto g = islandArena(Ability::Jump);
    g.island.biome = Biome::Tundra;
    g.island.pools = {{{0, 0}, 100}};
    g.h.vel = {300, 0};
    g.tick({});
    g.tick({.move = {0, 1}, .dodge = true});
    CHECK(g.h.airborne() && !g.h.glide.active() && g.h.vel.y > 0);
}
static void difficultyCurve() {
    auto a = difficulty(1);
    CHECK(a.health == 1 && a.damage == 1 && a.speed == 1);
    // On doubling the level, n log2(n) increases by 2n over twice the previous growth.
    for (int n : {2, 5, 10, 20, 40}) {
        auto b = difficulty(n), c = difficulty(2 * n);
        CHECK(std::abs(c.health - 1 - 2 * (b.health - 1) - .0042f * n) < .0001f);
        CHECK(std::abs(c.damage - 1 - 2 * (b.damage - 1) - .0033f * n) < .0001f);
        CHECK(std::abs(c.speed - 1 - 2 * (b.speed - 1) - .00192f * n) < .0001f);
    }
    CHECK(difficulty(20).health < 1.19f && difficulty(20).damage < 1.15f);
    CHECK(difficulty(1001).speed == 1.60f && difficulty(1001).health == difficulty(100000).health);
    Game g;
    g.start(720);
    for (int level = 5; level <= 50; level += 5) {
        g.enter(level - 1);
        for (auto &e : g.pack) {
            auto q = difficulty(level);
            CHECK(e.pace > q.speed && e.force > q.damage && e.windTime(Bite) < patterns[Bite].wind);
            CHECK(e.hp > int((e.type == King ? 320 : 102) * q.health));
        }
    }
    g.enter(20);
    g.pack.clear();
    g.spawn(Pipe, {120, 0});
    auto &e = g.pack.front();
    CHECK(e.hp > species[Pipe].hp && e.pace > 1 && e.damage(Spit) > patterns[Spit].power);
    e.state(Mode::Commit, 1);
    e.move = Spit;
    e.lock = {-1, 0};
    g.tick({});
    CHECK(g.shots.size() == 1 && g.shots.front().power == e.damage(Spit));
    CHECK(len(g.shots.front().v) > patterns[Spit].length);
    CHECK(diveRadius == 54);
    auto impact = islandArena(Ability::Jump, {76, 0});
    impact.h.action = Action::Diving;
    impact.h.age = diveTime - 1;
    impact.tick({});
    CHECK(impact.pack.front().hp == 100);
}
static void reinforcements() {
    for (auto kind : routeBosses) {
        bool seen = false;
        for (unsigned seed = 0; seed < 100 && !seen; ++seed) {
            Game g;
            g.start(seed);
            g.enter(4);
            g.island.boss = kind;
            CHECK(!g.eligible(kind));
            g.pack.clear();
            g.advance();
            CHECK(g.stage == Stage::Finish && g.defeated[int(kind)] == 5);
            g.enter(8);
            CHECK(!g.eligible(kind));
            for (auto &e : g.pack)
                CHECK(!e.returning);
            g.enter(9);
            CHECK(g.eligible(kind) && g.room == 3);
            g.enter(10);
            CHECK(g.room != 3);
            int returning = 0;
            for (auto &e : g.pack) {
                if (!e.returning)
                    continue;
                ++returning;
                CHECK(e.kind == kind && !e.arriving() &&
                      e.type == (kind == Dinosaur::Pack      ? Raptor
                                 : kind == Dinosaur::Quetzal ? Quetz
                                                             : King));
                CHECK(e.hp < species[e.type].hp * difficulty(11).health);
            }
            if (returning) {
                CHECK(returning == (kind == Dinosaur::Pack ? 2 : 1));
                seen = true;
            }
            g.start(seed);
            CHECK(!g.eligible(kind) && g.defeated[int(kind)] == 0);
        }
        CHECK(seen);
    }
    for (int i = 0; i < 5; ++i) {
        Game g;
        g.start(45);
        g.loadIsland(5, Biome(i));
        CHECK(g.pack[0].type == hunters[i]);
        auto &e = g.pack[0];
        g.pack.resize(1);
        e.p = {0, 0};
        g.h.p = {121, 0};
        g.island.pools.clear();
        e.state(Mode::Approach);
        e.age = 26;
        g.tick({});
        CHECK(e.mode == Mode::Wind);
        CHECK((e.move == std::array{HookClaw, Pounce, Hammer, Jaws, HookClaw}[i]));
    }
}
