#include "game.hpp"

namespace salt {
namespace {
// Island, wave and draft rolls are independent of enemy decisions and frame rate.
struct Stream {
    unsigned value;
    unsigned next(unsigned limit) {
        value = value * 1664525u + 1013904223u;
        return (value >> 8) % limit;
    }
};
unsigned islandSeed(unsigned seed, unsigned level) {
    unsigned x = seed + 0x9e3779b9u * unsigned(level);
    x = (x ^ (x >> 16)) * 0x7feb352du;
    x = (x ^ (x >> 15)) * 0x846ca68bu;
    return x ^ (x >> 16);
}
// Alternate two sets of separated sites. Jitter never lets a new vent overlap a
// previous site, and vent draws cannot perturb the wave or reward stream.
std::vector<Pool> geysers(const Island &island, unsigned round) {
    const auto terrain = island.terrain;
    Stream rng{islandSeed(terrain ^ 0x741f6b45u, round)};
    constexpr std::array<V, 9> sites{{{-274, -175},
                                      {0, -175},
                                      {274, -175},
                                      {-274, 0},
                                      {0, 0},
                                      {274, 0},
                                      {-274, 175},
                                      {0, 175},
                                      {274, 175}}};
    std::array<int, 5> choices{};
    int available = 0;
    for (int i = int((terrain + round) & 1); i < int(sites.size()); i += 2)
        choices[available++] = i;
    // Sample the count anew at every warning, including the opening burst.
    const int count = 1 + int(rng.next(island.theme == 3 ? 3 : 2));
    std::vector<Pool> result;
    for (int i = 0; i < count; ++i) {
        int k = i + int(rng.next(available - i));
        std::swap(choices[k], choices[i]);
        V p = sites[choices[i]] + V{float(rng.next(25)) - 12, float(rng.next(25)) - 12};
        result.push_back({p, 60.f + float(rng.next(12))});
    }
    return result;
}
} // namespace
void Game::cycleVents() {
    ++ventTick;
    if (ventTick == geyserBurst) {
        island.pools.clear();
        // One independent roll per eruption, reproducible without changing sites or combat.
        Stream timing{islandSeed(island.terrain ^ 0xb69d42f1u, ventRound)};
        ventRest = minVentRest + int(timing.next(maxVentRest - minVentRest + 1));
    } else if (ventTick == ventWarningStart()) {
        island.pools = geysers(island, ++ventRound);
    } else if (ventTick == ventWarningStart() + geyserWarning) {
        ventTick = ventRest = 0;
        emit(Hiss, island.pools.front().p);
    }
}
static Island makeIsland(unsigned seed, int level, Biome biome) {
    Island result;
    result.terrain = islandSeed(seed, level);
    Stream rng{result.terrain};
    result.biome = biome;
    if (level % 5 == 0) {
        result.theme = 3;
        result.boss = bossAt(level);
        result.waves = 1;
    } else {
        result.theme = 0;
        result.waves = level < 3 ? 1 : 2 + int(level >= 16 && rng.next(3) == 0);
    }
    if (biome == Biome::Volcano) {
        result.pools = geysers(result, 0);
        return result;
    }
    // Tidal pools are walkable. Keep them apart and off the landing.
    int count = 1 + int(rng.next(3));
    for (int trial = 0; trial < 30 && int(result.pools.size()) < count; ++trial) {
        V p{float(rng.next(731)) - 365, float(rng.next(471)) - 235};
        float r = 65 + float(rng.next(39));
        if (boundary(p, r + 18) > 1 || len(p - V{-435, 0}) < r + 65)
            continue;
        if (std::none_of(result.pools.begin(), result.pools.end(),
                         [&](Pool b) { return len(p - b.p) < r + b.r + 48; }))
            result.pools.push_back({p, r});
    }
    return result;
}
Island generate(unsigned seed, int level) {
    return makeIsland(seed, level, biomeAt(level));
}
Island Game::preview(int n, Biome biome) const {
    Island result = makeIsland(routeSeed, n, biome);
    if (biome == Biome::Cloud) {
        // Leave clear ground at the approaches to all three launch pads.
        for (auto &pool : result.pools) {
            pool.p.x = std::min(pool.p.x, 296 - pool.r);
            pool.p = constrain(pool.p, pool.r + species[Quetz].r + 10);
        }
    }
    if (biome == Biome::Tundra) {
        // Keep an exit clear even for a sliding boss at the arena rim.
        for (auto &pool : result.pools)
            pool.p = constrain(pool.p, pool.r + species[King].r + 12);
    }
    if (biome == Biome::Tundra || biome == Biome::Cloud) {
        // The edge clearance above may have moved two circles together. Keep
        // the corridor between them wide enough to traverse on foot.
        auto &pools = result.pools;
        for (size_t i = 0; i < pools.size(); ++i) {
            const Pool p = pools[i];
            auto begin = pools.begin() + i + 1;
            pools.erase(
                std::remove_if(begin, pools.end(),
                               [p](const Pool &q) { return len(p.p - q.p) < p.r + q.r + 2 * body; }),
                pools.end());
        }
    }
    if (result.theme == 3)
        result.boss = nextBoss(biome);
    return result;
}
void Game::rollPaths() {
    if (island.biome == Biome::Desert) {
        paths.fill(Biome::Cloud);
        return;
    }
    Stream rng{island.terrain ^ 0x25d0ab22u};
    // Three choices at 60% weighting means 1.8 favored routes on average. Randomize
    // between one and two, then satisfy that quota within each history tier.
    int favoredLeft = rng.next(5) < 4 ? 2 : 1;
    int filled = 0;
    for (bool repeat : {false, true}) {
        std::array<Biome, biomeCount> options{};
        int count = 0;
        for (int i = 0; i < biomeCount; ++i) {
            auto b = Biome(i);
            if (b == island.biome || b == previous || b == Biome::Cloud || toured[i] != repeat)
                continue;
            options[count++] = b;
        }
        while (count && filled < 3) {
            bool wantFavored = favoredLeft > 0;
            std::array<int, biomeCount> picks{};
            int k = 0;
            for (int i = 0; i < count; ++i)
                if (favoredRoute(options[i]) == wantFavored)
                    picks[k++] = i;
            int which = k ? picks[rng.next(k)] : int(rng.next(count));
            auto choice = options[which];
            paths[filled++] = choice;
            favoredLeft -= favoredRoute(choice);
            options[which] = options[--count];
        }
    }
    for (int i = 2; i > 0; --i)
        std::swap(paths[i], paths[rng.next(i + 1)]);
}
void Game::crossBridge() {
    if (story()) {
        if (level >= storyLevels || (atFork() && lane != 1))
            return;
        if (atFork()) {
            previous = island.biome;
            ++visits[int(previous)];
            routeSeed = islandSeed(island.terrain, 2);
        }
        loadIsland(level, storyRoute[level / 5]);
        return;
    }
    Biome destination = island.biome;
    if (atFork()) {
        if (lane < 0)
            return;
        previous = island.biome;
        ++visits[int(previous)];
        destination = paths[lane];
        toured[int(previous)] = true;
        // Cloud is reached automatically after Desert. A tour ends when all
        // six bridge biomes have been completed, regardless of repeat fillers.
        if (std::all_of(toured.begin(), toured.begin() + int(Biome::Cloud), [](bool b) { return b; }))
            toured.fill(false);
        routeSeed = islandSeed(island.terrain, unsigned(lane + 1));
    }
    bool landed = dropping();
    loadIsland(level, destination);
    if (landed)
        descent = descentTicks;
}
void Game::group() {
    if (room == 3) {
        if (island.boss == Dinosaur::Pack) {
            for (int i = 0; i < 3; ++i) {
                spawn(Raptor, {i == 1 ? 374.f : 172.f, float((i - 1) * 222)}, arrivalTicks);
                auto &r = pack.back();
                r.kind = Dinosaur::Pack;
                r.rank = i;
                r.flank = i == 0 ? -1 : 1;
            }
        } else {
            V landing{island.boss == Dinosaur::Quetzal ? 342.f : 228.f, 0};
            if (island.biome == Biome::Volcano) {
                // The landing and roar must read in front of the steam.
                for (V option : {landing, V{246, 135}, V{155, 221}, V{42, 248}, V{-78, 265}}) {
                    bool visible = true;
                    for (auto vent : island.pools)
                        if (std::abs(option.x - vent.p.x) < vent.r + 100 && option.y < vent.p.y + vent.r)
                            visible = false;
                    landing = option;
                    if (visible)
                        break;
                }
            }
            spawn(King, landing, arrivalTicks);
        }
        for (auto &e : pack)
            bossMaxHP += e.hp;
        return;
    }
    Stream rng{island.terrain ^ (0xabe31u + unsigned(wave) * 5147u)};
    int count = level == 1   ? 2
                : level == 2 ? 3
                             : 2 + int(rng.next(2)) + int(level >= 7 && (level < 11 || level > 14)) +
                                   int(level >= 18);
    // Keep the new rolls independent of the native wave's formation and upgrade stream.
    Stream reinforcements{island.terrain ^ (0xf1f7d11u + unsigned(wave) * 761u)};
    std::vector<Dinosaur> unlocked;
    for (int i = 1; i < int(Dinosaur::Count); ++i)
        if (eligible(Dinosaur(i)))
            unlocked.push_back(Dinosaur(i));
    Dinosaur veteran = Dinosaur::Breakwater;
    if (!unlocked.empty() && reinforcements.next(100) < 30)
        veteran = unlocked[reinforcements.next(unsigned(unlocked.size()))];
    bool elite = level >= 6 && ((wave == 0 && level % 5 == 1) || reinforcements.next(100) < 44);
    int ranged = 0, heavy = 0;
    auto roster = natives[int(island.biome)];
    auto shoots = [](Species s) {
        return s == Gull || s == Pipe || s == Dilo || s == Cryo || s == Sail || s == Ovi || s == Rhampho;
    };
    float start = rng.next(360) * rad;
    for (int i = 0; i < count; ++i) {
        unsigned pick =
            i == 0 && wave == 0 ? unsigned((level - 1) % 5 + (level <= 4 ? 3 : 0)) % 4 : rng.next(4);
        Species type = roster[pick];
        for (int attempt = 0; attempt < 4; ++attempt) {
            bool duplicate = i && pack.back().type == type;
            if (!duplicate && !(shoots(type) && ranged >= (level < 7 ? 1 : 2)) &&
                !(type == Ram && heavy) && !(type == Cryo && ranged && level < 16))
                break;
            type = roster[(++pick) % 4];
        }
        if (level == 1)
            type = Reed;
        if (elite && i == 0)
            type = hunters[int(island.biome)];
        bool returning =
            veteran != Dinosaur::Breakwater && i >= count - (veteran == Dinosaur::Pack ? 2 : 1);
        if (returning)
            type = veteran == Dinosaur::Pack ? Raptor : King;
        ranged += shoots(type);
        heavy += type == Ram;
        float angle = start + i * (2 * pi / count) + (float(rng.next(40)) - 20) * rad;
        V v = dir(angle) * (1.f - rng.next(19) * .01f);
        spawn(type, {v.x * 436, v.y * 301}, (level == 1 ? 116 : 53) + i * 23,
              returning ? veteran : Dinosaur::Breakwater);
        if (type == Raptor)
            pack.back().rank = count - 1 - i;
        pack.back().flank = (i % 2 ? 1 : -1) * (wave % 2 ? 1 : -1);
    }
}
void Game::rewards() {
    stage = Stage::Choice;
    score.chain = 0;
    score.last = -500;
    h.hp = std::min(h.maxHP, h.hp + 2 + mend + (room == 3 ? 8 : 0));
    Stream rng{island.terrain ^ 0xd12a14bu};
    std::vector<Gift> gifts;
    for (auto gift : {Heart, Ward, Edge, Fleet, Reach, Mending, Knockback, Heal}) {
        if (gift == Heal && h.hp > h.maxHP - 6)
            continue;
        if (buffAmount(gift) > 0)
            gifts.push_back(gift);
    }
    auto take = [&] {
        auto i = rng.next(unsigned(gifts.size()));
        Gift gift = gifts[i];
        gifts.erase(gifts.begin() + i);
        return gift;
    };
    offer = {take(), take()};
    abilityOffer = Ability::Empty;
    // Consume the same roll on boss levels to keep seeded ability selection stable.
    const unsigned chance = room == 3 ? 100 : rewardsFor(island.biome).abilityPercent;
    if (rng.next(100) < chance) {
        std::vector<Ability> options;
        for (int i = 1; i < int(Ability::Count); ++i)
            if (!equipped(Ability(i)) && Ability(i) != lastOffer)
                options.push_back(Ability(i));
        lastOffer = abilityOffer = options[rng.next(unsigned(options.size()))];
        offer[1] = None;
    }
}
// Show and grant the same value even when the final stack hits a cap.
int Game::buffAmount(Gift gift) const {
    const int amount = cards[gift].amount[int(tierFor(island.biome))];
    switch (gift) {
    case Heal: return std::min(amount, h.maxHP - h.hp);
    case Edge: return std::min(amount, 24 - bonusDamage);
    case Reach: return std::min(amount, 48 - extraReach);
    case Fleet: return std::min(amount, 25 - speedBonus);
    case Mending: return std::min(amount, 4 - mend);
    case Knockback: return std::min(amount, 100 - knockbackBonus);
    default: return amount;
    }
}
void Game::upgrade(Gift gift) {
    const int amount = buffAmount(gift);
    switch (gift) {
    case Heal: h.hp += amount; break;
    case Heart:
        h.maxHP += amount;
        h.hp = std::min(h.maxHP, h.hp + heartHeal[int(tierFor(island.biome))]);
        break;
    case Ward: h.shield += amount; break;
    case Edge: bonusDamage += amount; break;
    case Reach: extraReach += amount; break;
    case Fleet: speedBonus += amount; break;
    case Mending: mend += amount; break;
    case Knockback: knockbackBonus += amount; break;
    default: break;
    }
}
void Game::swapSlots(int a, int b) {
    if (a >= 0 && b >= 0 && a < 3 && b < 3)
        std::swap(slots[a], slots[b]);
}
void Game::abilities(Input &in) {
    std::array pressed{in.dodge, in.guard, in.line};
    in.dodge = in.guard = in.line = false;
    if (spear.out)
        in.press = in.release = false;
    for (int i = 0; i < 3; ++i) {
        auto a = slots[i];
        if (!pressed[i] || a == Ability::Empty)
            continue;
        if (a == Ability::Dash) {
            in.dodge = true;
            continue;
        }
        if (a == Ability::Cord) {
            in.line = true;
            continue;
        }
        if (spear.out && a != Ability::Absorb)
            continue;
        if (a == Ability::Deflect) {
            in.guard = true;
            continue;
        }
        if (a == Ability::Jump && h.action == Action::Jumping) {
            h.diveHeight = h.height();
            h.lock = unit(in.aim, h.aim);
            h.diveTarget = h.landing(h.lock, in.aimDistance);
            h.action = Action::Diving;
            h.age = 0;
            h.vel = {};
            emit(Swipe, h.p, h.lock);
            break;
        }
        if (h.cooldown(a) || (h.action != Action::Free && h.action != Action::Raise))
            continue;
        h.cool[int(a)] = skill(a).cooldown;
        h.combo = h.comboLeft = h.riposte = 0;
        h.age = 0;
        h.lock = unit(in.aim, h.aim);
        h.aim = h.lock;
        in.press = in.release = in.dodge = in.guard = false;
        if (a == Ability::Spin) {
            strike(Spin);
            h.age = 0;
        }
        if (a == Ability::Throw) {
            h.action = Action::Free;
            spear = {h.p, h.p, h.lock, true, true};
            emit(Heavy, h.p, h.lock);
        }
        if (a == Ability::Absorb) {
            h.action = Action::Absorbing;
            emit(DrawIn, h.p);
        }
        if (a == Ability::Jump) {
            h.action = Action::Jumping;
            emit(Splash, h.p, -h.lock);
        }
        if (a == Ability::Block) {
            h.action = Action::Blocking;
            emit(Click, h.p, h.lock);
        }
        if (a == Ability::Parry) {
            h.action = Action::Parrying;
            emit(Swipe, h.p, h.lock);
        }
        break;
    }
}
} // namespace salt
