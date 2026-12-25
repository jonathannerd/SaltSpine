#pragma once
#include "game.hpp"
#include "raylib.h"
#include <string>
namespace salt {
constexpr Color rgb(unsigned c, int a = 255) {
    return {static_cast<unsigned char>(c >> 16), static_cast<unsigned char>(c >> 8),
            static_cast<unsigned char>(c), static_cast<unsigned char>(a)};
}
constexpr Color ink = rgb(0x17253a), dark = rgb(0x102032), cream = rgb(0xffedbf), sun = rgb(0xffdb54),
                mint = rgb(0x89f8ec), red = rgb(0xe74227), bone = rgb(0xf6fbec), blue = rgb(0x3046a4);
inline Vector2 rv(V p) {
    return {p.x, p.y};
}
inline V vec(Vector2 p) {
    return {p.x, p.y};
}
inline void oval(V p, float x, float y, Color c) {
    DrawEllipseV(rv(p), x, y, c);
}
inline void disk(V p, float r, Color c) {
    DrawCircleV(rv(p), r, c);
}
inline void stroke(V a, V b, float w, Color c) {
    if (len(a - b) > .01f)
        DrawLineEx(rv(a), rv(b), w, c);
}
inline void tri(V a, V b, V c, Color col) {
    if (cross(b - a, c - a) > 0)
        std::swap(b, c);
    DrawTriangle(rv(a), rv(b), rv(c), col);
}
inline void quad(V a, V b, V c, V d, Color col) {
    tri(a, b, c, col);
    tri(c, d, a, col);
}
inline void taper(V a, V b, float w, float r, Color c) {
    V v = perp(unit(b - a));
    quad(a - v * w, b - v * r, b + v * r, a + v * w, c);
}
inline void limb(V a, V b, float w, float r, Color c) {
    taper(a, b, w, r, c);
    disk(a, w, c);
    disk(b, r, c);
}
inline void heart(V p, float r, Color c) {
    disk(p + V{-.42f, -.36f} * r, r * .58f, c);
    disk(p + V{.42f, -.36f} * r, r * .58f, c);
    tri(p + V{-.88f, 0} * r, p + V{.88f, 0} * r, p + V{0, r}, c);
}
inline void arc(V p, float r, float y, float a, float b, float w, Color col) {
    V prev = p + V{r * std::cos(a), y * std::sin(a)};
    int count = std::clamp(int(std::abs(b - a) * r / 7), 6, 72);
    for (int i = 1; i <= count; ++i) {
        float t = std::lerp(a, b, float(i) / count);
        V pt = p + V{r * std::cos(t), y * std::sin(t)};
        stroke(prev, pt, w, col);
        prev = pt;
    }
}
struct Random {
    unsigned state;
    float get(float a = 0, float b = 1) {
        state = state * 1664525u + 1013904223u;
        return std::lerp(a, b, float(state >> 8) / 16777216);
    }
    V point(float w, float h) { return {get(-w, w), get(-h, h)}; }
};
void highlands(Biome biome, Random &rng);
void highlandPool(Biome biome, V p, float r, float time);
void highlandPass(const Game &g, float time);
void highlandWind(Biome biome, float time);
struct Particle {
    V p, v;
    float z, vel, age, life;
    Color c;
    float ring;
};
// Story poses provide hand targets in the hunter's local space. The same rig
// supplies the face, clothes, proportions and joint drawing in play and film.
struct CaptainPose {
    V left{}, right{};
    float grip = 0, crouch = 0, lean = 0, hang = 0, cape = 1, look = 0;
    bool rowing = false;
};
void dinghyInterior();
void dinghyHull();
void dinghyOar(V handle, V blade);
struct Paint {
    Random random{65537};
    float shake = 0, damage = 0, bonus = 0;
    bool overlay = false, reducedMotion = false;
    struct AbsorbEffect {
        V from{};
        float age = 1;
        int healed = 0;
    } absorb;
    void absorbField(const Hunter &h, V p);
    void absorbFeedback(const Hunter &h);
    std::vector<Particle> particles;
    void impact(const Event &ev, bool reduced);
    void effects(const Game &g);
    void animate(float dt);
    RenderTexture2D frame{}, map[2]{};
    Island cache[2];
    unsigned cachedSeed[2]{};
    int cachedLevel[2]{};
    Font text{}, display{};
    Shader mask{};
    int maskProgress = -1;
    void initMask();
    void portrait(const Enemy &e, bool known);
    void anatomy(const Enemy &e, V p);
    void impactDust(const Enemy &e, V p, const DefeatPose &pose, bool ground);
    float time = 0, alpha = 1;
    Camera cam;
    void init();
    void close();
    void bake(int target);
    void sea(const Game &g);
    void ground(const Game &g);
    void hunter(const Game &g, V p, const CaptainPose *pose = nullptr);
    void captain(const CaptainPose &pose);
    void opening(float seconds);
    void wildlife(const Enemy &e, V p);
    void dinosaur(const Enemy &e, V p, bool poster = false);
    void titan(const Enemy &e, V p);
    void runner(const Enemy &e, V p);
    void beast(const Enemy &e, V p);
    void warning(const Enemy &e);
    void cord(const Game &g, bool marks);
    Dinosaur titleDino = Dinosaur::Breakwater;
    void titleScene(const Game &g);
    void world(const Game &g);
    void label(const std::string &msg, V p, float size, Color c = cream, float align = .5f,
               bool serif = false, float spacing = .5f);
    void begin(const Game &g);
    void end(Viewport view);
    void capture(const char *file);
};
} // namespace salt
