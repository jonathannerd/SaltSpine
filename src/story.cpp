#include "game.hpp"

namespace salt {
void Game::shipwreck() {
    // The survivor lands on the west beach. Use the normal weapon pickup and
    // empty-handed combat rules so an attack can never precede the pickup.
    h.p = h.prev = h.ground.safe = {-414, 0};
    h.aim = {1, 0};
    spear.p = spear.prev = {408, 0};
    spear.aim = unit({-.35f, 1});
    spear.out = spear.stranded = true;
    std::erase_if(island.pools, [&](auto pool) { return len(pool.p - spear.p) < pool.r + 42; });
    for (V position : {V{-153, -121}, V{10, 119}}) {
        spawn(Reed, position);
        auto &dino = pack.back();
        dino.reef = true;
        dino.state(Mode::Approach);
    }
}

void Game::playScene(bool skip) {
    // Scenes advance on the simulation clock, without advancing the hunt or AI.
    if (stage == Stage::Opening) {
        if (skip || timer >= openingTicks) {
            stage = Stage::Fight;
            timer = 0;
            emit(Splash, h.p);
            return;
        }
        if (timer == 7 * hz || timer == 10 * hz)
            emit(Drum, {});
        if (timer == 13 * hz)
            emit(Crash, {});
        if (timer == 17 * hz || timer == 23 * hz)
            emit(Splash, {});
    } else if (skip || timer >= rescueTicks) {
        stage = Stage::Won;
        timer = 0;
        emit(Win, {});
    } else if (timer == 4 * hz)
        emit(Plant, {});
    else if (timer == 6 * hz)
        emit(Swipe, {});
    else if (timer == 12 * hz)
        emit(Thump, {});
}
} // namespace salt
