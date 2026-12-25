#include "audio.hpp"
#include <string>
#include <vector>
namespace salt {
static std::vector<short> synth(Cue c) {
    float duration = c == Crash                                                         ? 1.06f
                     : c == Surf                                                         ? 7.5f
                     : c == Win || c == Fail                                             ? 2.2f
                     : c == Roar                                                         ? 1.12f
                     : c == Heavy || c == Snap || c == Pick || c == Double || c == Parry ? .68f
                                                                                         : .36f;
    std::vector<short> data(int(duration * rate));
    unsigned rng = 0x2903u + unsigned(c) * 702401;
    float low = 0, high = 0, bass = 0, phase = 0;
    for (int i = 0; i < int(data.size()); ++i) {
        float t = i / float(rate), u = t / duration;
        rng = 1664525 * rng + 1013904223;
        float noise = float(rng >> 8) / 8388608.f - 1;
        low += .054f * (noise - low);
        high += .28f * (noise - high);
        bass += .009f * (noise - bass);
        auto tone = [&](float f) { return std::sin(2 * pi * t * f); };
        auto pluck = [&](float f, float delay) {
            float x = t - delay;
            if (x <= 0)
                return 0.f;
            float a = x * 2 * pi * f;
            return (std::sin(a) + .28f * std::sin(2.002f * a) * std::exp(-17 * x) +
                    .13f * std::sin(3.01f * a) * std::exp(-42 * x)) *
                   std::exp(-6 * x) * sat(230 * x);
        };
        auto body = [&](float frequency, float drop) {
            return std::sin(2 * pi * (frequency * t + drop * (1 - std::exp(-42 * t))));
        };
        float v = 0;
        switch (c) {
        case Surf: {
            float swell = .58f + .28f * tone(.27f) + .13f * tone(.53f);
            v = (bass * .92f + low * .26f + high * .043f) * swell;
            // A low drone and distant marimba above the moving hiss.
            float fade = sat(2 * u * 4) * sat(4 * (1 - u));
            v += fade * (tone(98) * .069f + tone(147) * .034f + tone(196.3f) * .026f);
            float notes[] = {293.66f, 392, 440, 587.33f, 392, 329.63f, 293.66f, 196};
            for (int j = 0; j < 8; ++j) {
                float delay = .2f + j * .86f + (j % 3 == 1 ? .35f : 0);
                v += pluck(notes[j], delay) * .27f + pluck(notes[j], delay + .27f) * .059f;
            }
            break;
        }
        case SpearDrop:
            v = .64f * pluck(1281, 0) + .37f * pluck(1927, .007f) +
                .37f * pluck(641, .105f) + .49f * low * std::exp(-21 * t);
            break;
        case Thump:
        case Crash: {
            bool heavy = c == Crash;
            v = body(heavy ? 51.f : 91.f, 2.1f) * std::exp(-(heavy ? 6 : 23) * t) * .87f +
                high * .69f * std::exp(-32 * t);
            if (heavy)
                v += (low * 2.5f + bass * 3.4f) * std::exp(-3.6f * t) +
                     .25f * body(92, 1.4f) * std::exp(-9 * t);
            break;
        }
        case Beat:
        case Drum: {
            float hz0 = c == Beat ? 172 : 79;
            v = body(hz0, 1.9f) * .77f * std::exp(-u * 4) +
                (.29f * tone(hz0 * 1.56f) + high * .48f) * std::exp(-u * 15);
            break;
        }
        case Swipe:
        case Heavy: {
            float durationScale = c == Heavy ? 7 : 10;
            float whoosh = sat(t * 35) * std::exp(-t * durationScale);
            phase += 2 * pi * (175 + 950 * std::exp(-20 * t) + 95 * low) / rate;
            v = whoosh * (.53f * (high - low) + low * 1.47f + .14f * std::sin(phase));
            if (c == Heavy)
                v += .49f * body(69, 3) * std::exp(-14 * t) + .13f * pluck(784, .045f);
            break;
        }
        case DrawIn:
            phase += 2 * pi * (315 + 550 * u * u) / rate;
            v = (.16f * std::sin(phase) + .43f * low) * std::sin(pi * u);
            break;
        case Absorbed:
            v = .55f * pluck(587, 0) + .44f * pluck(880, .048f) + .36f * pluck(1175, .108f);
            break;
        case Splash:
        case Break:
            v = (low + .17f * high) * std::exp(-12 * t) * sat(87 * t);
            v += .18f * pluck(600, .015f) + .12f * pluck(900, .064f);
            break;
        case Flesh:
        case Kill:
        case Ouch:
        case Plant: {
            float f = c == Ouch ? 60 : c == Plant ? 133 : 89;
            v = (body(f, 2.75f) * .9f + .47f * low) * std::exp(-17 * t) +
                (.62f * high + .33f * tone(830)) * std::exp(-76 * t);
            if (c == Kill)
                v += pluck(1175, .031f) * .26f + pluck(587, .048f) * .35f;
            break;
        }
        case Roar: {
            // A gliding fundamental, noisy upper resonances and a lower growl.
            float throat = std::sin(pi * std::pow(u, .57f));
            float pitch = 53 + 54 * throat + 4 * tone(13) + low * 24;
            phase += 2 * pi * pitch / rate;
            float grit = .65f + .21f * tone(24) + .16f * tone(41);
            float growl =
                .54f * std::sin(phase) + .44f * std::sin(.5f * phase) + .32f * std::sin(phase * 2.03f);
            float voice = .33f * std::sin(phase * 3 + .6f * tone(29)) + .19f * std::sin(5 * phase);
            v = (growl + voice + low * 1.62f + high * .28f) * grit * sat(t * 26) *
                std::sqrt(std::max(0.f, throat)) * 1.52f;
            break;
        }
        case Hiss:
        case Snort:
        case Whistle: {
            float f = c == Hiss ? 312 : c == Whistle ? 733 : 105;
            phase +=
                2 * pi * (f * (.82f + .4f * std::sin(pi * u) + .084f * tone(9)) + noise * 72) / rate;
            float rasp = c == Whistle ? .09f : .21f;
            v = (std::sin(phase) + .4f * std::sin(phase * 2.12f)) * (.23f + rasp * tone(27)) +
                low * rasp * 2 + high * (c == Hiss ? .34f : .1f);
            v *= std::sin(pi * std::sqrt(u)) * .83f;
            break;
        }
        case Win:
        case Fail: {
            float notes[] = {196, 293.66f, 392, 493.88f, 587.33f, 784};
            for (int j = 0; j < 6; ++j) {
                float f = c == Win ? notes[j] : notes[5 - j] * .5f;
                v += pluck(f, .19f * j) * .56f + pluck(f * .5f, .19f * j + .036f) * .37f;
            }
            break;
        }
        case Armor:
        case Parry:
        case Perfect:
        case Click:
            v = .6f * pluck(c == Armor ? 383 : 1175, 0) + .39f * pluck(c == Armor ? 883 : 1760, .014f) +
                high * .43f * std::exp(-u * 18);
            if (c == Click)
                v *= .24f;
            if (c == Parry)
                v += .45f * pluck(587, .061f) + .18f * pluck(2350, .09f);
            break;
        default:
            v = .47f * pluck(c == Pearl ? 523 : 392, 0) + .27f * pluck(784, .035f);
            if (c == Double || c == Pick || c == Snap)
                v += .41f * pluck(1175, .082f);
            if (c == Double)
                v += .56f * pluck(1568, .156f);
            break;
        }
        float envelope = sat(t * 500) * sat((duration - t) * 35);
        data[i] = static_cast<short>(11500 * std::tanh(v) * envelope);
    }
    return data;
}
std::vector<short> soundSamples(Cue c) {
    if (c != LowHealth && !isCall(c))
        return synth(c);
    auto base = std::string(GetApplicationDirectory());
    if (!DirectoryExists((base + "assets").c_str()))
        base += "../Resources/";
    auto file = c == LowHealth ? "health.wav" : c == Bellow ? "bellow.wav"
                : c == Screech ? "screech.wav" : "roar.wav";
    Wave wave = LoadWave((base + "assets/" + file).c_str());
    if (!IsWaveValid(wave))
        return c == LowHealth ? std::vector<short>(rate / 10) : synth(Roar);
    if (wave.sampleRate != rate || wave.sampleSize != 16 || wave.channels != 1)
        WaveFormat(&wave, rate, 16, 1);
    const auto *pcm = static_cast<const short *>(wave.data);
    std::vector<short> data(pcm, pcm + wave.frameCount);
    UnloadWave(wave);
    return data;
}
void Audio::init() {
    InitAudioDevice();
    active = IsAudioDeviceReady();
    if (active) {
        SetAudioStreamBufferSizeDefault(frames);
        stream = LoadAudioStream(rate, 16, 1);
        if (IsAudioStreamValid(stream))
            PlayAudioStream(stream);
    }
    if (active)
        for (int i = 0; i < CueCount; ++i) {
            auto data = soundSamples(Cue(i));
            samples[i] =
                LoadSoundFromWave({static_cast<unsigned>(data.size()), rate, 16, 1, data.data()});
        }
}
void Audio::sync(const Save &s) {
    if (!active)
        return;
    if (IsAudioStreamValid(stream))
        SetAudioStreamVolume(stream, s.muted ? 0.f : s.master * s.music * .0001f);
    for (int i = 0; i < CueCount; ++i) {
        bool music = i == Beat || i == Drum || i == Surf;
        SetSoundVolume(samples[i], s.muted ? 0.f : s.master * (music ? s.music : s.effects) * .0001f);
    }
}
void Audio::play(Cue c, float pos, float pitch) {
    if (!active)
        return;
    int voices = 0;
    for (auto &s : samples)
        voices += IsSoundPlaying(s);
    if (voices >= 10 && c != Crash && c != LowHealth && !isCall(c) && c != Parry &&
        c != Absorbed && c != Win && c != Fail)
        return;
    if (c == Absorbed)
        StopSound(samples[DrawIn]);
    auto s = samples[c];
    SetSoundPitch(s, pitch);
    SetSoundPan(s, std::clamp(.5f - pos / 1900, .15f, .85f));
    PlaySound(s);
}
void Audio::update(float, const Game &g, bool combat) {
    if (!active)
        return;
    if (!g.needsHealthCue() && IsSoundPlaying(samples[LowHealth]))
        StopSound(samples[LowHealth]);
    if (g.island.biome == Biome::Beach && !IsSoundPlaying(samples[Surf]))
        play(Surf, 0, .97f);
    if (g.island.biome != Biome::Beach && IsSoundPlaying(samples[Surf]))
        StopSound(samples[Surf]);
    if (!IsAudioStreamValid(stream))
        return;
    bool boss = g.room == 3 && !g.pack.empty() && g.stage == Stage::Fight;
    bool furious = boss && g.pack.front().phase;
    while (IsAudioStreamProcessed(stream)) {
        std::array<short, frames> pcm;
        orchestra.render(pcm, boss ? bossSong : int(g.island.biome), furious, combat ? 1.f : .49f);
        UpdateAudioStream(stream, pcm.data(), frames);
    }
}
void Audio::reset() {
    if (active)
        for (auto s : samples)
            StopSound(s);
}
void Audio::close() {
    if (!active)
        return;
    for (auto s : samples)
        UnloadSound(s);
    if (IsAudioStreamValid(stream))
        UnloadAudioStream(stream);
    CloseAudioDevice();
}
} // namespace salt
