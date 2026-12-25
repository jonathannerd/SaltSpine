// Exercise the time boundaries at the same 120 Hz used by the playable build.
static void ventCycle() {
    Game g = islandArena(Ability::Empty);
    g.loadIsland(15, Biome::Volcano);
    g.pack.resize(1);
    g.pack[0].state(Mode::Down, 99999);
    CHECK(g.steaming() && !g.warningVents() && g.ventTick == 0);
    auto before = g.island.pools;
    CHECK(!before.empty() && before.size() <= 2);
    wait(g, 4 * hz - 1);
    CHECK(g.steaming() && g.blocked(before.front().p, g.h.p));
    g.paused = true;
    wait(g, 300);
    CHECK(g.ventTick == 4 * hz - 1);
    g.paused = false;
    g.tick({});
    CHECK(!g.steaming() && !g.warningVents() && g.island.pools.empty());
    CHECK(!g.blocked(before.front().p, g.h.p));
    CHECK(g.ventRest >= 180 && g.ventRest <= 480);
    const int delay = g.ventRest;
    g.paused = true;
    wait(g, 100);
    CHECK(g.ventRest == delay && g.ventTick == geyserBurst);
    g.paused = false;
    wait(g, delay - 1);
    CHECK(g.island.pools.empty());
    g.tick({});
    auto marked = g.island.pools;
    CHECK(g.warningVents() && !marked.empty() && marked.size() <= 2);
    for (auto p : marked)
        CHECK(!g.blocked(p.p, g.h.p) && !g.inPool(p.p));
    wait(g, hz - 1);
    CHECK(g.warningVents() && !g.steaming());
    g.tick({});
    CHECK(g.steaming() && g.ventTick == 0 && g.ventRound == 1);
    for (auto p : marked)
        CHECK(g.blocked(p.p, g.h.p) && g.inPool(p.p));
    g.loadIsland(16, Biome::Volcano);
    CHECK(g.ventTick == 0 && g.ventRound == 0 && !g.ventRest);
    // Verify opening and later rolls separately on ordinary and boss islands.
    for (bool boss : {false, true}) {
        int cap = boss ? 3 : 2;
        std::array<int, 4> opening{}, after{};
        std::array<int, 301> delays{};
        int total = 0;
        for (unsigned seed = 0; seed < 500; seed++) {
            g.start(seed);
            g.loadIsland(boss ? 19 : 15, Biome::Volcano);
            if (boss)
                CHECK(!g.inPool(g.pack.front().p));
            auto unchanged = g.random;
            auto old = g.island.pools;
            CHECK(old.size() >= 1 && int(old.size()) <= cap);
            ++opening[old.size()];
            int firstDelay = 0;
            bool changed = false;
            for (int cycle = 0; cycle < 12; ++cycle) {
                g.ventTick = geyserBurst - 1;
                Game replay = g;
                g.cycleVents();
                replay.cycleVents();
                CHECK(g.island.pools.empty() && !g.warningVents());
                CHECK(g.ventRest == replay.ventRest && g.ventRest >= 180 && g.ventRest <= 480);
                if (cycle == 0)
                    firstDelay = g.ventRest;
                changed |= g.ventRest != firstDelay;
                ++delays[g.ventRest - 180];
                total += g.ventRest;
                for (int t = 1; t < g.ventRest; ++t) {
                    g.cycleVents();
                    CHECK(!g.warningVents() && !g.steaming() && g.island.pools.empty());
                }
                g.cycleVents();
                const auto &next = g.island.pools;
                CHECK(next.size() >= 1 && int(next.size()) <= cap);
                ++after[next.size()];
                for (auto &p : next) {
                    CHECK(boundary(p.p, p.r + 18) < 1);
                    for (auto &q : old)
                        CHECK(len(p.p - q.p) > p.r + q.r);
                    for (auto &q : next)
                        if (&p != &q)
                            CHECK(len(p.p - q.p) > p.r + q.r);
                }
                for (int t = 1; t < hz; ++t) {
                    CHECK(g.warningVents() && !g.steaming());
                    g.cycleVents();
                }
                CHECK(g.warningVents());
                g.cycleVents();
                CHECK(g.steaming() && unchanged == g.random);
                old = next;
            }
            CHECK(changed);
        }
        CHECK(std::all_of(delays.begin(), delays.end(), [](int count) { return count > 0; }));
        CHECK(std::abs(total / 6000.f - 330.f) < 5.f);
        std::printf("%s avg clear interval %.3f seconds over 6000 cycles\n",
                    boss ? "Boss" : "Regular", total / (6000.f * hz));
        for (int n = 1; n <= cap; ++n) {
            CHECK(std::abs(opening[n] - 500.f / cap) < 50);
            CHECK(std::abs(after[n] - 6000.f / cap) < 350);
        }
    }
}

