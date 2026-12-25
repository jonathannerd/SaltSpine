// Keep the hazard fixtures on a single deterministic tile.
static void quicksand() {
    auto g = islandArena(Ability::Jump, {63, 0});
    g.island.biome = Biome::Desert;
    g.island.pools = {{{0, 0}, 99}};
    g.h.p = {-65, 0};
    g.tick({});
    CHECK(std::abs(g.h.p.x + 65 - sandPull * step) < .001f);
    CHECK(std::abs(g.pack.front().p.x - 63 + sandPull * step) < .001f);
    for (int i = 0; i < 65; ++i)
        g.tick({.move = {-1, 0}});
    CHECK(!g.inPool() && g.h.hp == fullHP);
    g.h.p = {-50, 0};
    g.h.vel = {};
    g.tick({.dodge = true});
    CHECK(g.h.airborne() && g.h.p.x == -50);
    auto &d = g.pack.front();
    d.p = {30, 0};
    d.type = Ptero;
    g.tick({});
    CHECK(d.p.x == 30);
    d.type = Reed;
    d.state(Mode::Approach);
    g.h.p = {360, 0};
    for (int i = 0; i < 90; ++i)
        g.tick({});
    CHECK(!g.inPool(d.p));
}
static void skyGaps() {
    auto g = islandArena(Ability::Jump, {132, 0});
    g.island.biome = Biome::Cloud;
    g.island.pools = {{{0, 0}, 64}};
    g.h.p = {-131, 0};
    auto &e = g.pack.front();
    g.tick({});
    CHECK(e.ground.safe == e.p);
    e.p = {30, 0};
    g.tick({});
    CHECK(e.ground.fall && e.hp == 100 - pitDamage);
    for (int i = 0; i < fallTicks; ++i)
        g.tick({.move = {1, 0}});
    CHECK(!e.ground.fall && !g.inPool(e.p) && e.p.x == 132);
    CHECK(g.h.ground.fall && g.h.hp == fullHP - pitDamage);
    V safe = g.h.ground.safe;
    CHECK(safe.x < -64 && safe.x > -80);
    int remaining = g.h.ground.fall;
    for (int i = 0; i < remaining; ++i)
        g.tick({.press = true, .dodge = true});
    CHECK(!g.inPool() && g.h.p == safe && g.h.prev == safe && g.h.inv);
    CHECK(g.h.action == Action::Free && g.h.swings == 0 && g.h.hp == 25);
    e.state(Mode::Down, 500);
    g.h.ground.grace = 0;
    for (int i = 0; i < jumpTime + 2; ++i)
        g.tick({.move = {1, 0}, .dodge = i == 0});
    CHECK(g.h.hp == 25 && g.h.p.x > 64 && !g.h.airborne());
    g.h.hp = pitDamage;
    g.h.p = {-5, 0};
    g.tick({});
    CHECK(g.pitLoss && g.h.hp == 0 && g.stage == Stage::Fall);
    for (Species type : {Gull, Ptero, Archae, Rhampho, Quetz}) {
        auto sky = islandArena(Ability::Empty, {0, 0});
        sky.island.biome = Biome::Cloud;
        sky.island.pools = {{{0, 0}, 81}};
        sky.h.p = {-372, 0};
        auto &bird = sky.pack.front();
        bird.type = type;
        bird.state(Mode::Rest, 45);
        for (int i = 0; i < 390; ++i) {
            sky.tick({});
            CHECK(!bird.ground.fall && bird.hp == 100);
            if (bird.clearingGap)
                CHECK(bird.airborne() && len(bird.p - bird.prev) > 1);
            else if (bird.mode != Mode::Commit || bird.move != Dive)
                CHECK(!sky.inPool(bird.p));
        }
    }
}
static void pyramid() {
    for (int lane = 0; lane < 3; ++lane) {
        Game g;
        g.start(171 + lane);
        g.loadIsland(9, Biome::Desert);
        CHECK(g.pack.front().kind == Dinosaur::Styraco && g.pack.front().type == King);
        g.tick({.skip = true});
        g.hurt(g.pack.front(), 99999, {}, false, true);
        g.tick({});
        wait(g, bossFallTicks);
        CHECK(g.choose(0) && g.climbing() && !g.equipped(Ability::Jump));
        float height = 0;
        for (int i = 0; i < 1200 && g.level == 10; ++i) {
            if (g.h.p.x <= pyramidBase)
                CHECK(g.pathLift() == 0);
            CHECK(g.pathLift() >= height && g.pathLift() <= height + ledgeRise);
            height = std::max(height, g.pathLift());
            g.tick({.move = {1, 0}});
        }
        CHECK(height > 405 && g.level == 11 && g.island.biome == Biome::Cloud);
        while (g.level < 15) {
            CHECK(g.island.biome == Biome::Cloud);
            for (auto &e : g.pack)
                CHECK(!g.inPool(e.p));
            g.rewards();
            CHECK(g.choose(0));
            g.h.p = {width + bridge, 0};
            g.tick({});
        }
        auto &boss = g.pack.front();
        CHECK(boss.type == Quetz && boss.kind == Dinosaur::Quetzal && boss.flyer() && boss.arriving());
        g.tick({.skip = true});
        boss.hp = boss.maxHP / 2;
        g.tick({});
        CHECK(boss.phase);
        g.hurt(boss, 99999, {}, false, true);
        g.tick({});
        wait(g, bossFallTicks);
        CHECK(g.choose(0) && g.dropping());
        for (auto path : g.paths)
            CHECK(path != Biome::Cloud && path != Biome::Desert);
        Biome destination = g.paths[lane];
        g.h.p = {286, pathY(lane, 330)};
        g.h.ground.safe = g.h.p;
        // Keep this exit clear. The fall/restore case is covered separately.
        g.island.pools.clear();
        bool leapt = false, below = false;
        for (int t = 0; t < 360 && g.level == 15; ++t) {
            leapt |= g.pathLift() > 10;
            below |= g.pathLift() < -100;
            g.tick({.move = leapt ? V{} : V{1, 0}});
        }
        CHECK(g.level == 16 && g.island.biome == destination && g.descent && leapt && below);
        int hp = g.h.hp;
        wait(g, descentTicks);
        CHECK(!g.descent && g.pathLift() == 0 && g.h.hp == hp && g.previous == Biome::Cloud);
    }
}
static void musicTest() {
    std::array<unsigned long long, biomeCount + 2> ids{};
    for (int i = 0; i < biomeCount + 2; ++i) {
        Orchestra score, copy;
        std::vector<short> data(rate * 4), split(data.size());
        int song = std::min(i, bossSong);
        score.render(data, song, i > bossSong);
        copy.render(std::span(split).first(997), song, i > bossSong);
        copy.render(std::span(split).subspan(997), song, i > bossSong);
        CHECK(data == split);
        double energy = 0;
        for (auto sample : data) {
            CHECK(std::abs(int(sample)) < 24401);
            energy += double(sample) * sample;
            ids[i] = ids[i] * 31u + unsigned(sample);
        }
        CHECK(energy / data.size() > 1000000);
        for (int j = 0; j < i; ++j)
            CHECK(ids[i] != ids[j]);
    }
}

