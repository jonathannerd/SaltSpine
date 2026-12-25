#include "game.hpp"
namespace salt {
bool Game::inPool(V p) const {
    if (island.biome == Biome::Volcano && !steaming())
        return false;
    for (auto pool : island.pools)
        if (len(p - pool.p) < pool.r)
            return true;
    return false;
}
bool Game::blocked(V from, V to) const {
    if (!steaming())
        return false;
    for (const Pool &vent : island.pools)
        if (segment(from, to, vent.p) <= vent.r)
            return true;
    return false;
}
void Game::slide(Glide &glide, V before, V &after, bool airborne) const {
    if (island.biome != Biome::Tundra || airborne) {
        glide = {};
        return;
    }
    // Remember the actual entry displacement, including a lunge or knockback.
    if (glide.active() && inPool(before))
        after = before + glide.delta;
    if (!inPool(after))
        glide = {};
    else if (!glide.active())
        glide.delta = after - before;
}
void Game::sand(V &p) const {
    for (const Pool &pit : island.pools) {
        V inward = pit.p - p;
        float r = len(inward);
        if (r < pit.r)
            p += unit(inward, {}) * std::min(r, step * sandPull);
    }
}
// Keep a little room at the edge so a landing never goes straight back into a hole.
static bool overVoid(const Island &island, V p, Footing &ground) {
    bool clear = true, gap = false;
    for (auto &pit : island.pools) {
        float distance = len(p - pit.p) - pit.r;
        clear &= distance > 9;
        gap |= distance < 0;
    }
    if (clear)
        ground.safe = p;
    if (ground.grace > 0)
        --ground.grace;
    return gap && !ground.grace;
}
void Game::playerTerrain() {
    if (h.airborne())
        return;
    if (island.biome == Biome::Desert)
        sand(h.p);
    if (island.biome != Biome::Cloud)
        return;
    auto &ground = h.ground;
    if (ground.fall) {
        if (!--ground.fall) {
            h.p = h.prev = ground.safe;
            ground.grace = h.inv = landingGrace;
            emit(Splash, h.p);
        }
        return;
    }
    if (!overVoid(island, h.p, ground))
        return;
    h.vel = {};
    h.action = Action::Free;
    h.age = h.combo = h.riposte = 0;
    h.buffered = h.released = false;
    resetLine();
    ground.fall = fallTicks;
    h.hp = std::max(0, h.hp - pitDamage);
    pitLoss = !h.hp;
    harmed = true;
    score.chain = 0;
    emit(Ouch, h.p, {0, 1}, 4);
}
// A leap is airborne until the last five ticks. Test only its landing runout.
bool Game::gapAhead(const Enemy &e, V target, bool leap) const {
    if (island.biome != Biome::Cloud || e.flyer())
        return false;
    V start = leap ? mix(target, e.p, 5.f / patterns[Leap].active) : e.p;
    for (int i = 0; i < int(island.pools.size()); ++i) {
        auto &pit = island.pools[i];
        if (!leap && dot(start - pit.p, target - start) >= 0)
            continue;
        if (segment(start, target, pit.p) < pit.r + (i == e.lastGap ? 10.f : 3.f))
            return true;
    }
    return false;
}
// Follow the nearest obstructing rim along its tangent. Project only the
// intended step, so a spear hit can still knock a ground animal into a gap.
V Game::navigate(const Enemy &e, V desired) const {
    if (island.biome != Biome::Cloud && !steaming())
        return desired;
    V heading = unit(desired, {});
    float closest = 1e6f;
    V steer = desired;
    for (int i = 0; i < int(island.pools.size()); ++i) {
        const auto &pit = island.pools[i];
        V n = e.p - pit.p;
        float distance = len(n);
        V outward = unit(n, perp(e.face) * e.flank);
        if (distance < pit.r) {
            if (steaming())
                return outward;
            continue;
        }
        float radius = pit.r + (i == e.lastGap ? 21.f : 12.f);
        float along = -dot(n, heading);
        if (along <= 0 || along >= closest || segment(e.p, e.p + heading * 235, pit.p) >= radius)
            continue;
        closest = along;
        V tangent = perp(outward);
        float bias = dot(tangent, heading);
        if (std::abs(bias) < .001f ? e.flank < 0 : bias < 0)
            tangent = -tangent;
        float ratio = sat(radius / distance);
        // Near the rim steer slightly outwards, then rejoin a clear line.
        float radial = distance < radius ? std::min(.55f, (radius - distance) * .07f)
                                         : -std::sqrt(std::max(0.f, 1 - ratio * ratio));
        steer = tangent * ratio + outward * radial;
        if (boundary(e.p + unit(steer) * 25, e.radius()) >= 1)
            steer = -tangent * ratio + outward * radial;
    }
    return steer;
}
void Game::creatureTerrain(Enemy &e) {
    if (e.hp <= 0 || e.arriving())
        return;
    if (island.biome == Biome::Desert && !e.flyer() && !e.airborne())
        sand(e.p);
    if (island.biome != Biome::Cloud)
        return;
    if (e.flyer()) {
        // Keep flying through a pass. A landing inside a gap becomes a short
        // non-attacking flight to the lip, with no teleport or idle over the void.
        if (!e.clearingGap && e.mode == Mode::Commit && e.move == Dive && e.age < e.duration)
            return;
        e.clearingGap = false;
        for (auto pit : island.pools) {
            V n = e.p - pit.p;
            if (len(n) >= pit.r)
                continue;
            V outward = unit(n, e.face);
            e.p = constrain(e.p + outward * std::min(8.f, pit.r + 3 - len(n)), e.radius());
            e.clearingGap = inPool(e.p);
            if (e.clearingGap) {
                e.face = outward;
                if (e.mode == Mode::Commit)
                    e.state(Mode::Rest, patterns[e.move].rest);
            }
            break;
        }
        return;
    }
    auto &ground = e.ground;
    if (ground.fall) {
        if (!--ground.fall) {
            e.p = e.prev = ground.safe;
            e.state(Mode::Down, 24);
            ground.grace = landingGrace;
            emit(Splash, e.p);
        }
        return;
    }
    if (e.airborne() || !overVoid(island, e.p, ground))
        return;
    for (int i = 0; i < int(island.pools.size()); ++i)
        if (len(e.p - island.pools[i].p) < island.pools[i].r)
            e.lastGap = i;
    hurt(e, pitDamage, {}, false, true);
    if (e.hp > 0) {
        e.state(Mode::Down, fallTicks);
        ground.fall = fallTicks;
        e.grace = 0;
    }
}
} // namespace salt
