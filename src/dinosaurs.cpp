#include "paint.hpp"

namespace salt {
namespace {
struct Hide {
    Color base, shade, light, stripe, accent;
};
constexpr Hide hides[] = {{rgb(0xbd5635), rgb(0x702d3b), rgb(0xff9651), rgb(0x55273b), rgb(0xffdc6d)},
                          {rgb(0x338976), rgb(0x205169), rgb(0x8ac579), rgb(0x185168), rgb(0xff693b)},
                          {rgb(0x6274b6), rgb(0x3e477c), rgb(0x96bfe3), rgb(0x3b416b), rgb(0xe7b4ff)},
                          {rgb(0x227da1), rgb(0x283d74), rgb(0x41c9c2), rgb(0x1a315d), rgb(0xff7c46)},
                          {rgb(0xc55a39), rgb(0x7a333b), rgb(0xfda04e), rgb(0x622434), rgb(0xfad04e)},
                          {rgb(0x297881), rgb(0x173c61), mint, ink, sun},
                          {rgb(0x507197), rgb(0x263557), rgb(0x91b9d6), rgb(0x263556), rgb(0xb6ffff)},
                          {rgb(0x1c9993), rgb(0x205169), rgb(0x79e184), rgb(0x134761), rgb(0xffdb54)},
                          {rgb(0x716bb7), rgb(0x2b3864), rgb(0xccedef), rgb(0x483971), rgb(0xf4fbff)},
                          {rgb(0x863842), rgb(0x361933), rgb(0xec5b21), rgb(0x3a1932), rgb(0xffb22d)},
                          {rgb(0x276874), rgb(0x303158), rgb(0x66cebc), rgb(0x193751), rgb(0xffb735)}};
} // namespace
// Articulated shoreline dinosaurs. All joints are in projected world space.
void Paint::dinosaur(const Enemy &e, V p, bool poster) {
    bool stego = e.kind == Dinosaur::Stego, bronto = e.kind == Dinosaur::Bronto,
         spino = e.kind == Dinosaur::Spino;
    bool spines = e.kind == Dinosaur::Styraco, trike = spines || e.kind == Dinosaur::Trike,
         anky = e.kind == Dinosaur::Anky, bary = e.kind == Dinosaur::Bary;
    bool feather = e.kind == Dinosaur::Yuty, carno = e.kind == Dinosaur::Carno;
    bool biped = !(bronto || stego || trike || anky), wind = e.mode == Mode::Wind,
         active = e.mode == Mode::Commit;
    auto [hide, shade, light, stripe, accent] = hides[int(e.kind) - 1];
    if (e.phase)
        accent = sun;
    if (e.flash > 4)
        hide = light = bone;
    auto death = e.defeat(alpha);
    float collapse = e.mode == Mode::Down ? .62f * sat(e.age / 10.f) : death.fold;
    float gait = std::sin(e.gait) * (1 - death.fold);
    float breath = std::sin(time * 3 + e.id) * (1 - death.fold);
    float tell = wind ? sat(float(e.age) / e.duration) : 0;
    float slam = e.move == Stomp ? std::sin(tell * pi * .75f) : 0;
    float bite = e.move == Jaws && active ? std::sin(pi * sat(e.age / 21.f)) : 0;
    auto entrance = e.entrance(alpha);
    float roar = e.mode == Mode::Shed ? std::sin(pi * e.age / e.duration) : entrance.roar;
    roar += death.recoil * (biped ? 1.45f : .68f);
    float sign = e.face.x < 0 ? -1 : 1;
    V up{0, -1}, f = project(e.face), s = project(perp(e.face)) * sign;
    V axis = unit(f + V{.3f * std::clamp(e.face.x * 3, -1.f, 1.f), 0});
    float lift = (biped ? 72 : 55) + 3 * std::abs(gait) + breath * 1.7f - 10 * tell - 39 * collapse -
                 16 * entrance.crouch;
    V hip = p - f * (biped ? 13 : 37) + up * lift;
    V chest = p + f * 37 + up * (lift + (stego ? -7 : biped ? 5 : 1) + slam * 36 + roar * 13);
    // Horned animals buckle front-first. Predators rear, then plant the jaw.
    if (trike)
        chest += up * (-13 * std::sin(pi * death.t));
    hip += up * (death.recoil * (trike ? 13 : 3) - (biped ? 11 : -5) * death.fold);
    chest += up * ((biped ? -16 : 4) * death.fold + (bary ? 14 : 0) * death.recoil);
    auto boneLink = [&](V a, V b, float w, float r, Color c) {
        limb(a, b, w + 2.6f, r + 2.6f, ink);
        limb(a, b, w, r, c);
    };
    auto leg = [&](int side, bool front) {
        float phase = side * (front ? -1.f : 1.f);
        V root = (front ? chest : hip) + s * (side * 20.f);
        float step = phase * gait;
        V foot = p +
                 f * ((front   ? 44.f
                       : biped ? -6.f
                               : -43.f) +
                      step * (biped ? 23 : 16) - side * (front ? 9.f : 17.f)) +
                 s * (side * 26.f);
        foot += up * (std::max(0.f, phase * std::cos(e.gait)) * 10 + (front ? slam * 36 : 0));
        foot += up * (entrance.tuck * 21) - f * (entrance.tuck * (front ? 10 : 22));
        foot = mix(foot, p + f * (front ? 69 : -60 + 14 * side) + s * (side * 34), death.fold);
        if (e.mode == Mode::Dead) {
            // Counter the torso pitch at the ankles until the legs buckle.
            V planted = turn(foot + death.ground - death.offset, -death.tilt * rad);
            foot = mix(planted, foot, death.fold);
        }
        if (poster) {
            // A profile illustration has a single baseline, unlike a top-down combat pose.
            foot.y = p.y + side * 2.f;
            foot.x = p.x + (front ? -46.f : biped ? 5.f : 47.f) + side * (biped ? 27.f : 16.f);
            oval(foot + V{biped ? -8.f : -3.f, 9}, biped ? 25 : 18, 4, rgb(0x422139, 209));
        }
        V knee = mix(root, foot, .42f) + f * (biped ? 28.f : front ? -7.f : 10.f);
        knee += f * ((front ? -22 : 13) * death.fold);
        V heel = mix(knee, foot, .67f) - f * (biped ? 23 : 4);
        float w = bronto ? 14 : biped ? 12 : 10;
        Color c = side < 0 ? shade : hide;
        boneLink(root, knee, biped ? 21 : w + 5, w + 2, c);
        boneLink(knee, heel, w + 2, w - 3, c);
        boneLink(heel, foot, w - 3, w - 2, side < 0 ? stripe : shade);
        V toes = foot + f * (biped ? 16 : 6);
        boneLink(foot, toes, w - 2, w - 4, c);
        for (int i = -1; i <= 1; ++i) {
            V start = toes + s * (i * 6.f);
            V end = start + f * (i == 0 ? 13 : 9) + V{0, 4};
            taper(start, end, 5, 0, ink);
            taper(start, mix(start, end, .82f), 3, 0, cream);
        }
        if (side > 0) {
            taper(root - s * 4, knee, 7, 1, light);
            for (int i = 0; i < 3; ++i) {
                V q = mix(root, knee, .25f + i * .17f);
                taper(q - f * 16, q + f * 2, 3, 0, stripe);
            }
        }
    };
    leg(-1, false);
    if (!biped)
        leg(-1, true);

    // A winding tail follows the spine until the sweep takes control of its tip.
    V end = hip + project(e.tail) * (bronto ? 181 : biped ? 157 : 145) - up * 18;
    if (e.sweeping())
        end = mix(end, p + project(e.tail) * (patterns[e.move].length - clubRadius) + up * 14,
                  e.sweepReach(e.age + alpha - 1));
    end += up * (death.tail + (anky ? 24 : 7) * death.bounce);
    V mid = mix(hip, end, .56f) - up * (19 + 7 * breath) +
            s * std::sin(time * 3.4f) * (15 - 15 * death.fold);
    mid += up * (death.tail * .48f + death.fold * 12);
    auto tail = [&](float t) { return mix(mix(hip, mid, t), mix(mid, end, t), t); };
    for (int layer = 0; layer < 2; ++layer)
        for (int i = 0; i < 18; ++i) {
            float t = i / 18.f, w = std::lerp(29.f, stego ? 7.f : 2.f, t) + (layer ? 0 : 2.5f);
            limb(tail(t), tail(t + 1 / 18.f), w, w - 1, layer ? i % 4 == 2 ? stripe : hide : ink);
            if (layer)
                taper(tail(t) + up * w * .7f, tail(t + 1 / 18.f) + up * (w - 1) * .7f, w * .21f, .8f,
                      light);
        }
    if (anky) {
        for (int j = 0; j < 8; ++j) {
            V q = end + dir(j * pi * .25f) * 9;
            taper(q, end + dir(j * pi * .25f) * 31, 8, 0, ink);
            taper(q, end + dir(j * pi * .25f) * 27, 5, 0, accent);
        }
        disk(end, 21, ink);
        disk(end, 18, light);
        disk(end, 12, shade);
        disk(end - up * 2, 7, accent);
    }
    if (stego)
        for (float t : {.78f, .93f})
            for (float j : {-1.f, 1.f}) {
                V root = tail(t), tip = root + s * (j * 32) - f * 14 + up * 15;
                taper(root, tip, 8, 0, ink);
                taper(root, mix(root, tip, .87f), 5.5f, 0, cream);
            }
    // Sails and alternating plates have a dark silhouette and lighter enamel facets.
    if (spino) {
        auto arch = [&](float t) {
            return mix(hip - f * 54, chest + f * 6, t) +
                   (up - f * (.48f * death.fold)) * (1 - .38f * death.fold) *
                       (16 + 68 * std::pow(std::max(0.f, std::sin(t * pi)), .68f) + breath * 2);
        };
        for (int i = 0; i < 13; ++i) {
            float t = i / 13.f;
            V a = arch(t), b = arch(t + 1 / 13.f), root = mix(hip - f * 44, chest + f * 7, t);
            quad(root, root + f * 18, b, a, accent);
            tri(a, b, root + up * 8, rgb(0xd84036));
            stroke(a, b, 6, ink);
            stroke(a, root, 3, stripe);
            stroke(a - up * 7, b - up * 7, 4, sun);
        }
    }
    auto plate = [&](V root, float height, float w) {
        height *= 1 - death.fold * .23f;
        V top = root + up * height - f * 7, back = root + up * (height * .53f) - axis * w,
          edge = back + axis * (w * 2);
        quad(root, back, top, edge, ink);
        V a = mix(back, root, .16f), b = mix(edge, root, .16f), tip = mix(top, root, .09f);
        quad(root, a, tip, b, accent);
        tri(root, tip, a, rgb(0xbf3940));
        taper(tip, b, 1, 3, sun);
        taper(root, tip, 2, 0, cream);
    };
    if (stego) {
        for (int i = 0; i < 5; ++i)
            plate(tail(.76f - i * .132f) + up * 7, 23 + i * 9, 9 + i * 2);
        for (int i = 0; i < 7; ++i) {
            float t = i / 6.f;
            plate(mix(hip, chest + f * 22, t) + up * 21, 31 + 29 * std::sin((t * .78f + .18f) * pi), 14);
        }
    }
    if (feather || carno)
        for (int j = 0; j < 18; ++j) {
            V root = mix(hip - f * 30, chest + f * 18, j / 17.f) + up * 26;
            V tip = root - f * (13 + j % 3 * 7) + up * (feather ? 26 + j % 4 * 5 : 11);
            taper(root, tip, 10, 0, ink);
            taper(root, mix(root, tip, .92f), 8, 0, j % 2 ? accent : light);
        }
    float rear = stego ? 45 : bronto ? 44 : 36, front = bronto ? 40 : stego ? 32 : 33;
    boneLink(hip, chest, rear, front, hide);
    limb(hip - up * (rear * .42f), chest - up * (front * .43f), rear * .535f, front * .51f, shade);
    taper(hip - up * (rear * .66f), chest + f * 13 - up * (front * .6f), 6, 10, cream);
    taper(hip + up * (rear * .64f), chest + up * (front * .64f), 10, 7, light);
    for (int i = 0; i < 8; ++i) {
        float t = i / 8.f;
        V root = mix(hip, chest, t) + up * std::lerp(rear, front, t) * .86f;
        taper(root, root - up * (i % 2 ? 18 : 31) - f * 8, 5, 0, stripe);
        disk(root - up * (i % 2 ? 26 : 39), 2.4f, light);
    }
    if (anky)
        for (int row = 0; row < 3; ++row)
            for (int j = 0; j < 6; ++j) {
                V base = mix(hip - f * 16, chest + f * 13, (j + .32f * (row % 2)) / 5.4f) +
                         up * (27 - row * 13);
                V a = base - V{14, 1}, b = base + V{12, 1}, tip = base + up * (17 + j % 2 * 4) - f * 5;
                quad(a, tip, b, base - up * 8, ink);
                tri(a + V{2, 0}, tip - up * 3, b - V{2, 0}, row ? light : accent);
                tri(tip - up * 3, b - V{2, 0}, base - up * 5, shade);
            }
    if (e.open || e.phase) {
        V q = mix(hip, chest, .54f);
        for (int i = 0; i < 3; ++i)
            taper(q + up * 17 + f * (8.f * i), q - up * 7 + f * (8.f * i - 7), 3, .6f,
                  e.open ? mint : sun);
    }
    leg(1, false);
    if (!biped)
        leg(1, true);
    if (biped) {
        V elbow = chest - up * 28 - f * 6 + s * 14, hand = elbow + f * (spino ? 29 : 17) + up * 6;
        elbow += up * (death.fold * 12);
        hand += up * (death.recoil * (bary ? 54 : 25) + death.fold * 12) + f * 23 * death.fold;
        boneLink(chest + s * 16, elbow, 9, 5, hide);
        boneLink(elbow, hand, 5, 3.5f, light);
        if (bary) {
            V hook = hand + axis * 35;
            limb(hand, hook, 7, 4, ink);
            taper(hand, hook, 5, 2, cream);
            taper(hook, hook - up * 28 - axis * 8, 5, 0, ink);
            taper(hook, hook - up * 22 - axis * 6, 3, 0, cream);
        }
        for (float i : {0.f, 6.f})
            taper(hand + f * i, hand + f * (6 + i) - up * 11, 3, 0, cream);
    }

    V skull = chest +
              f * (bronto  ? 70
                   : stego ? 65
                           : 48) +
              up * ((bronto  ? 91
                     : stego ? -21
                             : 21) *
                        (1 - collapse) +
                    roar * 19 - tell * 10);
    skull += f * (bite * 42) + up * (breath * 2 - bite * 19);
    // The long neck traces a wide arc while the smaller heads pitch forward.
    skull += f * ((bronto ? 73 : 19) * death.fold) +
             up * (death.recoil * (bronto ? 28 : 15) - death.fold * (trike ? 8 : 3));
    V neck = mix(chest, skull, .53f) + (bronto ? up * 19 - f * 10 : up * (biped ? 11 : -8));
    if (bronto)
        neck += up * (34 * std::sin(pi * death.t) - 19 * death.fold);
    axis = turn(axis, sign * (.09f * death.fold - .41f * death.recoil));
    float neckR = bronto ? 15 : stego ? 12 : 21;
    for (int layer = 0; layer < 2; ++layer) {
        float w = layer ? 0 : 2.7f;
        limb(chest, neck, 25 + w, neckR + w, layer ? hide : ink);
        limb(neck, skull, neckR + w, neckR * .76f + w, layer ? hide : ink);
    }
    taper(chest - up * 19, neck - up * neckR * .72f, 7, 4, cream);
    taper(neck - up * neckR * .72f, skull - up * neckR * .6f, 4, 3, cream);
    if (bronto)
        for (int j = 0; j < 7; ++j) {
            V q = mix(neck, skull, j / 7.f);
            disk(q - f * 6, 4 - j * .3f, accent);
        }
    if (trike) {
        skull += up * 7;
        V rim = skull - axis * 21 + up * 6;
        for (int i = 0; i < 17; ++i) {
            V d = dir(i * 2 * pi / 17);
            V end = rim + V{d.x * 43, d.y * 56};
            if (spines && i % 2 == 0) {
                V tip = end + d * 23 - axis * 19;
                taper(rim, tip, 12, 0, ink);
                taper(rim, mix(rim, tip, .92f), 9, 0, cream);
            }
            taper(rim, end, 15, 5, ink);
            taper(rim, mix(rim, end, .94f), 13, 3, i % 2 ? accent : cream);
        }
        oval(rim, 35, 44, ink);
        oval(rim, 32, 41, hide);
        for (int i = 0; i < 15; ++i) {
            V d = dir(i * 2 * pi / 15);
            V q = rim + V{d.x * 25, d.y * 33};
            taper(rim, q, .4f, 5, stripe);
            disk(q, 3, accent);
        }
    }
    if (feather)
        for (int i = 0; i < 11; ++i) {
            V root = skull - axis * 11 + up * (29 - i * 5.f);
            taper(root, root - axis * (35 + i % 3 * 7) + up * 15, 9, 0, accent);
        }
    float size = biped ? (spino || bary) ? 19 : 26 : trike ? 26 : anky ? 18 : 14;
    V snout = skull + axis * (biped ? (spino || bary) ? 66 : 47 : trike ? 34 : 20);
    float open =
        roar + (wind && biped ? tell : 0) + (e.move == Jaws && active ? 1 - sat(e.age / 10.f) : 0);
    V chin = snout - up * (size * .88f + open * 28) - axis * 5;
    boneLink(skull - up * 6, chin, size * .57f, size * .31f, shade);
    taper(skull - up * 10, chin - up * 3, 5, 3, cream);
    if (biped) {
        tri(skull, chin, snout, rgb(0x682034));
        for (int i = 0; i < 6; ++i) {
            float t = .24f + i * .136f;
            V q = mix(skull, chin, t);
            taper(q, q + up * (i % 2 ? 9 : 6), 3.4f, 0, cream);
        }
    }
    float noseR = (spino || bary) ? 9 : size * .58f;
    boneLink(skull + up * 5, snout, size, noseR, hide);
    taper(skull + up * size, snout + up * noseR * .65f, 6, 2, light);
    V lip = skull - up * size * .46f, nose = snout - up * noseR * .85f;
    stroke(lip, nose, 4, ink);
    if (biped)
        for (int i = 0; i < 7; ++i) {
            V q = mix(lip, nose, .12f + i * .14f);
            taper(q, q - up * (i % 2 ? 8 : 11), 3.5f, 0, bone);
        }
    if (carno || trike) {
        for (float i : {-1.f, 1.f}) {
            V base = skull + up * (22 + i * 3) + s * (i * 9);
            V tip = base +
                    axis * (spines  ? 24
                            : trike ? 62
                                    : 6) +
                    up * (trike ? 26 + i * 12 : 33) + s * (carno ? i * 24 : 0);
            taper(base, tip, 11, 0, ink);
            taper(base, mix(base, tip, .9f), 8, 0, cream);
            taper(base, mix(base, tip, .69f), 4, 0, rgb(0xeaa853));
        }
        if (trike) {
            taper(snout, snout + axis * 20 + up * 31, 10, 0, ink);
            taper(snout, snout + axis * 17 + up * 27, 7, 0, cream);
        }
    }
    if (spino)
        plate(skull + up * 9, 24, 11);
    for (int j = 0; j < 3; ++j) {
        V cheek = skull - axis * (size * .53f) + up * (j * 4.f + 1);
        taper(cheek, cheek + axis * (6.f + j * 2), 1.3f, 0, shade);
    }
    V eye = skull + axis * (size * .37f) + up * (size * .41f);
    if (death.t > .67f) {
        stroke(eye - axis * 7, eye - up * 2, 3, ink);
        stroke(eye - up * 2, eye + axis * 7, 3, ink);
    } else {
        disk(eye, 6.2f, ink);
        disk(eye, 4.4f, wind ? red : sun);
        disk(eye + axis * 1.5f, 2, ink);
        disk(eye + up * 2, 1, bone);
    }
    taper(eye - axis * 11 + up * 10, eye + axis * 10 + up * 2, 4, 1, ink);
    disk(snout + up * 3, 2.6f, ink);
}
} // namespace salt