static void highlandRun() {
    // Drive a complete hunt using the same inputs as the video capture.
    Game g;
    g.start(3595);
    bool desert = false, sky = false, descent = false;
    for (int t = 0; t < hz * 600 && g.level < 16 && g.stage != Stage::Lost; ++t) {
        if (g.stage == Stage::Choice)
            CHECK(g.choose(draft(g)));
        desert |= g.climbing();
        sky |= g.island.biome == Biome::Cloud && g.level == 11;
        descent |= g.dropping();
        auto in = voyage(g);
        if (g.stage == Stage::Path)
            in.aim = {1, 0};
        g.tick(in);
    }
    CHECK(desert && sky && descent && g.level == 16 && g.h.hp > 0);
    CHECK(g.defeated[int(Dinosaur::Styraco)] == 10);
    CHECK(g.defeated[int(Dinosaur::Quetzal)] == 15);
    for (unsigned seed = 1; seed <= 1000; ++seed) {
        g.routeSeed = seed;
        auto island = g.preview(15, Biome::Cloud);
        CHECK(!island.pools.empty());
        for (auto &p : island.pools) {
            CHECK(p.p.x + p.r <= 296.01f && len(p.p - V{-468, 0}) > p.r + body);
            for (auto &q : island.pools)
                if (&p != &q)
                    CHECK(len(q.p - p.p) >= q.r + p.r + 2 * body);
        }
    }
}

static void bossEntrances() {
    std::array<bool, int(Dinosaur::Count)> seen{};
    for (int i = 0; i < int(routeBosses.size()); ++i) {
        Game g;
        g.start(435);
        g.enter(i * 5 + 4);
        auto &lead = g.pack.front();
        CHECK(lead.arriving());
        seen[int(lead.kind)] = true;
        Entrance start = lead.entrance();
        V origin = project(lead.p) + start.offset;
        if (lead.kind == Dinosaur::Rex) {
            CHECK(len(origin - rexPerch) < .001f && start.scale < .5f);
        } else if (lead.flyer()) {
            CHECK(origin.x > 350 && origin.x < 640 && origin.y - start.height < -500);
        } else {
            CHECK(origin.x > 720 && origin.y < -180);
        }
        int roars = 0, landings = 0;
        auto skip = g;
        int initial = lead.hp;
        g.hurt(lead, 99999, {}, false, true);
        CHECK(lead.hp == initial);
        for (int frame = 1; frame <= arrivalTicks; ++frame) {
            g.tick({});
            CHECK(g.h.hp == fullHP && !g.score.ticks && g.shots.empty());
            for (auto &event : g.events) {
                if (isCall(event.cue)) {
                    CHECK(event.cue == bossCall(lead.kind));
                    CHECK(frame == callTick);
                    ++roars;
                }
                if (event.cue == Drum || event.cue == Whistle)
                    ++landings;
            }
            for (auto &e : g.pack) {
                auto pose = e.entrance();
                CHECK(e.arriving() == (frame < arrivalTicks));
                if (frame == e.touchdown() - 40 && !e.flyer())
                    CHECK(pose.height > 90 && pose.tuck > .8f);
                if (frame == e.touchdown())
                    CHECK(pose.offset == V{} && pose.height == 0 && pose.scale == 1);
                if (frame == callTick + 36)
                    CHECK(pose.roar > .93f);
            }
        }
        CHECK(roars == 1 && landings == int(g.pack.size()));
        skip.tick({.skip = true});
        for (size_t k = 0; k < g.pack.size(); ++k) {
            CHECK(skip.pack[k].p == g.pack[k].p && skip.pack[k].mode == Mode::Approach);
            CHECK(g.pack[k].mode == Mode::Approach);
        }
        CHECK(skip.events.empty());
        g.tick({});
        CHECK(g.score.ticks == 1);
    }
    for (int i = 1; i < int(Dinosaur::Count); ++i)
        CHECK(seen[i]);
    Game g;
    g.start(234);
    g.enter(4);
    g.paused = true;
    wait(g, 33);
    CHECK(g.pack.front().age == 0);
    g.paused = false;
    wait(g, 75);
    g.tick({.skip = true});
    CHECK(!g.pack.front().arriving() && g.events.empty());
}