static void smokeSearch() {
    for (Species type : {Compy, Sail, Guan, Allo, Pipe}) {
        auto g = islandArena(Ability::Empty, {-95, 0});
        g.island.biome = Biome::Volcano;
        auto &e = g.pack[0];
        e.type = type;
        g.h.p = {55, 0};
        g.tick({});
        V sight = e.lastSeen;
        e.state(Mode::Approach);
        g.island.pools = {{{0, 0}, 76}};
        g.h.inv = 500;
        g.h.p = {-35, -16};
        int attempts = 0;
        for (int tick = 0; tick < geyserBurst - 10; ++tick) {
            g.tick({});
            CHECK(e.lastSeen == sight && e.obscured);
            if (e.mode == Mode::Wind && !e.age)
                ++attempts;
        }
        CHECK(attempts <= 1);
        wait(g, 10);
        CHECK(!e.obscured && !e.seeking && e.lastSeen == g.h.p);
        g.ventTick = 0;
        e.p = e.prev = {};
        e.state(Mode::Approach);
        g.h.p = {335, 112};
        g.island.pools = {{{0, 0}, 84}};
        for (int t = 0; t < 120 && g.inPool(e.p); ++t) {
            g.tick({});
            CHECK(e.mode != Mode::Wind && e.mode != Mode::Commit);
        }
        CHECK(!g.inPool(e.p));
    }
}
static void cloudRouting() {
    for (Species type : {Troodon, Guan, Raptor, King, Pachy, Utah}) {
        for (int seed = 0; seed < 40; ++seed) {
            Game g;
            g.start(seed);
            g.loadIsland(11, Biome::Cloud);
            if (!seed)
                g.island.pools = {{{0, 0}, 85}};
            g.pack.clear();
            g.h.p = g.h.prev = {-400, 0};
            g.h.inv = 1500;
            g.spawn(type, {390, 0}, 1,
                    type == King     ? Dinosaur::Rex
                    : type == Raptor ? Dinosaur::Pack
                                     : Dinosaur::Breakwater);
            auto &e = g.pack.front();
            bool committed = false;
            for (int t = 0; t < 1200; ++t) {
                g.tick({});
                CHECK(!e.ground.fall);
                committed |= e.mode == Mode::Commit;
            }
            CHECK(committed);
        }
    }
    auto g = islandArena(Ability::Empty, {-90, 0});
    g.island.biome = Biome::Cloud;
    g.island.pools = {{{0, 0}, 74}};
    g.h.p = {302, 0};
    g.h.inv = 1500;
    auto &e = g.pack.front();
    e.type = Troodon;
    g.tick({});
    g.hurt(e, 1, {1, 0}, true);
    wait(g, 12);
    CHECK(e.ground.fall && e.lastGap == 0);
    wait(g, fallTicks);
    CHECK(!g.inPool(e.p) && !e.ground.fall);
    int hp = e.hp;
    wait(g, 920);
    CHECK(e.hp == hp && e.lastGap == 0 && e.attack > 0);
    // A committed line still points where telegraphed. Brake instead of diving off the edge.
    e.p = {-158, 0};
    e.state(Mode::Commit, patterns[Rush].active);
    e.move = Rush;
    e.lock = {1, 0};
    wait(g, 14);
    CHECK(e.mode == Mode::Rest && !g.inPool(e.p) && !e.ground.fall && e.p.x < -74);
}
static void bridgeHistory() {
    int favored[3]{};
    constexpr int trials = 10000;
    for (int seed = 0; seed < trials; ++seed) {
        Game g;
        g.start(seed);
        g.enter(4);
        for (int lane = 0; lane < 3; lane++)
            favored[lane] += favoredRoute(g.paths[lane]);
    }
    for (auto count : favored)
        CHECK(count > trials * .58 && count < trials * .62);
    // Exercise all combinations of fresh options, including zero, one and two.
    for (int mask = 0; mask < 64; ++mask) {
        Game g;
        g.start(mask + 431);
        g.enter(4);
        int fresh = 0;
        for (int i = 1; i < int(Biome::Cloud); ++i) {
            g.toured[i] = (mask & (1 << i)) != 0;
            fresh += !g.toured[i];
        }
        g.rollPaths();
        int offered = 0;
        for (auto choice : g.paths) {
            CHECK(choice != Biome::Beach && choice != Biome::Cloud);
            CHECK(std::count(g.paths.begin(), g.paths.end(), choice) == 1);
            offered += !g.toured[int(choice)];
        }
        CHECK(offered == std::min(fresh, 3));
    }
    for (unsigned seed = 0; seed < 75; ++seed) {
        Game g;
        g.start(seed);
        std::array<bool, biomeCount> done{};
        int rounds = 0;
        for (int visit = 0; visit < 36; ++visit) {
            g.loadIsland(g.level + 3, g.island.biome);
            auto current = g.island.biome;
            done[int(current)] = true;
            g.rewards();
            CHECK(g.choose(0));
            int pick = -1, fresh = 0, seen = 0;
            for (int i = 0; i < int(Biome::Cloud); ++i)
                fresh += !done[i] && Biome(i) != g.previous;
            for (int i = 0; i < 3; ++i) {
                auto b = g.paths[i];
                if (current == Biome::Desert) {
                    CHECK(b == Biome::Cloud);
                    continue;
                }
                CHECK(b != current && b != g.previous && b != Biome::Cloud);
                CHECK(std::count(g.paths.begin(), g.paths.end(), b) == 1);
                if (!done[int(b)]) {
                    pick = i;
                    ++seen;
                }
            }
            if (current != Biome::Desert)
                CHECK(seen == std::min(3, fresh));
            if (std::all_of(done.begin(), done.begin() + int(Biome::Cloud),
                            [](bool val) { return val; })) {
                done.fill(false);
                ++rounds;
            }
            g.lane = pick == -1 ? 1 : pick;
            g.crossBridge();
            CHECK(g.toured == done);
        }
        CHECK(rounds >= 4);
        g.start(seed);
        for (bool b : g.toured)
            CHECK(!b);
    }
}

