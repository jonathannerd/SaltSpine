#include "game.hpp"
namespace salt {
void Game::start(unsigned n, Run mode) {
    *this = Game{};
    run = mode;
    seed = random = n;
    enter(0);
    if (story())
        stage = Stage::Opening;
}
void Game::spawn(Species type, V p, int delay, Dinosaur veteran) {
    Enemy e;
    e.id = ++serial;
    e.type = type;
    e.returning = veteran != Dinosaur::Breakwater;
    e.kind = e.returning      ? veteran
             : type == King   ? island.boss
             : type == Raptor ? Dinosaur::Pack
                              : Dinosaur::Breakwater;
    if (e.kind == Dinosaur::Quetzal)
        e.type = Quetz;
    const auto scaling = difficulty(level);
    const bool boss = room == 3 && (type == King || type == Raptor);
    e.pace = scaling.speed * (boss ? 1.18f : 1.f);
    e.force = scaling.damage * (boss ? 1.25f : 1.f);
    int base = species[type].hp;
    if (type == King)
        base = std::array{540, 338, 410, 465, 435, 320, 0, 367, 414, 428, 406, 444, 388}[int(e.kind)];
    // Returning bosses join a mixed wave, with their signature attacks but a shorter health bar.
    float health = boss ? 1.32f : e.returning ? (type == King ? .38f : .78f) : 1.f;
    e.hp = int(std::lround(base * health * scaling.health));
    e.maxHP = e.hp;
    e.p = constrain(p, e.radius());
    auto legal = [&]() {
        if (island.biome == Biome::Cloud && inPool(e.p))
            return false;
        if (len(e.p - h.p) < 220 + e.radius())
            return false;
        for (auto &other : pack)
            if (other.hp > 0 && len(other.p - e.p) < other.radius() + e.radius() + 30)
                return false;
        return true;
    };
    for (int i = 0; i < 32 && !legal(); ++i) {
        V v = dir((i % 16 + (i / 16) * .5f) * .392699f);
        e.p = constrain({v.x * 430, v.y * 290}, e.radius());
    }
    if (island.biome == Biome::Cloud && inPool(e.p)) {
        // Both landing strips are gap-free. Favor the farther one in a crowded wave.
        e.p = {h.p.x < 0 ? 418.f : -418.f, 0};
    }
    e.ground.safe = e.prev = e.p;
    e.obscured = blocked(e.p, h.p);
    e.seeking = e.obscured;
    e.lastSeen = e.seeking ? V{} : h.p;
    e.face = unit(prey(e) - e.p);
    e.tail = -e.face;
    e.flank = (roll() & 1) ? 1 : -1;
    e.state(Mode::Enter, delay);
    pack.push_back(e);
}
void Game::enter(int index) {
    // Direct entry is used by the bestiary, test fixtures and the gallery.
    routeSeed = seed;
    if (story()) {
        visits.fill(0);
        loadIsland(index, storyRoute.at(index / 5));
        return;
    }
    previous = index >= 5 ? biomeAt(index - 4) : Biome::Count;
    for (int i = 0; i < int(Biome::Count); ++i)
        visits[i] = (index / 5 + int(Biome::Count) - 1 - i) / int(Biome::Count);
    for (int i = 0; i < biomeCount; ++i)
        toured[i] = i < (index / 5) % biomeCount;
    loadIsland(index, biomeAt(index + 1));
}
void Game::loadIsland(int index, Biome biome) {
    level = index + 1;
    island = preview(level, biome);
    ventTick = ventRest = 0;
    ventRound = 0;
    lane = -1;
    if (level % 5 == 0) {
        if (story())
            paths = {Biome::Count, level < storyLevels ? storyRoute[level / 5] : Biome::Count,
                     Biome::Count};
        else
            rollPaths();
    }
    random = island.terrain;
    room = island.theme;
    spear = {};
    bossMaxHP = 0;
    abilityOffer = Ability::Empty;
    roomAge = timer = wave = 0;
    stage = Stage::Fight;
    harmed = false;
    pack.clear();
    shots.clear();
    resetLine();
    int health = h.hp, shield = h.shield, maximum = h.maxHP;
    h = Hunter{};
    h.hp = health;
    h.maxHP = maximum;
    h.shield = shield;
    h.p = h.prev = index ? V{-468, 0} : V{-349, -108};
    descent = 0;
    h.ground.safe = h.p;
    h.aim = unit({1, .2f});
    if (story() && level == 1)
        shipwreck();
    else
        group();
}
bool Game::choose(int which, int replace) {
    if (stage != Stage::Choice || which < 0 || which > 1)
        return false;
    Gift selected = offer[which];
    if (which == 1 && abilityOffer != Ability::Empty) {
        if (full()) {
            if (replace < 0 || replace >= 3)
                return false;
            slots[replace] = abilityOffer;
        } else
            *std::find(slots.begin(), slots.end(), Ability::Empty) = abilityOffer;
    } else
        upgrade(selected);
    h.action = Action::Free;
    h.age = 0;
    h.buffered = h.released = false;
    if (!h.glide.active())
        h.vel = {};
    pack.clear();
    stage = Stage::Path;
    if (!h.lowHealth())
        healthWarned = false;
    timer = 0;
    emit(Pick, h.p);
    return true;
}
void Game::followPath() {
    if (climbing() || (story() && atFork())) {
        // Guide outward movement to the single bridge or pyramid.
        if (h.p.x > 280 && h.p.x > h.prev.x && std::abs(h.p.y) > 18) {
            h.p.y += std::clamp(-h.p.y, -5.f, 5.f);
        }
        if (h.p.x >= width - body - 12 && std::abs(h.p.y) < 62) {
            lane = 1;
            h.p.y *= .78f;
            return;
        }
        lane = -1;
        h.p = constrain(h.p, body);
        return;
    }
    if (atFork() && !h.glide.active()) {
        // Pick a ramp by walking onto it. Back up to the shore to change direction.
        // An unassisted diagonal meets the curved shoreline west of the ramps.
        // Guide outward movement along the rim until it reaches a ramp.
        if (lane < 0 && h.p.x >= 215 && h.p.x < 326 && h.p.x > h.prev.x && std::abs(h.p.y) > 200) {
            float y = std::copysign(200.f, h.p.y);
            h.p.y += std::clamp(y - h.p.y, -4.f, 4.f);
        }
        if (lane < 0 && h.p.x >= 326 && h.p.x > h.prev.x && std::abs(h.p.y) < 277)
            lane = h.p.y < -90 ? 0 : h.p.y > 90 ? 2 : 1;
        if (lane >= 0 && h.p.x >= 326) {
            float y = pathY(lane, h.p.x);
            h.p.y += std::clamp((y - h.p.y) * .19f, -6.f, 6.f);
            return;
        }
        lane = -1;
    } else if (stage == Stage::Path && h.p.x > width - body - 12 && std::abs(h.p.y) < 65) {
        h.p.y = std::clamp(h.p.y, -55.f, 55.f);
        return;
    }
    h.p = constrain(h.p, body);
}
void Game::finish() {
    spear = {};
    shots.clear();
    resetLine();
    timer = 0;
    if (!harmed)
        ++score.clean;
    if (room == 3) {
        auto &first = defeated[int(island.boss)];
        if (!first)
            first = level;
        stage = Stage::Finish;
        auto last = std::find_if(pack.begin(), pack.end(), [](const Enemy &e) { return e.finale(); });
        if (last != pack.end())
            emit(bossCall(island.boss), last->p);
    } else if (std::any_of(pack.begin(), pack.end(), [](const Enemy &e) { return e.mode == Mode::Dead; }))
        stage = Stage::Finish;
    else
        rewards();
}
void Game::advance() {
    if (std::any_of(pack.begin(), pack.end(), [](const Enemy &e) { return e.hp > 0; }))
        return;
    if (wave + 1 < island.waves) {
        ++wave;
        group();
    } else
        finish();
}
} // namespace salt
