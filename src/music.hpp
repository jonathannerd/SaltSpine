#pragma once
#include "balance.hpp"
#include <span>
namespace salt {
constexpr int rate = 32000;
constexpr int bossSong = biomeCount;
// Sample-clocked music. The game and the offline trailer use the same mixer.
class Orchestra {
    struct Voice {
        int tone = 0, age = 0, end = 0;
        float phase = 0, delta = 0, volume = 0, decay = 0, attack = 0;
    };
    std::array<Voice, 32> voices{};
    unsigned noise = 171;
    int current = -1, stepIndex = 0, remaining = 0;
    float level = 0;
    void play(int timbre, int pitch, float duration, float gain);
    void sequence(bool furious);
    float mix();

  public:
    void render(std::span<short> samples, int song, bool furious = false, float gain = 1);
};
} // namespace salt
