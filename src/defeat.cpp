#include "game.hpp"

namespace salt {
namespace {
// Distances are in projected world units. Delay is the fraction of the windup
// before the feet give way. Large bodies stay planted longer than sprinters.
struct Motion {
    float recoil, skid, pitch, tail, delay;
};
constexpr Motion motion(const Enemy &e) {
    using enum Dinosaur;
    switch (e.kind) {
    case Rex: return {15, 22, 12, 49, .51f};
    case Stego: return {7, 13, 6, 83, .42f};
    case Bronto: return {4, 10, 5, 46, .56f};
    case Spino: return {12, 29, 11, 65, .39f};
    case Trike: return {8, 18, 9, 34, .44f};
    case Pack: return {26.f + 3 * e.rank, 47, 16.f + e.rank * 3, 52, .37f};
    case Anky: return {3, 9, 4, 90, .6f};
    case Bary: return {15, 25, 13, 43, .46f};
    case Yuty: return {20, 32, 10, 58, .52f};
    case Carno: return {11, 45, 15, 39, .34f};
    case Styraco: return {10, 24, 8, 48, .51f};
    case Quetzal: return {47, 51, 18, 56, .28f};
    default: break;
    }
    switch (e.type) {
    case Reed: return {16, 32, 23, 27, .29f};
    case Pipe: return {10, 22, 14, 34, .38f};
    case Ram: return {4, 12, 6, 16, .54f};
    case Ptero: return {18, 32, 18, 31, .19f};
    case Gull: return {11, 42, 26, 19, .27f};
    case Dilo: return {12, 26, 21, 24, .4f};
    case Compy: return {25, 42, 31, 35, .2f};
    case Pachy: return {6, 21, 17, 18, .48f};
    case Cryo: return {16, 29, 22, 31, .37f};
    case Sail: return {5, 15, 9, 32, .43f};
    case Guan: return {20, 36, 24, 40, .26f};
    case Croc: return {3, 18, 6, 38, .51f};
    case Theri: return {10, 20, 15, 27, .54f};
    case Raptor: return {22, 39, 22, 41, .3f};
    case Utah: return {18, 38, 25, 38, .31f};
    case Kentro: return {4, 14, 8, 52, .5f};
    case Allo: return {9, 26, 15, 36, .43f};
    case Sucho: return {8, 22, 14, 47, .4f};
    case Proto: return {5, 19, 11, 19, .47f};
    case Ovi: return {18, 35, 26, 24, .35f};
    case Troodon: return {21, 40, 29, 33, .24f};
    case Archae: return {21, 35, 22, 33, .23f};
    case Rhampho: return {14, 28, 21, 42, .32f};
    case Quetz: return {35, 47, 14, 40, .25f};
    default: return {5, 13, 8, 22, .42f};
    }
}
} // namespace

DefeatPose Enemy::defeat(float alpha) const {
    if (mode != Mode::Dead)
        return {};
    auto m = motion(*this);
    float frame = std::max(0.f, age + alpha - 1);
    float t = sat(frame / impactTick()), after = sat((frame - impactTick()) / (duration - impactTick()));
    float fall = sat((t - m.delay) / (1 - m.delay));
    float recoil = std::sin(pi * std::sqrt(t)) * (1 - fall);
    float bounce = std::sin(pi * sat(after * 3.8f)) * (1 - after);
    float slide = sat(frame / (impactTick() * 1.35f));
    float sign = face.x < 0 ? -1.f : 1.f;
    float fold = fall * fall;
    V ground = project(deathPush) * (m.skid * slide * (2 - slide));
    V offset = ground;
    offset.y -= m.recoil * recoil + bounce * (finale() ? 7 : 4);
    float tip = m.pitch * sign * (.49f * fold - recoil + .36f * bounce);
    float tail = m.tail * (std::sin(pi * t) - .4f * bounce);
    return {ground, offset, recoil, fold, bounce, tip, tail, sat((after - .46f) / .54f), t};
}
} // namespace salt
