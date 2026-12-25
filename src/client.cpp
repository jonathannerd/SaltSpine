#include "client.hpp"
#include "buttons.hpp"
namespace salt {
using enum Page;
int Client::options() const {
    switch (page) {
    case Title: return (savedRun.has_value() ? 1 : 0) + (save.endlessUnlocked ? 4 : 3);
    case Victory: return 2;
    case Loadout:
    case Replace: return 4;
    case Guide: return biomeCount + 1;
    case Pause: return 6;
    case Settings: return 6;
    case Reward: return 2;
    case Results: return 2;
    default: return 0;
    }
}
Rectangle Client::bounds(int i) const {
    switch (page) {
    case Title: {
        int count = options();
        float y = count == 5 ? 290.f : count == 4 ? 301.f : 334.f;
        float gap = count == 5 ? 68.f : 80.f;
        float h = count == 5 ? 54.f : 62.f;
        return {96, y + i * gap, 303, h};
    }
    case Victory: return {366.f + i * 284, 447, 264, 56};
    case Loadout:
    case Replace:
        return i == 3 ? Rectangle{517, 573, 246, 53} : Rectangle{100.f + i * 365, 215, 350, 299};
    case Guide:
        return i == biomeCount ? Rectangle{964, 611, 186, 46} : Rectangle{121.f + 150 * i, 114, 141, 44};
    case Pause: return {205, 166.f + i * 48, 234, 40};
    case Settings: return {376, 168.f + i * 69, 528, 55};
    case Reward: return {126.f + i * 531, 214, 497, 322};
    case Results: return {709.f + i * 231, 566, 213, 55};
    default: return {};
    }
}
void Client::nextSeed() {
    do
        seed = random();
    while (seed == g.seed || played.contains(seed));
}
namespace {
SavedRun snapshot(const Game &g, const Camera &cam) {
    SavedRun s{g, cam};
    s.game.paused = false;
    s.game.h.buffered = s.game.h.released = false;
    s.game.events.clear();
    return s;
}
} // namespace
void Client::go(Page next) {
    if (next == Title && page == Pause && !noRecords && g.stage != Stage::Lost && g.stage != Stage::Won) {
        // Save a clean start-of-level checkpoint during combat/opening, while keeping
        // post-clear bridge/finish/rescue progress and preventing death-animation resets.
        const bool keepLive = g.stage == Stage::Path || g.stage == Stage::Finish ||
                              g.stage == Stage::Rescue || g.fallen();
        savedRun = (!keepLive && levelStart && levelStart->game.level == g.level)
                       ? levelStart
                       : std::optional<SavedRun>(snapshot(g, art.cam));
        writeFailed = !SavedRun::store(savedRun->game, savedRun->cam);
    }
    if ((next == Results || next == Victory) && !noRecords) {
        savedRun.reset();
        levelStart.reset();
        SavedRun::clear();
    }
    // Prepare one fresh seed on death, including a detour through the title or settings.
    if (next == Results || next == Victory || (next == Title && page == Pause))
        nextSeed();
    if (next == Settings)
        back = page;
    if (next == Loadout) {
        returnTo = page;
        selected = -1;
    }
    if (next == Guide)
        guideBiome = int(g.island.biome);
    g.paused = next == Guide || next == Pause || next == Settings || next == Loadout || next == Replace;
    page = next;
    uiTime = 0;
    focus = 0;
    if (next == Guide)
        focus = guideBiome;
    if (next == Title) {
        if (!remainingTitles) {
            if (!noRecords && art.titleDino == Dinosaur::Breakwater) {
                int last = Save::lastPortrait();
                if (last > 0 && last < int(Dinosaur::Count))
                    art.titleDino = Dinosaur(last);
            }
            do
                std::shuffle(titleDeck.begin(), titleDeck.end(), random);
            while (titleDeck.back() == art.titleDino);
            remainingTitles = titleDeck.size();
        }
        art.titleDino = titleDeck[--remainingTitles];
        if (!noRecords)
            Save::rememberPortrait(int(art.titleDino));
        audio.reset();
        g.start(seed);
        g.h.aim = unit({1, -.49f});
        g.h.cape = {-1, .1f};
        g.pack.clear();
        art.cam = {};
        art.particles.clear();
        art.absorb = {};
        art.shake = 0;
    }
    g.h.buffered = g.h.released = false;
    clock.clear();
    suppress = IsMouseButtonDown(0);
    if (page == Play)
        HideCursor();
    else
        ShowCursor();
}
void Client::discover() {
    if (page != Play || g.stage != Stage::Fight)
        return;
    auto before = save.encounters;
    for (const auto &e : g.pack)
        save.sight(e);
    if (!noRecords && before != save.encounters)
        writeFailed = !save.store();
}
void Client::start(unsigned run, Run mode, bool retry) {
    if (!noRecords) {
        savedRun.reset();
        levelStart.reset();
        SavedRun::clear();
    }
    seed = run;
    played.insert(run);
    g.start(run, mode);
    if (retry && g.cinematic())
        g.tick({.skip = true});
    levelStart = snapshot(g, {{0, 0}, g.room == 3 ? .92f : 1.f});
    audio.reset();
    stop = lockout = 0;
    art.cam = {};
    art.particles.clear();
    art.absorb = {};
    art.bonus = art.shake = art.damage = 0;
    go(Play);
    discover();
}
void Client::resume() {
    if (!savedRun)
        return;
    g = savedRun->game;
    g.paused = false;
    g.h.buffered = g.h.released = false;
    g.events.clear();
    levelStart = savedRun;
    seed = g.seed;
    played.insert(g.seed);
    art.cam = savedRun->cam;
    art.cachedLevel[0] = art.cachedLevel[1] = 0;
    art.particles.clear();
    art.absorb = {};
    art.bonus = art.shake = art.damage = 0;
    audio.reset();
    stop = lockout = 0;
    go(Play);
    discover();
}
void Client::select(int i) {
    switch (page) {
    case Title: {
        int off = savedRun.has_value();
        if (off && i == 0)
            resume();
        else if (i == off && save.endlessUnlocked)
            start(seed, Run::Endless);
        else if (i == off + int(save.endlessUnlocked))
            start(seed, Run::Story);
        else if (i == off + 1 + int(save.endlessUnlocked))
            go(Settings);
        else
            exit = true;
        break;
    }
    case Guide:
        if (i == biomeCount) {
            go(Pause);
            focus = 2;
        } else
            guideBiome = i;
        break;
    case Pause:
        switch (i) {
        case 0: go(Play); break;
        case 1: go(Loadout); break;
        case 2: go(Guide); break;
        case 3:
            nextSeed();
            start(seed, g.run, true);
            break;
        case 4: go(Settings); break;
        case 5: go(Title); break;
        }
        break;
    case Settings:
        if (i == 3)
            save.muted = !save.muted;
        if (i == 4)
            save.reduced = !save.reduced;
        if (i == 5) {
            if (!noRecords)
                writeFailed = !save.store();
            go(back);
        }
        audio.sync(save);
        break;
    case Loadout:
        if (i == 3) {
            go(returnTo);
            break;
        }
        if (selected < 0)
            selected = i;
        else {
            g.swapSlots(selected, i);
            selected = -1;
            audio.play(salt::Pick);
        }
        break;
    case Replace:
        if (i == 3) {
            go(Reward);
            focus = 1;
            break;
        }
        if (g.choose(1, i)) {
            audio.play(salt::Pick);
            go(Play);
        }
        break;
    case Reward:
        if (!g.choose(i)) {
            go(Replace);
            break;
        }
        audio.play(salt::Pick);
        go(Play);
        break;
    case Victory:
        if (i == 0 && save.endlessUnlocked)
            start(seed, Run::Endless);
        else
            go(Title);
        break;
    case Results:
        if (i == 0)
            start(seed, g.run, true);
        else
            go(Title);
        break;
    default: break;
    }
}
void Client::input(Viewport view, float dt) {
    oldMouse = mouse;
    V cursor = vec(GetMousePosition());
    mouse = view.design(cursor);
    auto buttons = Buttons::poll();
    std::array<bool, 512> keys{};
    for (int k = GetKeyPressed(); k != 0; k = GetKeyPressed())
        if (k > 0 && k < int(keys.size()))
            keys[k] = true;
    auto pressed = [&](int k) { return keys[k] || IsKeyPressed(k); };
    bool esc = pressed(KEY_ESCAPE), left = buttons.down, up = buttons.up;
    bool enter = pressed(KEY_ENTER) || pressed(KEY_KP_ENTER);
    if (!IsWindowFocused() || IsWindowMinimized()) {
        if (page == Play) {
            go(Pause);
            if (g.h.action == Action::Raise)
                g.h.action = Action::Free;
        }
        return;
    }
    if (page == Play) {
        if (esc || (pressed(KEY_TAB) && !g.cinematic())) {
            go(esc ? Pause : Loadout);
            if (g.h.action == Action::Raise)
                g.h.action = Action::Free;
            return;
        }
#ifndef NDEBUG
        if (pressed(KEY_F3))
            art.overlay = !art.overlay;
#endif
        Input in;
        in.aim = view.aim(cursor, art.cam, g.h.p, g.h.aim);
        if (mouse.x >= 0 && mouse.x < 1280 && mouse.y >= 0 && mouse.y < 720)
            in.aimDistance = len(art.cam.ground(mouse) - g.h.p);
        // A pointer on a flying body should aim at the same target as its shadow.
        float best = 28 * art.cam.zoom;
        for (auto &e : g.pack) {
            if (!e.flyer() || !e.airborne() || e.hp <= 0)
                continue;
            V center =
                art.cam.screen(mix(e.prev, e.p, art.alpha)) - V{0, e.altitude(art.time) * art.cam.zoom};
            float gap = len(mouse - center);
            if (gap < best) {
                in.aim = unit(e.p - g.h.p, in.aim);
                in.aimDistance = len(e.p - g.h.p);
                best = gap;
            }
        }
        in.move = {float(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   float(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
        in.dodge = pressed(KEY_SPACE);
        in.guard = pressed(KEY_F) || buttons.guard;
        in.line = pressed(KEY_E);
        in.skip = enter;
        if (!suppress) {
            in.press = left;
            in.release = up;
        }
        if (!IsMouseButtonDown(0))
            suppress = false;
        update(dt, in);
        return;
    }
    if (page != Pause && page != Settings && page != Loadout && page != Guide)
        art.animate(dt);
    if (page == Victory)
        uiTime += dt;
    if (page == Results)
        follow(dt);
    if (page == Loadout || page == Replace) {
        if (esc || (page == Loadout && pressed(KEY_TAB))) {
            select(3);
            return;
        }
        for (int i = 0; i < 3; ++i)
            if (pressed(KEY_ONE + i)) {
                focus = i;
                select(i);
                return;
            }
    }
    if (page == Pause && pressed(KEY_TAB)) {
        go(Loadout);
        return;
    }
    if (esc) {
        if (page == Guide)
            select(biomeCount);
        else if (page == Pause)
            go(Play);
        else if (page == Settings)
            select(5);
        else if (page == Results || page == Victory)
            go(Title);
        return;
    }
    if (page == Reward && (pressed(KEY_ONE) || pressed(KEY_TWO))) {
        select(pressed(KEY_TWO));
        return;
    }
    if (page == Results && pressed(KEY_R)) {
        select(0);
        return;
    }
    bool prev = pressed(KEY_UP) || pressed(KEY_W);
    bool next = pressed(KEY_DOWN) || pressed(KEY_S);
    int adjust = int(pressed(KEY_RIGHT) || pressed(KEY_D)) - int(pressed(KEY_LEFT) || pressed(KEY_A));
    if (page != Settings) {
        next |= adjust > 0;
        prev |= adjust < 0;
    }
    if (next || prev)
        focus = (focus + options() + (next ? 1 : -1)) % options();
    int hover = -1;
    for (int i = 0; i < options(); ++i)
        if (CheckCollisionPointRec(rv(mouse), bounds(i)))
            hover = i;
    if (hover >= 0 && (mouse != oldMouse || left))
        focus = hover;
    if (page == Settings && focus < 3) {
        int *sliders[] = {&save.master, &save.music, &save.effects};
        int &value = *sliders[focus];
        if (IsMouseButtonDown(0) && hover == focus)
            value = int(sat((mouse.x - 585) / 218) * 100 + .5f);
        else
            value = std::clamp(value + adjust * 5, 0, 100);
        audio.sync(save);
    }
    if ((left && hover >= 0) || enter || pressed(KEY_SPACE))
        select(focus);
}
void Client::update(float dt, Input in) {
    art.animate(dt);
    clock.frame(dt, in, [&](Input input) {
        if (stop) {
            --stop;
            return false;
        }
        if (lockout)
            --lockout;
        int before = g.level;
        bool branching = g.atFork();
        Stage prior = g.stage;
        g.tick(input);
        if (prior == Stage::Finish && g.stage == Stage::Rescue) {
            // Commit the unlock at the kill, even if the game closes during the rescue.
            save.endlessUnlocked = true;
            save.record(g.level, g.score.total());
            if (!noRecords)
                writeFailed = !save.store();
        }
        if (prior == Stage::Opening && g.stage == Stage::Fight) {
            suppress = IsMouseButtonDown(0);
            levelStart = snapshot(g, {{0, 0}, g.room == 3 ? .92f : 1.f});
        }
        if (before != g.level) {
            if (branching)
                art.cam.center = {};
            else
                art.cam.center.x -= roomSpacing;
            art.particles.clear();
            art.absorb = {};
            levelStart = snapshot(g, {{0, 0}, g.room == 3 ? .92f : 1.f});
        }
        int duration = 0;
        for (auto &ev : g.events) {
            art.impact(ev, save.reduced);
            float pitch = 1;
            if (isCall(ev.cue))
                pitch = callPitch(g.island.boss) * (g.stage == Stage::Finish ? .76f : 1.f);
            if (ev.cue == Swipe && g.h.live() && g.h.swing == Spin)
                pitch = .64f;
            audio.play(ev.cue, ev.p.x, pitch);
            duration = std::max(duration, ev.stop);
            if (ev.cue == Flesh && ev.stop >= 7)
                audio.play(Drum);
        }
        if (duration && !lockout) {
            stop = duration;
            lockout = 9;
        }
        return true;
    });
    discover();
    art.alpha = stop ? 1 : float(clock.debt);
    follow(dt);
    if (g.stage == Stage::Won)
        go(Victory);
    if (g.stage == Stage::Choice)
        go(Reward);
    if (g.stage == Stage::Lost) {
        if (!noRecords) {
            save.record(g.level, g.score.total());
            writeFailed = !save.store();
        }
        go(Results);
    }
}
void Client::follow(float dt) {
    Camera &cam = art.cam;
    float zoom = g.room == 3 ? .92f : 1.f;
    V target = g.h.p * .055f + g.h.aim * (save.reduced ? 0 : 23);
    if (g.room == 3)
        target = target * .4f;
    if (g.stage == Stage::Path)
        target = {std::max(0.f, g.h.p.x - 192) * 1.17f, 0};
    if (g.atFork()) {
        zoom = .88f;
        target = {std::clamp(g.h.p.x * .55f, 55.f, 400.f), g.h.p.y * .19f};
    }
    if (g.climbing()) {
        float uphill = sat((g.h.p.x - pyramidBase) / (pyramidExit - pyramidBase));
        target = {std::max(80.f, g.h.p.x - 125), -uphill * 390};
        zoom = .9f;
    }
    if (g.room == 3 && !g.pack.empty() && g.pack[0].arriving() && !save.reduced) {
        auto &boss = g.pack[0];
        float approach = sat(1 - boss.age / float(boss.touchdown()));
        target.y -= approach * (boss.kind == Dinosaur::Rex ? 106 : 62);
        zoom += boss.entrance(art.alpha).roar * .032f;
    }
    if (g.h.airborne())
        target.y -= g.h.height() * .72f;
    if (!save.reduced && g.stage == Stage::Finish && g.room == 3) {
        for (const auto &e : g.pack)
            if (e.finale()) {
                float focus = sat(g.timer / 58.f) * sat((bossFallTicks - g.timer) / 64.f);
                target = mix(target, e.p + V{0, -82}, focus * .83f);
                zoom += focus * .51f;
            }
    }
    if (g.stage == Stage::Fall && !save.reduced) {
        float focus = sat(g.timer / 83.f);
        target = mix(target, g.h.p + V{0, -15}, focus);
        zoom = std::lerp(zoom, 1.94f, focus);
    }
    if (g.stage == Stage::Lost) {
        zoom = save.reduced ? 1 : 1.45f;
        target = g.h.p + V{285 / zoom, -35};
    }
    cam.center = mix(cam.center, target, 1 - std::exp(-dt * 6.5f));
    cam.zoom = std::lerp(cam.zoom, zoom, 1 - std::exp(-dt * 4));
}
#ifndef NDEBUG
void Client::gallery() {
    exportIcon();
    auto snap = [&](std::string file) {
        art.begin(g);
        draw();
        art.end(Viewport(GetScreenWidth(), GetScreenHeight()));
        art.capture(file.c_str());
    };
    go(Title);
    snap("title.png");
    for (auto kind : titleDeck) {
        art.titleDino = kind;
        snap(TextFormat("title-%d.png", int(kind)));
    }
    go(Settings);
    snap("settings.png");
    start(173);
    g.h.hp = 0;
    g.fall();
    for (int t = 1; t <= hunterFallTicks; ++t) {
        update(step, {});
        if (t == spearDropTick + 2)
            snap("kneel.png");
        if (t == proneTick + 32)
            snap("fallen.png");
    }
    for (int i = 0; i < 120; ++i)
        follow(.016f);
    snap("results.png");
    start(173);
    snap("first.png");
    for (int i = 1; i <= int(routeBosses.size()); ++i) {
        g.enter(i * 5 - 1);
        g.slots = {Ability::Dash, Ability::Throw, Ability::Spin};
        g.h.p = g.h.prev = {-105, 16};
        g.h.aim = unit({1, -.29f});
        g.roomAge = 400;
        g.moved = true;
        g.h.swings = 1;
        auto &boss = g.pack.front();
        boss.p = boss.prev = {125, -36};
        boss.face = boss.lock = unit(g.h.p - boss.p);
        boss.tail = -boss.face;
        if (i == 2) {
            g.pack[1].p = g.pack[1].prev = {-237, -187};
            g.pack[2].p = g.pack[2].prev = {-39, 197};
            for (auto &r : g.pack) {
                r.state(Mode::Approach);
                r.face = unit(g.h.p - r.p);
                r.tail = -r.face;
            }
        }
        g.windup(boss, std::array{Gore, Pounce, Hammer, Jaws, Torrent, Gore, Dive, HookClaw, Stomp,
                                  Blizzard, Eruption, Quills, Rush, Blizzard}[i - 1]);
        boss.age = int(.75f * boss.duration);
        mouse = {728, 319};
        art.cam.zoom = .95f;
        snap(TextFormat("dino%d.png", i));
    }
    for (int b = 0; b < biomeCount; ++b) {
        g.enter(5 * b + 2);
        g.pack.clear();
        g.h.p = g.h.prev = {-50, 41};
        for (int j = 0; j < 4; ++j) {
            V q = std::array{V{176, -51}, V{-205, -142}, V{214, 188}, V{-298, 107}}[j];
            g.spawn(natives[b][j], q);
            auto &e = g.pack.back();
            e.p = e.prev = q;
            e.state(Mode::Approach);
            e.face = unit(g.h.p - q);
            e.tail = -e.face;
        }
        g.roomAge = 710;
        snap(TextFormat("habitat%d.png", b));
    }
    g.enter(6);
    g.h.p = g.h.prev = {-105, 16};
    g.h.aim = {1, 0};
    g.spear = {{443, -175}, {443, -175}, {1, 0}, true, false};
    snap("pickup.png");
    g.spear = {};
    g.strike(Spin);
    g.h.age = 25;
    snap("spin.png");
    g.h.action = Action::Free;
    g.slots = {Ability::Dash, Ability::Deflect, Ability::Absorb};
    g.h.aim = {1, 0};
    g.shots.push_back({g.h.p + V{84, 0}, g.h.p + V{84, 0}, {-315, 0}, 99, 5});
    g.tick({.aim = {1, 0}, .guard = true});
    snap("deflect.png");
    g.h.action = Action::Free;
    g.h.hp -= 4;
    g.shots[0].p = g.h.p + V{100, 0};
    for (int i = 0; i < 22; ++i) {
        update(step, {.aim = {1, 0}, .line = i == 0});
        if (i == 10)
            snap("absorb.png");
    }
    art.animate(.09f);
    snap("absorbcatch.png");
    art.animate(.22f);
    snap("absorbheal.png");
    art.animate(.6f);
    go(Pause);
    snap("endlesspause.png");
    select(2);
    for (int j = 0; j < biomeCount; ++j) {
        select(j);
        focus = j;
        snap(TextFormat("field%d.png", j));
    }
    select(biomeCount);
    go(Loadout);
    snap("belt.png");
    go(Play);
    g.enter(9);
    g.pack.clear();
    g.rewards();
    go(Reward);
    snap("draft.png");
    focus = 1;
    snap("draftfocused.png");
    select(1);
    snap("replace.png");
    select(2);
    g.h.p = g.h.prev = {-42, 0};
    follow(1);
    snap("endlessbridge.png");
    start(44);
    g.enter(4);
    g.h.p = g.h.prev = {-14, 31};
    g.slots = {Ability::Jump, Ability::Block, Ability::Parry};
    g.rewards();
    g.choose(0);
    mouse = {971, 250};
    follow(1);
    snap("branches.png");
    for (int b : {int(Biome::Desert), int(Biome::Cloud)}) {
        start(435);
        g.enter(b * 5 + 4);
        g.slots = {Ability::Dash, Ability::Jump, Ability::Parry};
        g.h.p = g.h.prev = {-102, 31};
        g.moved = true;
        g.roomAge = 701;
        auto &e = g.pack.front();
        e.state(Mode::Approach);
        e.p = e.prev = {123, -16};
        e.face = unit({-1, .23f});
        e.tail = -e.face;
        follow(1);
        snap(b == int(Biome::Desert) ? "sand.png" : "sky.png");
        g.rewards();
        g.choose(0);
        g.h.p = g.h.prev = {g.climbing() ? 743.f : 421.f, 0};
        g.lane = 1;
        follow(1);
        snap(g.climbing() ? "pyramid.png" : "descent.png");
    }
    start(44);
    g.enter(10);
    g.moved = true;
    g.pack.clear();
    g.roomAge = 650;
    g.h.p = g.h.prev = g.island.pools.front().p;
    g.h.aim = unit({-.25f, -.97f});
    art.cam.center = g.h.p;
    art.cam.zoom = 3;
    snap("north.png");
    g.h.glide.delta = {2.5, 0};
    g.h.vel = {300, 0};
    g.h.aim = {1, 0};
    snap("sliding.png");
    start(44);
    g.enter(11);
    g.slots = {Ability::Jump, Ability::Block, Ability::Parry};
    g.h.p = g.h.prev = {-100, 54};
    g.pack.clear();
    g.spawn(Ram, {150, 54});
    g.windup(g.pack.front(), Bash);
    g.pack.front().age = 48;
    g.moved = true;
    g.roomAge = 716;
    mouse = {655, 420};
    auto setup = g;
    for (int i = 0; i < 37; ++i)
        g.tick({.aim = {1, 0}, .dodge = i == 0});
    snap("jump.png");
    for (int i = 0; i < 7; ++i)
        g.tick({.aim = {1, 0}, .dodge = i == 0});
    snap("dive.png");
    g = setup;
    g.tick({.aim = {1, 0}, .guard = true});
    snap("block.png");
    go(Loadout);
    snap("newskills.png");
    go(Play);
    start(44);
    g.enter(2);
    g.pack.clear();
    g.slots[0] = g.lastOffer = Ability::Dash;
    g.rewards();
    go(Reward);
    snap("draftregular.png");
    // Capture the impact frame for every boss, including the final pack member.
    for (int slot = 0; slot < int(Dinosaur::Count) - 1; ++slot) {
        start(43);
        g.enter(slot * 5 + 4);
        g.tick({.skip = true});
        g.h.p = g.h.prev = {-206, 40};
        g.pack.back().p = g.pack.back().prev = {24, 26};
        for (auto &e : g.pack) {
            e.face = e.lock = unit(g.h.p - e.p);
            e.tail = -e.face;
            g.hurt(e, e.hp, -e.face, true, true);
        }
        g.advance();
        for (int t = 0; t < g.pack.back().impactTick() + 15; ++t)
            update(step, {});
        snap(TextFormat("impact%d.png", slot + 1));
    }
}
#endif
} // namespace salt
#ifndef NDEBUG
#include "../tests/endless_pilot.hpp"
namespace salt {
// Exercise the same client, hit stop, bridges and menu logic as an interactive run.
bool Client::replayEndless() {
    noRecords = true;
    random.seed(144609);
    seed = 6;
    save.endlessUnlocked = true;
    go(Title);
    if (options() != 4)
        return false;
    select(2);
    if (page != Settings || back != Title)
        return false;
    go(Title);
    select(0);
    if (page != Play || g.level != 1 || g.seed != seed || g.paused)
        return false;
    SetTargetFPS(0);
    int clears = 0, losses = 0;
    bool replaced = false;
    std::unordered_set<unsigned> runs{seed};
    auto frame = [&] {
        art.begin(g);
        draw();
        art.end(Viewport(GetScreenWidth(), GetScreenHeight()));
    };
    for (int i = 0; i < 3600 * hz && !WindowShouldClose(); ++i) {
        if (page == Reward) {
            ++clears;
            if (g.offer[0] == None || (g.level % 5 == 0 && g.abilityOffer == Ability::Empty))
                return false;
            frame();
            if (clears == 3)
                art.capture("ability-offer.png");
            if (clears == 5) {
                art.capture("boss-reward.png");
                focus = 1;
                frame();
                art.capture("boss-selected.png");
            }
            if (g.full() && g.abilityOffer != Ability::Empty) {
                auto slots = g.slots;
                select(1);
                if (page != Replace || g.slots != slots)
                    return false;
                frame();
                if (!replaced) {
                    select(1);
                    replaced = g.slots[1] == g.abilityOffer;
                } else {
                    select(3);
                    if (page != Reward || g.slots != slots)
                        return false;
                }
            }
            if (page == Reward)
                select(!replaced && !g.full() && g.abilityOffer != Ability::Empty ? 1 : draft(g));
            if (page != Play || g.stage != Stage::Path)
                return false;
            if (clears == 1 && g.slots[0] != Ability::Dash)
                return false;
            go(Pause);
            select(1);
            if (page != Loadout || !g.paused)
                return false;
            auto left = g.slots[0], right = g.slots[2];
            select(0);
            select(2);
            if (g.slots[2] != left || g.slots[0] != right)
                return false;
            frame();
            select(2);
            select(0);
            select(3);
            if (page != Pause)
                return false;
            select(0);
            if (page != Play || g.paused)
                return false;
        }
        if (page == Results) {
            frame();
            TraceLog(LOG_INFO, "Death on seed %u level %d, total clears %d", g.seed, g.level, clears);
            if (!losses)
                art.capture("defeat.png");
            if (++losses % 2)
                select(0);
            else {
                auto previous = art.titleDino;
                select(1);
                if (page != Title || art.titleDino == previous)
                    return false;
                select(0);
            }
            if (page != Play || g.seed != seed || g.level != 1 || !runs.insert(seed).second ||
                g.h.hp != fullHP || g.h.swings || g.full())
                return false;
            if (clears >= 50 && losses >= 2) {
                go(Pause);
                select(2);
                if (page != Guide || !g.paused)
                    return false;
                select(biomeCount);
                select(3);
                TraceLog(LOG_INFO, "Endless replay cleared %d levels, %d fresh retries, replacement %d",
                         clears, losses, replaced);
                return replaced && page == Play && runs.insert(seed).second && g.seed == seed;
            }
            continue;
        }
        Input in = voyage(g);
        if (stop)
            in = {in.move, in.aim};
        in.aimDistance = 177;
        mouse = art.cam.screen(g.h.p + in.aim * in.aimDistance);
        update(step, in);
        if (i % 48 == 0 || (g.stage == Stage::Path && i % 25 == 0)) {
            frame();
            audio.update(step, g, g.stage == Stage::Fight);
        }
    }
    return false;
}
} // namespace salt
#endif
