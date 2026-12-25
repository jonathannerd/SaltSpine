#include "music.hpp"
#include <algorithm>
#include <cmath>
namespace salt {
namespace {
enum Instrument { Marimba, ReedPipe, Bell, Brass, Lute, Strings, Bass, Drum, Snare, Shaker, Tom };
struct Song {
    int tempo, tonic, lead;
    std::array<int, 7> scale;   // Semitones from the tonic
    std::array<int, 8> chords;  // Scale degrees, one per bar
    std::array<int, 16> melody; // Two-bar call, in eighths. Zero rests.
    std::array<int, 8> reply;
    unsigned kick, backbeat, hat;
};
constexpr std::array<Song, biomeCount + 1> scores{
    {// Beach • syncopated wooden keys
     {104,
      62,
      Marimba,
      {0, 2, 4, 7, 9, 11, 12},
      {1, 1, 4, 3, 1, 5, 3, 4},
      {3, 0, 4, 5, 0, 4, 2, 0, 1, 0, 3, 0, 2, 1, 0, 0},
      {4, 3, 2, 0, 1, 2, 0, 3},
      0x0441,
      0x1010,
      0x4444},
     // Jungle • interlocking flute and hand drums
     {121,
      60,
      ReedPipe,
      {0, 2, 3, 5, 7, 9, 10},
      {1, 4, 1, 7, 3, 4, 6, 7},
      {5, 0, 3, 4, 0, 1, 0, 3, 5, 6, 0, 5, 4, 0, 0, 0},
      {1, 3, 5, 0, 6, 5, 4, 0},
      0x0929,
      0x1080,
      0xaaaa},
     // Tundra • long glass over open fifths
     {81,
      64,
      Bell,
      {0, 2, 3, 5, 7, 8, 10},
      {1, 6, 3, 7, 4, 1, 6, 5},
      {8, 0, 0, 5, 0, 0, 3, 0, 4, 0, 2, 0, 0, 0, 0, 0},
      {5, 0, 0, 6, 0, 5, 0, 0},
      0x0101,
      0x1000,
      0x4040},
     // Volcano • low brass and off-beat iron
     {134,
      55,
      Brass,
      {0, 1, 3, 5, 7, 8, 10},
      {1, 1, 2, 4, 1, 6, 5, 2},
      {1, 0, 1, 2, 0, 1, 0, 5, 4, 0, 3, 2, 0, 0, 1, 0},
      {5, 4, 0, 3, 2, 0, 1, 0},
      0x0949,
      0x1010,
      0x5555},
     // Swamp • low answering reeds, displaced snare
     {94,
      57,
      ReedPipe,
      {0, 2, 3, 5, 7, 8, 10},
      {1, 3, 4, 1, 6, 4, 7, 5},
      {0, 3, 4, 0, 5, 0, 3, 0, 0, 2, 0, 1, 0, 0, 0, 0},
      {0, 5, 0, 4, 3, 0, 1, 0},
      0x0501,
      0x1040,
      0x4242},
     // Desert • plucked strings in Phrygian dominant
     {112,
      62,
      Lute,
      {0, 1, 4, 5, 7, 8, 10},
      {1, 2, 1, 4, 6, 5, 2, 1},
      {1, 2, 3, 0, 4, 3, 2, 0, 5, 6, 5, 4, 0, 3, 2, 1},
      {5, 4, 3, 0, 2, 3, 0, 1},
      0x0921,
      0x1040,
      0x9292},
     // Cloud • floating lydian harp with a bell response
     {99,
      65,
      Bell,
      {0, 2, 4, 6, 7, 9, 11},
      {1, 2, 5, 6, 3, 2, 5, 1},
      {3, 5, 0, 8, 0, 0, 6, 5, 4, 0, 3, 0, 2, 0, 0, 0},
      {6, 0, 5, 0, 3, 5, 8, 0},
      0x0401,
      0x1010,
      0x4444},
     // Boss • sixteenth-note string ostinato, brass calls and double kicks
     {166,
      57,
      Brass,
      {0, 2, 3, 5, 7, 8, 11},
      {1, 1, 6, 4, 1, 3, 6, 5},
      {8, 0, 5, 8, 0, 7, 5, 0, 4, 5, 6, 0, 5, 4, 3, 2},
      {1, 5, 0, 8, 7, 0, 8, 0},
      0x4545,
      0x1010,
      0x5555}}};
constexpr float tau = 6.28318530718f;
} // namespace
void Orchestra::play(int tone, int pitch, float seconds, float gain) {
    for (auto &v : voices) {
        if (v.age < v.end)
            continue;
        float frequency = 440 * std::exp2((pitch - 69) / 12.f);
        float attack = tone == Strings ? .16f : tone == ReedPipe || tone == Brass ? .025f : .003f;
        float fall = tone == Strings                     ? .5f
                     : tone == Brass || tone == ReedPipe ? 1.3f
                     : tone == Bass                      ? 2.f
                                                         : 4.5f;
        v = {tone,
             0,
             int(seconds * rate),
             0,
             tau * frequency / rate,
             gain,
             std::exp(-fall / (seconds * rate)),
             1 / (attack * rate)};
        break;
    }
}
void Orchestra::sequence(bool furious) {
    const Song &s = scores[current];
    bool boss = current == bossSong;
    int bar = stepIndex / 16, i = stepIndex % 16;
    int bpm = s.tempo + (boss && furious ? 16 : 0);
    remaining = std::lround(15.f * rate / bpm);
    float beat = remaining * 4.f / rate;
    int root = s.chords[bar % 8] - 1;
    auto key = [&](int d) { return s.tonic + s.scale[d % 7] + 12 * (d / 7); };
    int harmony = key(root);
    if (i == 0) {
        for (int d : {0, 2, 4})
            play(Strings, key(root + d) - 12, beat * 4.35f, boss ? .09f : .073f);
    }
    if (i == 0 || i == 10 || (boss && i % 4 == 0) || (current == 1 && i == 6))
        play(Bass, (i == 10 ? key(root + 4) : harmony) - 24, beat * (boss ? .95f : 1.9f), .28f);
    if (i % 2 == 0) {
        int note = bar % 4 == 3 ? s.reply[i / 2] : s.melody[(bar % 2) * 8 + i / 2];
        if (note) {
            int pitch = key(note - 1 + ((bar % 8 >= 4 && bar % 8 < 7) ? 2 : 0));
            int instrument = (bar % 8 == 3 && !boss) ? Marimba : s.lead;
            if (bar >= 8 && !boss && bar % 2 == 1)
                instrument = current == 6 ? Lute : Bell;
            play(instrument, pitch, beat * (instrument == Bell ? 2.8f : .91f), boss ? .23f : .207f);
            if (boss && (furious || bar >= 8))
                play(Lute, pitch + 12, beat * .63f, .12f);
        }
    }
    if (boss || (current == 6 && i % 2 == 0) || (current == 5 && i % 4 == 3) ||
        (i % 4 == 2 && bar % 4 != 3)) {
        int offset = std::array{0, 4, 2, 4, 0, 4, 7, 4}[(boss ? i : i / 2) % 8];
        int tone = current == 1 ? Marimba : current == 2 ? Bell : Lute;
        play(tone, key(root + offset) - 12, beat * (boss ? .38f : 1.56f), boss ? .20f : .088f);
    }
    auto on = [&](unsigned pattern) { return (pattern >> i) & 1u; };
    if (on(s.kick) || (boss && furious && i % 4 == 3))
        play(Drum, 36, .285f, boss ? .49f : .32f);
    if (on(s.backbeat))
        play(current == 1 || current == 5 ? Tom : Snare, 49, .18f, boss ? .235f : .134f);
    if (on(s.hat) || (boss && furious))
        play(Shaker, 87, .073f, i % 2 ? .042f : .069f);
    if ((bar % 4 == 3 && i >= 12 && (i % 2 == 0 || boss)) || (current == 1 && (i == 3 || i == 13)))
        play(Tom, 54 - i, .22f, .23f);
    stepIndex = (stepIndex + 1) % 256;
}
float Orchestra::mix() {
    float sum = 0;
    noise = 1664525u * noise + 1013904223u;
    float hiss = float(noise >> 8) / 8388608.f - 1;
    for (auto &v : voices) {
        if (v.age >= v.end)
            continue;
        float x = v.phase, a = std::sin(x);
        float t = float(v.age) / rate;
        switch (v.tone) {
        case Marimba: a += .39f * std::sin(4.01f * x) + .13f * std::sin(6 * x); break;
        case ReedPipe:
            a = std::sin(x + .13f * std::sin(34 * t)) + .19f * std::sin(2 * x) + .034f * hiss;
            break;
        case Bell: a += .37f * std::sin(2.01f * x) + .19f * std::sin(4.03f * x); break;
        case Brass: a += .48f * std::sin(2 * x) + .26f * std::sin(3 * x) + .19f * std::sin(4 * x); break;
        case Lute:
            a += .43f * std::sin(2 * x) + .28f * std::sin(3.01f * x) + .17f * std::sin(5 * x);
            break;
        case Strings: a = .57f * a + .47f * std::sin(1.004f * x) + .21f * std::sin(2 * x); break;
        case Bass: a += .27f * std::sin(2 * x); break;
        case Drum: a = std::sin(x * .8f + 14 * (1 - std::exp(-56 * t))); break;
        case Snare: a = .88f * hiss + .29f * a; break;
        case Shaker: a = hiss; break;
        case Tom: a = std::sin(x + 5 * (1 - std::exp(-34 * t))) + .14f * hiss; break;
        }
        sum += a * v.volume * std::min(1.f, v.age * v.attack) * std::min(1.f, (v.end - v.age) / 356.f);
        v.phase += v.delta;
        v.volume *= v.decay;
        ++v.age;
    }
    return sum;
}
void Orchestra::render(std::span<short> samples, int song, bool furious, float gain) {
    for (short &sample : samples) {
        if (current != song && level <= .0001f) {
            current = song;
            remaining = stepIndex = 0;
            voices = {};
        }
        float target = song == current ? gain : 0;
        level += std::clamp(target - level, -.00025f, .00016f);
        if (!remaining)
            sequence(furious);
        --remaining;
        sample = short(24400 * std::tanh(mix()) * level);
    }
}
} // namespace salt
