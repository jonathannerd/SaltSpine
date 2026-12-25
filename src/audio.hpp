#pragma once
#include "game.hpp"
#include "music.hpp"
#include "raylib.h"
#include "save.hpp"
namespace salt {
std::vector<short> soundSamples(Cue c);
struct Audio {
    Sound samples[CueCount]{};
    bool active = false;
    Orchestra orchestra;
    AudioStream stream{};
    static constexpr int frames = 2048;
    void init();
    void play(Cue c, float pos = 0, float pitch = 1);
    void sync(const Save &save);
    void update(float dt, const Game &g, bool combat);
    void reset();
    void close();
};
} // namespace salt
