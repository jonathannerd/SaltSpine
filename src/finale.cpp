#include "paint.hpp"
#include "rlgl.h"
namespace salt {
// The guide uses the actor's exact outline. The same pass breaks a settled
// body into small amber-edged fragments without exposing internal outlines.
void Paint::initMask() {
    mask = LoadShaderFromMemory(nullptr, R"(#version 330
in vec4 fragColor;
out vec4 finalColor;
uniform float progress;
void main() {
    if (progress < 0.0) {
        finalColor = vec4(0.035, 0.079, 0.130, 1.0);
        return;
    }
    vec2 p = floor(gl_FragCoord.xy / 9.0);
    vec3 hash = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    hash += dot(hash, hash.yzx + 33.33);
    float grain = fract((hash.x + hash.y) * hash.z);
    if (grain < progress) discard;
    float edge = 1.0 - smoothstep(0.0, 0.092, grain-progress);
    finalColor = vec4(mix(fragColor.rgb, vec3(1.0, 0.71, 0.32), edge), fragColor.a);
})");
    maskProgress = GetShaderLocation(mask, "progress");
}

void Paint::portrait(const Enemy &e, bool known) {
    if (known)
        return anatomy(e, {});
    if (maskProgress >= 0) {
        float silhouette = -1;
        BeginShaderMode(mask);
        SetShaderValue(mask, maskProgress, &silhouette, SHADER_UNIFORM_FLOAT);
        anatomy(e, {});
        EndShaderMode();
    } else {
        // Flat ink even on a system that cannot compile the fragment shader.
        rlSetBlendFactorsSeparate(RL_ZERO, RL_ZERO, RL_ONE, RL_ZERO, RL_FUNC_ADD, RL_FUNC_ADD);
        BeginBlendMode(BLEND_CUSTOM_SEPARATE);
        anatomy(e, {});
        EndBlendMode();
    }
}

void Paint::impactDust(const Enemy &e, V p, const DefeatPose &pose, bool ground) {
    using enum Dinosaur;
    bool boss = e.finale();
    float t = sat((e.age - e.impactTick() + alpha - 1) / (boss ? 104 : 44));
    if (t <= 0 || t >= 1)
        return;
    float strength = (1 - t) * (1 - t);
    float radius = (boss ? 193.f : e.radius() * 2.5f) * std::sqrt(t);
    bool fire = e.kind == Rex || e.kind == Carno;
    bool water = e.kind == Spino || e.kind == Bary;
    bool air = e.kind == Quetzal || e.kind == Yuty;
    bool plate = e.kind == Anky || e.kind == Stego || e.kind == Styraco;
    Color glow = fire ? rgb(0xff7838) : water ? mint : air ? rgb(0xcbf9ff) : plate ? sun : cream;
    if (boss && ground) {
        for (int i = 0; i < 18; ++i) {
            float a = i * pi / 9;
            arc(p, radius, radius * .45f, a, a + .29f, 8 * strength + 1, Fade(glow, strength));
            if (!reducedMotion && (plate || e.kind == Bronto || e.kind == Trike || fire)) {
                V root = p + project(dir(a)) * 28;
                V mid = root + project(dir(a + .19f)) * (radius * .32f);
                V tip = mid + project(dir(a - .28f)) * (radius * (.37f + i % 3 * .08f));
                taper(root, mid, 4, 2, Fade(ink, strength));
                taper(mid, tip, 3, 0, Fade(ink, strength));
                taper(root, mid, 2, 0, Fade(glow, strength));
            }
        }
    }
    if (ground)
        return;
    // Local random stream keeps each shard's arc stable if a frame is skipped.
    Random rng{unsigned(e.id * 97 + int(e.type) * 17 + 13)};
    int count = reducedMotion ? 5 : boss ? 52 : 11;
    for (int i = 0; i < count; ++i) {
        float a = i * 2.39996f, f = rng.get(.44f, 1.1f);
        V q = p + project(dir(a)) * (radius * f);
        q.y -= 4 * t * (1 - t) * rng.get(6, boss ? (fire || air ? 126 : 81) : 27);
        float w = rng.get(1.6f, boss ? 7 : 3.5f) * (1 - t);
        Color color = Fade(i % 3 ? glow : bone, .92f * (1 - pose.fade));
        V axis = dir(a + t * (air ? 3 : 7));
        if (i % 4 == 0)
            oval(q, w * 2.2f, w * 1.4f, Fade(cream, .38f * strength));
        else if (air || e.flyer() || water)
            taper(q, q + axis * (w * 4), w, 0, color);
        else {
            V v = perp(axis);
            quad(q - axis * w, q + v * w, q + axis * w * 2, q - v * w, color);
        }
    }
}

void Paint::beast(const Enemy &e, V p) {
    if (e.sweeping()) {
        Enemy pose = e;
        pose.face = e.sweepFacing(e.age + alpha - 1);
        pose.tail = -pose.face;
        return anatomy(pose, p);
    }
    if (e.mode != Mode::Dead)
        return anatomy(e, p);
    auto d = e.defeat(alpha);
    if (d.fade >= 1)
        return;
    impactDust(e, p + d.ground, d, true);
    bool masked = d.fade > 0 && maskProgress >= 0;
    if (masked) {
        BeginShaderMode(mask);
        SetShaderValue(mask, maskProgress, &d.fade, SHADER_UNIFORM_FLOAT);
    }
    rlPushMatrix();
    rlTranslatef(p.x + d.offset.x, p.y + d.offset.y, 0);
    rlRotatef(d.tilt, 0, 0, 1);
    anatomy(e, {});
    rlPopMatrix();
    if (masked)
        EndShaderMode();
    impactDust(e, p + d.ground, d, false);
}
} // namespace salt
