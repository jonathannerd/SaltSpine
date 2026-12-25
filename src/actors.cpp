#include "paint.hpp"
#include "rlgl.h"
namespace salt {
void Paint::captain(const CaptainPose &pose) {
    Game actor;
    actor.spear.out = true;
    actor.h.aim = unit({1, pose.look});
    actor.h.cape = unit({-1, -.36f + .12f * std::sin(time * 4)});
    hunter(actor, {}, &pose);
}
void Paint::hunter(const Game &g, V p, const CaptainPose *pose) {
    using enum Action;
    auto &h = g.h;
    bool attack = h.action == Strike, raising = h.action == Raise, evade = h.action == Dash;
    bool blocking = h.action == Blocking, diving = h.action == Diving;
    V aim = attack || blocking || diving || h.action == Parrying || h.action == Guard ? h.lock : h.aim;
    if (attack && (h.swing == Hook || h.swing == Spin)) {
        float prep = sat(h.age / float(h.blade.start));
        float recover = sat(h.remaining() / float(h.blade.end));
        aim = turn(aim, h.swing == Spin ? h.arc() : h.arc() * prep * recover);
    }
    float move = sat(len(h.vel) / 300), stride = std::sin(h.gait);
    bool sliding = h.glide.active() && !h.airborne();
    V glide = project(unit(h.glide.delta));
    if (sliding) {
        stride = 0;
        move = 0;
    }
    float lift = raising ? sat(h.age / 18.f) : 0;
    float thrust = 0, reach = 89;
    if (attack) {
        int t = h.age - h.blade.start;
        float rest = sat(1 - (t - h.blade.live) / float(h.blade.end));
        thrust = t > 0 ? rest * rest : -.4f * sat(h.age / float(h.blade.start));
        reach = std::lerp(reach, h.blade.reach, thrust);
    }
    if (h.action == Guard)
        aim = turn(aim, rad * guardHalf * (2 * sat(h.age / float(guardUntil)) - 1) *
                            sat(float(guardTime - h.age) / (guardTime - guardUntil)));
    V f = project(aim), side = project(perp(aim)), up{0, -1};
    const bool fallen = g.fallen();
    const float frame = fallen ? std::max(0.f, g.timer + alpha - 1) : 0;
    const float kneel = std::pow(sat((frame - 9) / (kneeTick - 9)), 2.f);
    const float drop = sat((frame - 29) / (spearDropTick - 29));
    const float release = sat((frame - 29) / 25);
    const float prone = std::pow(sat((frame - 91) / (proneTick - 91)), 2.f);
    const float settle = std::sin(pi * sat((frame - proneTick) / 22));
    const float bow = .32f * kneel + 1.23f * prone - .095f * settle;
    float sign = aim.x < 0 ? -1.f : 1.f;
    V right{sign, 0};
    float hop = evade ? std::sin(pi * h.age / dashTime) : 0;
    V lean = f * (thrust * 12 - lift * 6 + 3) + project(h.vel) * .017f + project(h.lock) * (hop * 14);
    V hip = p + up * (26 + move * 2 * std::abs(stride) - lift * 4 - hop * 8);
    if (sliding) {
        hip += V{0, 6};
        lean = lean - project(h.vel) * .017f - glide * 9;
    }
    V chest = hip + up * (22 - lift * 2 - hop * 8 + std::sin(time * 3) * 1.1f) + lean;
    if (pose) {
        hip += V{-4 * pose->hang, pose->crouch * 13};
        chest = hip + V{3 + pose->lean, -22 + pose->crouch * 4 + std::sin(time * 3) * 1.1f};
    }
    if (fallen) {
        float stagger = std::sin(pi * sat(frame / kneeTick));
        hip = p + right * (12 * prone - 5 * kneel) + up * (26 - 12 * kneel - 7 * prone);
        chest = hip + right * (24 * std::sin(bow) + 3 - 9 * stagger) +
                up * (22 * std::cos(bow) + 2 * settle);
        oval(p + right * (16 * prone), 19 + 31 * prone, 6 + 4 * prone, Fade(ink, .28f));
        for (float hit : {float(kneeTick), float(proneTick)}) {
            float u = (frame - hit) / 32;
            if (u <= 0 || u >= 1 || reducedMotion)
                continue;
            V ground = p + right * (hit == kneeTick ? 6 : 41);
            for (int j = 0; j < 9; ++j) {
                V q = ground + dir(j * 2.4f) * (12 + 19 * u);
                q.y = ground.y + (q.y - ground.y) * .34f - 29 * u * (1 - u);
                disk(q, (2 + j % 3) * (1 - u), Fade(cream, .65f * (1 - u)));
            }
        }
    }
    float tuck = sat((h.height() + (g.dropping() ? std::abs(g.pathLift())
                                    : g.descent  ? g.pathLift()
                                                 : 0)) /
                     55);
    if (diving)
        chest += V{sign * 7, 5};
    V head = chest + up * 14 + f * 3;
    if (fallen)
        head = chest + right * (4 + 13 * std::sin(bow)) + up * (14 * std::cos(bow) + 2 * prone);
    Color skin = rgb(0xc5734a), wrap = rgb(0xffd48d), cloth = rgb(0x4260d9);
    if (!fallen && h.inv && h.inv % 12 < 6)
        cloth = mint;
    if (h.action == Absorbing)
        absorbField(h, p);
    if (!pose || pose->cape > 0) {
        // Split the cape into overlapping folds behind the shoulders.
        V hem = chest + project(h.cape) * (33 + move * 9) +
                V{0, 18 - 10 * move + std::sin(time * 5) * 3 - 19 * tuck};
        if (pose)
            hem = mix(chest, hem, pose->cape);
        if (fallen)
            hem = mix(hem, p - right * (34 - 12 * prone) + up * (6 + 10 * prone), sat(frame / 51));
        V billow = unit(perp(hem - chest), {0, 1});
        V left = hem - billow * 12, rightFold = hem + billow * 12, notch = hem + unit(chest - hem) * 7;
        for (int pass : {0, 1}) {
            float inset = pass ? 3.f : 0.f;
            V a = left + billow * inset + right * inset, b = rightFold - billow * inset + right * inset;
            Color c = pass ? blue : ink;
            limb(chest, mix(chest, hem, .52f), 13 - inset, 13 - inset, c);
            V mid = mix(chest, hem, .46f);
            quad(mid - billow * (13 - inset), a, notch, mid, c);
            quad(mid, notch, b, mid + billow * (13 - inset), pass ? cloth : ink);
        }
        taper(chest + billow * 7, rightFold + right * 5 - billow * 5, 2, 0, rgb(0x90d7ff));
    }
    V walk = project(unit(h.vel, aim));
    bool ascending = g.climbing() && g.lane == 1 && p.x >= pyramidBase;
    float stepCycle = (p.x - pyramidBase) * pi / ledgeWidth;
    for (int s : {-1, 1}) {
        V stance = right * 12 + V{0, aim.y * 6 - 1.5f};
        V foot = p + mix(stance * float(s), walk * (s * stride * 16) + perp(walk) * (s * 5), move) +
                 up * (10 * move * std::max(0.f, s * std::cos(h.gait))) + f * (s * thrust * 5);
        foot += V{-sign * 7, tuck * (s > 0 ? -15.f : -8.f)} * tuck;
        if (pose) {
            foot = mix(foot, V{12.f + 9 * s, s * 2.f}, pose->crouch);
            foot = mix(foot, V{-18.f + s * 8.f, -10.f - s * 4.f}, pose->hang);
        }
        if (ascending) {
            float phase = stepCycle + (s < 0 ? pi : 0);
            float x = p.x + std::cos(phase) * ledgeWidth * .52f;
            float y = g.stairHeight(p.x) - g.stairHeight(x);
            foot = {x, p.y + y + s * 3.f - std::max(0.f, std::sin(phase)) * 10};
        }
        if (sliding)
            foot = p + glide * (s > 0 ? 24.f : -15.f) + perp(glide) * (7.f * s);
        V knee = mix(hip + right * (4 * s), foot, .47f) + right * (s == 1 ? 6.f : 2.f) + f * 3 +
                 up * (tuck * 4);
        if (pose)
            knee += V{11 * pose->crouch + 4 * pose->hang, -10 * pose->crouch};
        if (fallen) {
            float fold = sat(kneel * (s > 0 ? 1.18f : 1.f));
            foot = mix(foot, p - right * (14 + 15 * prone - s * 4) - up * (s * 4), fold);
            knee = mix(knee, p + right * (8 + s * 5 - 19 * prone) - up * (s * 3), fold);
        }
        V ankle = mix(foot, knee, .55f);
        limb(hip, knee, 8.5f, 6.6f, ink);
        limb(knee, foot, 6.1f, 4.2f, ink);
        limb(hip, knee, 6.1f, 4.4f, s > 0 ? rgb(0x425779) : rgb(0x293c62));
        limb(knee, foot, 3.9f, 2.7f, s > 0 ? wrap : rgb(0xbd8966));
        limb(ankle, foot, 4.3f, 4.6f, ink);
        limb(foot, foot + right * 7, 4.6f, 3.5f, ink);
        taper(ankle, foot + right, 3.2f, 2.2f, rgb(0x914432));
        stroke(ankle - V{3, 1}, ankle + V{3, 0}, 1.7f, cream);
    }
    // Keep an upward shaft beside the helmet, including north-west diagonals.
    float north = sat((-aim.y - .42f) * 2.4f);
    V anchor = hip + up * (9 + lift * 5) + f * (6 + thrust * 16 - lift * 7) +
               V{std::lerp(16 * aim.y * aim.y, sign * 22.f + lean.x, north), north * 3};
    V tip = anchor + f * (reach - thrust * 16 - lift * 11) - V{0, 5 * (1 - thrust)};
    V back = anchor - f * (73 - thrust * 15) + V{0, 4 * (1 - thrust)};
    if (blocking) {
        anchor = chest + f * 19 - up * 10;
        V span = unit(side + V{.14f, -.1f}, up);
        tip = anchor + span * 78;
        back = anchor - span * 71;
        float charge = 1 - h.age / float(blockTime);
        oval(p, 47, 29, Fade(mint, .17f));
        arc(p, 47, 29, 0, pi * 2, 6, ink);
        arc(p, 47, 29, -pi / 2, -pi / 2 + charge * pi * 2, 3.2f, mint);
        for (int j = 0; j < 10; ++j) {
            V a = p + project(dir(j * pi * .2f)) * 47;
            V b = p + project(dir((j + 1) * pi * .2f)) * 47;
            quad(a, b, b + up * 33, a + up * 33, Fade(mint, .17f));
            stroke(a, a + up * 33, 1.5f, Fade(mint, .74f));
            stroke(a + up * 33, b + up * 33, 2, mint);
        }
    }
    if (diving) {
        anchor = chest + right * 14 - up * 5;
        tip = p + right * 20 + V{0, h.height() * .38f};
        back = anchor - unit(tip - anchor) * 82;
        if (h.airborne())
            taper(tip, back + up * 45, 8, 0, Fade(mint, .75f));
    }
    if (g.line.on) {
        V cord = unit(project(g.line.base) - p);
        V bend = p + cord * 9;
        stroke(bend, hip, 4, ink);
        stroke(bend, hip, 2, g.line.boost ? mint : sun);
    }
    if (evade)
        tip += up * (-22);
    if (fallen && frame > 29) {
        // After release, the spear follows its own arc and bounces off the ground.
        float bounce = std::sin(pi * sat((frame - spearDropTick) / 21));
        float skid = sat((frame - spearDropTick) / 29);
        float angle = std::atan2(f.y - .055f, std::abs(f.x));
        angle = std::lerp(angle, -.068f, drop) + .12f * bounce;
        V axis = right * std::cos(angle) - up * std::sin(angle);
        V origin = p + up * 33 + f * 6 +
                   V{std::lerp(16 * aim.y * aim.y, sign * 22.f + lean.x, north), north * 3};
        anchor = mix(origin, p + right * 25, drop) +
                 up * (34 * drop * (1 - drop) - 25 * drop * drop + 6 * bounce - 5 * skid);
        back = anchor - axis * 73;
        tip = anchor + axis * 89;
        if (!g.spear.out && drop > .4f)
            stroke(back + up * (-6), tip + up * (-6), 4, Fade(ink, drop * .29f));
    }
    V shaft = unit(tip - back), blade = tip - shaft * 17;
    if (h.live()) {
        Color c = h.swing == Counter ? bone : h.swing == Thrust ? mint : cream;
        taper(tip, anchor, 10, 0, Fade(c, .58f));
        if ((h.swing == Hook || h.swing == Spin)) {
            for (int i = 0; i < 13; ++i) {
                bool spin = h.swing == Spin;
                V trail = project(turn(h.lock, h.arc() - (spin ? .092f : .046f) * i));
                taper(anchor + trail * reach, anchor + trail * (reach * .66f), spin ? 10 : 6, 0,
                      Fade(spin ? mint : bone, 1 - i * .07f));
            }
        }
    }
    if ((h.action == Parrying && h.age <= 11) || h.guarding()) {
        V last;
        for (int i = 0; i <= 35; ++i) {
            V q = p + project(turn(h.lock, guardHalf * (2.f * i / 35 - 1) * rad)) * deflectRadius;
            if (i) {
                if (h.guarding()) {
                    quad(last, q, mix(p, q, .78f), mix(p, last, .78f), Fade(mint, .24f));
                    stroke(last, q, 6, Fade(ink, .64f));
                }
                stroke(last, q, h.action == Parrying ? 6 : 3, h.action == Parrying ? sun : mint);
            }
            last = q;
        }
    }
    auto spear = [&]() {
        if (g.spear.out)
            return;
        stroke(back, blade, 5.4f, ink);
        stroke(back + up, blade + up, 1.3f, rgb(0x995e45));
        for (int i = 0; i < 5; ++i)
            stroke(blade - shaft * (i * 3.f), blade - shaft * (i * 3.f + 2), 4.5f, sun);
        V n = perp(shaft);
        quad(tip + shaft * 4, blade + n * 6, blade - shaft * 5, blade - n * 6, ink);
        tri(tip, blade - n * 4, blade - shaft * 3, bone);
        tri(tip, blade + n * 4, blade - shaft * 3, h.riposte ? mint : rgb(0x75c6d0));
        if (raising && h.age >= brace) {
            arc(tip, 10, 10, -pi * .5f, pi * 1.5f, 3, ink);
            arc(tip, 10, 10, -pi * .5f,
                2 * pi * sat(float(h.age - brace) / (charged - brace)) - pi * .5f, 2, sun);
        }
        if (h.riposte || (raising && h.age >= charged)) {
            if (h.age >= charged && h.age < charged + 13)
                arc(tip, 17, 17, 0, pi * 2, 2, bone);
            disk(tip, 12, rgb(0x84ffff, 104));
            taper(tip, tip + up * 16, 3, 0, bone);
            taper(tip, tip - up * 16, 3, 0, bone);
        }
    };
    // Anchor palms to the same shaft segment used to draw the spear, even during arcs.
    V grip = near(back, tip, anchor);
    auto hand = [&](int s) {
        if (pose)
            return mix(chest + V{s * 15.f, 15}, s < 0 ? pose->left : pose->right, pose->grip);
        if (fallen) {
            V held = g.spear.out ? chest + right * (s * 15) - up * 15 : grip + shaft * (s * 15);
            V rest = s > 0 ? chest + right * 12 - up * 14 : hip + right * 6 - up * 7;
            V braced = p + right * (s > 0 ? 66 : 26) - up * (s > 0 ? 0 : 9);
            return mix(held, mix(rest, braced, prone), release);
        }
        if (g.spear.out)
            return chest + right * (s * 15) - up * 15 + f * (s * stride * move * 7);
        return grip + shaft * (s * (15.f + thrust * 2));
    };
    auto arm = [&](int s) {
        V palm = hand(s);
        V shoulder = chest + right * (s * 7) - up * 3;
        V elbow = mix(shoulder, palm, .54f) - up * (10 - thrust * 5) - right * (s < 0 ? 9 : 2);
        if (pose) {
            V bend = unit(perp(palm - shoulder)) * (s < 0 ? 1.f : -1.f);
            if (palm.y < shoulder.y)
                bend = {s * 1.f, .3f};
            else if (bend.y < 0)
                bend = -bend;
            elbow = mix(shoulder, palm, .5f) + bend * std::clamp(17 - len(palm - shoulder) * .48f, 2.f, 10.f);
        }
        if (north > 0 && !blocking && !diving)
            elbow = mix(elbow, mix(shoulder, palm, .5f) + right * (s > 0 ? 6.f : -4.f) - up * 10, north);
        if (fallen)
            elbow = mix(elbow, mix(shoulder, palm, .55f) + V{0, 5 - 4 * prone}, release);
        limb(shoulder, elbow, 6, 5, ink);
        limb(elbow, palm, 5.3f, 4.5f, ink);
        limb(shoulder, elbow, 3.9f, 3.1f, skin);
        limb(elbow, palm, 3.1f, 2.6f, wrap);
        V band = perp(unit(palm - elbow));
        for (float t : {.26f, .52f}) {
            V center = mix(elbow, palm, t);
            stroke(center - band * 3, center + band * 3, 1.2f, rgb(0x97452f));
        }
    };
    bool behind = aim.y < -.54f && !blocking && !diving && !release;
    if (behind)
        spear();
    arm(1);
    limb(hip, chest, 11, 12, ink);
    taper(hip, chest, 8.5f, 10, rgb(0x9c4732));
    tri(hip - right * 6, chest - right * 9, chest + right * 6, rgb(0xe37b44));
    stroke(chest + right * 7, hip - right * 5, 3.7f, ink);
    stroke(chest + right * 7, hip - right * 5, 1.8f, wrap);
    limb(hip - V{8, 0}, hip + V{8, 1}, 3.4f, 3.4f, ink);
    disk(hip + f * 6, 3, sun);
    arm(-1);
    limb(chest - right * 10 + up * 3, chest + right * 10 + up * 2, 6, 5.8f, ink);
    limb(chest - right * 10 + up * 3, chest + right * 10 + up * 2, 4.4f, 4.2f, cloth);
    tri(chest - right * 10, chest + right * 9, chest - right * 4 - up * 8, blue);
    disk(chest - right * 7, 3.1f, sun);
    // A warm, readable profile with a swept silver fringe and a tied headband.
    if (fallen) {
        rlPushMatrix();
        rlTranslatef(head.x, head.y, 0);
        rlRotatef(sign * (kneel * 28 + prone * 48 - settle * 6), 0, 0, 1);
        rlTranslatef(-head.x, -head.y, 0);
    }
    auto face = [&](float x, float y) { return head + right * x + V{0, y}; };
    disk(face(0, -2), 13.2f, ink);
    oval(face(2, 2), 10.5f, 10.5f, ink);
    oval(face(2, 1), 8.8f, 9.4f, skin);
    oval(face(5, 2), 6.4f, 7.8f, rgb(0xec975d));
    tri(face(9, -2), face(14, 4), face(8, 6), ink);
    tri(face(8, -1), face(12, 3), face(7, 5), rgb(0xffb96f));
    V eye = face(6.4f, 1.8f + aim.y * 1.2f);
    if (fallen && frame >= 14)
        stroke(face(4, 2), face(10, 2.5f), 2, ink);
    else if (aim.y > -.86f) {
        oval(eye, 2, 2.7f, dark);
        disk(eye + V{.45f, -.9f}, .78f, bone);
        taper(eye - right * 3 + up * 3, eye + right * 3 + up * 2, 1.5f, .8f, ink);
        if (std::abs(aim.x) < .45f)
            oval(face(-3, 3), 1.7f, 2.4f, dark);
    }
    V hair = face(-4.6f, -5.8f);
    disk(hair, 10.6f, ink);
    disk(hair, 8.7f, rgb(0x99becd));
    for (int i = 0; i < 3; ++i) {
        V a = face(-6, -10 + 5 * i), b = face(-19 - 1.8f * i, -12 + 8 * i + std::sin(time * 4 + i) * (1 - kneel));
        taper(a, b, 7, 0, ink);
        taper(a, b + right * 3, 5, 0, i ? rgb(0x99becd) : bone);
    }
    oval(face(-2, -8), 10, 6.6f, bone);
    taper(face(2, -9), face(13, -6), 5, 0, bone);
    taper(face(-7, -5), face(-6, 7), 5, 0, rgb(0xc0e0df));
    if (aim.y < -.86f && !fallen)
        oval(face(2, 0), 10.8f, 10, rgb(0xa4cbd4));
    stroke(face(-12, -6), face(10, -6), 4, ink);
    stroke(face(-12, -6), face(10, -6), 2.2f, sun);
    disk(face(-11, -5), 2.8f, sun);
    if (fallen)
        rlPopMatrix();
    if (!behind)
        spear();
    if (pose && pose->rowing) {
        shaft = unit(hand(1) - hand(-1));
        limb(hand(-1), hand(1), 3, 3, ink);
        limb(hand(-1), hand(1), 1.5f, 1.5f, cream);
    }
    for (int s : {1, -1}) {
        V palm = hand(s);
        disk(palm, 5.1f, ink);
        disk(palm, 3.6f, skin);
        V knuckle = perp(shaft) * 1.9f;
        for (float t : {-1.3f, 1.3f})
            stroke(palm + shaft * t - knuckle, palm + shaft * t + knuckle, 1.6f, wrap);
    }
    if (h.shield && !fallen)
        arc(chest, 23, 29, -.3f, 2 * pi - .7f, 2, mint);
}
void Paint::anatomy(const Enemy &e, V p) {
    if (e.type >= Ptero)
        return wildlife(e, p);
    if (e.kind != Dinosaur::Breakwater)
        return dinosaur(e, p);
    if (e.type >= Ram)
        return titan(e, p);
    if (e.type == Pipe)
        return runner(e, p);
    V f = project(e.face), side = project(perp(e.face)), up{0, -1};
    auto death = e.defeat(alpha);
    float stride = std::sin(e.gait) * (1 - death.fold);
    float bob = std::abs(stride) * 2 + std::sin(time * 4 + e.id) * (1 - death.fold);
    float crouch = e.mode == Mode::Wind ? sat(e.age / 18.f) : 0;
    float fall = e.mode == Mode::Down ? 1.f : death.fold;
    float leap = e.mode == Mode::Commit ? std::sin(pi * e.age / e.duration) : 0;
    V hip = p + up * (30 + bob - 9 * crouch + leap * 17 - 21 * fall) - f * 7;
    V shoulder = hip + f * 21 + up * (3 - 7 * fall);
    V neck = shoulder + f * (9 + leap * 5) + up * (12 - crouch * 8 - leap * 6);
    neck += up * (11 * death.recoil - 12 * death.fold) + f * (9 * death.fold);
    V head = neck + f * 7;
    Color hide = e.flash > 4 ? bone : e.reef ? rgb(0x2275d4) : rgb(0x198080);
    Color light = e.reef ? rgb(0x6fe2ff) : rgb(0x73cbaa), belly = rgb(0xffc16f);
    float flip = e.face.x >= 0 ? 1.f : -1.f;
    auto leg = [&](float s) {
        V root = hip + side * (s * 6);
        V foot = p + side * (s * 7) + f * (stride * s * 14 - leap * 25) +
                 up * (leap * 15 + std::max(0.f, s * std::cos(e.gait)) * 5);
        foot = mix(foot, p - f * (23 - s * 6) + side * (s * 10), death.fold);
        V knee = mix(root, foot, .48f) + f * (10 - leap * 12);
        V ankle = mix(knee, foot, .62f) - f * 8;
        limb(root, knee, 9, 6, ink);
        limb(knee, ankle, 5, 3.5f, ink);
        limb(ankle, foot, 3.2f, 2.5f, ink);
        limb(root, knee, 7, 4, s == flip ? hide : rgb(0x274459));
        limb(knee, ankle, 3, 1.8f, hide);
        taper(foot, foot + f * 12, 3, 0, ink);
        taper(foot + up * 3, foot + f * 7 + up * 5, 2, 0, cream);
    };
    auto tail = [&]() {
        V last = hip;
        for (int i = 1; i <= 9; ++i) {
            float t = i / 9.f;
            V point = hip + project(e.tail) * (53 * t) + up * (t * 7 - std::sin(pi * t) * 6) +
                      side * (std::sin(time * 4 - t * 3) * t * 9 * (1 - death.fold)) +
                      up * ((death.tail - 11 * death.fold) * t * t);
            limb(last, point, 10 - 9 * t, 9 - 8.5f * t, ink);
            taper(last, point, 8 - 8 * t, 7 - 7 * t, hide);
            if (i % 2)
                taper(last + up * (7 - 7 * t), point, 2, 0, belly);
            last = point;
        }
    };
    auto skull = [&]() {
        limb(shoulder, neck, 10, 6, ink);
        limb(shoulder, neck, 7, 4, belly);
        taper(shoulder - f * 6, neck + up * 5, 7, 4, hide);
        V jaw = head + f * 14 - up * (3 + crouch * 5 + leap * 8);
        limb(head - up * 3, jaw, 5, 2, ink);
        taper(head - up * 4, jaw, 3, 1, belly);
        for (int i = 0; i < 4; ++i) {
            V root = head + up * (3.f + i * 1.6f);
            taper(root, root - f * (22 - i * 3.f) + up * (i * 3.f), 5, 0, ink);
            taper(root, root - f * (20 - i * 3.f) + up * (i * 3.f), 3.6f, 0,
                  i == 3 ? rgb(0xff7235) : red);
        }
        limb(head, head + f * 15, 10, 5.5f, ink);
        limb(head, head + f * 15, 7.6f, 3.6f, hide);
        taper(head + up * 5, head + f * 16 + up * 3, 3, 1, light);
        for (int i = 0; i < 3; ++i) {
            V a = head + f * (7.f + i * 3) - up * 4;
            taper(a, a - up * 3, 1.5f, 0, cream);
        }
        V eye = head + f * 4 + side * (flip * 4) + up * 2;
        if (death.t > .34f)
            stroke(eye - V{4, 0}, eye + V{4, 1}, 2.3f, ink);
        else {
            disk(eye, 3.7f, ink);
            disk(eye, 2.1f, sun);
            disk(eye + f, 1, ink);
        }
        taper(eye + up * 4 - f * 8, eye + f * 5 + up, 3, 0, red);
    };
    if (f.y < 0)
        skull();
    else
        tail();
    leg(-flip);
    limb(hip, shoulder, 14, 11, ink);
    limb(hip, shoulder, 12, 9, hide);
    taper(hip + up * 10, shoulder + up * 8, 3, 1, light);
    for (int i = 0; i < 4; ++i) {
        V a = hip + f * (i * 5.f) - f * 3 + up * 10;
        taper(a, a + f * 3 - up * (10 - i), 2.5f, 0, ink);
    }
    leg(flip);
    for (int s : {1, -1}) {
        V a = shoulder + side * (6 * s), b = a - up * 10 + f * 3;
        limb(a, b, 3, 2, ink);
        taper(b, b + f * 9 + up * 3, 2.5f, 0, ink);
    }
    if (f.y < 0)
        tail();
    else
        skull();
}
} // namespace salt