// Follow every route to its reward tier. Also verify the underlying boss rotation.
static void routePreviews() {
    std::array<bool, int(Dinosaur::Count)> seen{};
    Game run;
    run.start(343);
    for (int visit = 0; visit < 42; ++visit) {
        run.loadIsland(run.level + 3, run.island.biome);
        run.rewards();
        CHECK(run.choose(0));
        CHECK(run.atFork());
        for (int lane = 0; lane < 3; ++lane) {
            const auto destination = run.paths[lane];
            const auto boss = run.nextBoss(destination);
            const auto tier = tierFor(destination);
            Game branch = run;
            branch.lane = lane;
            branch.crossBridge();
            CHECK(branch.island.biome == destination);
            for (Gift gift : {Heart, Ward})
                CHECK(branch.buffAmount(gift) == cards[gift].amount[int(tier)]);
            for (int j = 0; j < 4; ++j) {
                branch.rewards();
                CHECK(branch.choose(0));
                branch.crossBridge();
            }
            CHECK(branch.level == run.level + 5 && branch.island.biome == destination);
            CHECK(branch.room == 3 && branch.island.boss == boss && branch.pack.front().kind == boss);
            seen[int(boss)] = true;
        }
        run.lane = 0;
        for (int i = 1; i < 3; ++i)
            if (run.visits[int(run.paths[i])] < run.visits[int(run.paths[run.lane])])
                run.lane = i;
        run.crossBridge();
    }
    for (int i = 1; i < int(Dinosaur::Count); ++i)
        CHECK(seen[i]);
}
