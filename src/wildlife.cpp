#include "paint.hpp"

namespace salt {
namespace {
struct Markings {
    unsigned skin, shadow, crest;
};
constexpr Markings markings[] = {{0x99377a, 0x58245c, 0xffb14d}, // Pterodactyl
                                 {0xd9eef3, 0x3c6281, 0xff8e32}, // Ichthyornis
                                 {0x38b89e, 0x144264, 0xff613d}, // Dilophosaurus
                                 {0xe2ae24, 0x875027, 0xffee91}, // Compsognathus
                                 {0x5373ac, 0x303d73, 0xffda89}, // Pachycephalosaurus
                                 {0x4762b4, 0x293970, 0x52eeff}, // Cryolophosaurus
                                 {0x5e4f8c, 0x312752, 0xff8726}, // Dimetrodon
                                 {0xdf5030, 0x642243, 0xffe861}, // Guanlong
                                 {0x509441, 0x214747, 0xbfe375}, // Deinosuchus
                                 {0x9b538e, 0x3b275a, 0xffca76}, // Therizinosaurus
                                 {0x206c86, 0x193252, 0x5bf2d2}, // Velociraptor
                                 {0x8c3659, 0x441d49, 0xffae65}, // Utahraptor
                                 {0x297579, 0x1b3b54, 0xf19b42}, // Kentrosaurus
                                 {0xa33c34, 0x48223c, 0xfbe456}, // Allosaurus
                                 {0x23638b, 0x1c3659, 0xff8052}, // Suchomimus
                                 {0xc05b32, 0x682445, 0xffda54}, {0x427e95, 0x173764, 0xff8546},
                                 {0x542b8b, 0x242356, 0xffd261}, {0x168ea2, 0x30457e, 0xff9d3b},
                                 {0xba4971, 0x592673, 0xffd969}, {0x41449a, 0x221e57, 0xf7ad35}};
} // namespace
void Paint::wildlife(const Enemy &e, V p) {
    auto m = markings[e.type - Ptero];
    Color hide = e.flash > 4 ? bone : rgb(m.skin), shade = rgb(m.shadow), crest = rgb(m.crest);
    if (e.type == Raptor) {
        crest = e.phase ? red : std::array{sun, mint, rgb(0xff835a)}[e.rank];
        if (e.rank == 1)
            hide = e.flash > 4 ? bone : rgb(0x8248a1);
    }
    auto entry = e.entrance(alpha);
    bool attack = e.mode == Mode::Commit;
    float ready = e.mode == Mode::Wind ? sat(float(e.age) / e.duration) : entry.roar;
    float t = attack ? sat(float(e.age) / e.duration) : 0;
    auto death = e.defeat(alpha);
    float fall = e.mode == Mode::Down ? .64f : death.fold;
    float breath = std::sin(time * 4 + e.id) * (1 - death.fold);
    float stride = std::sin(e.gait) * (1 - death.fold);
    V up{0, -1}, f = project(e.face), side = project(perp(e.face)), axis = unit(f);
    auto part = [&](V a, V b, float r, float w, Color col) {
        limb(a, b, r + 2, w + 2, ink);
        limb(a, b, r, w, col);
    };
    auto barb = [&](V root, V tip, float w, Color col) {
        taper(root, tip, w + 1.8f, 0, ink);
        taper(root, mix(root, tip, .89f), w, 0, col);
    };
    auto eye = [&](V v) {
        if (death.t > .43f) {
            stroke(v - V{4, 0}, v + V{4, 1}, 2.4f, ink);
            return;
        }
        disk(v, 3.9f, ink);
        disk(v, 2.63f, (ready > .58f) ? red : sun);
        disk(v + axis, 1, ink);
        taper(v - axis * 6 + up * 6, v + axis * 5 + up * 2, 2, 1, ink);
    };
    if (e.flyer()) {
        bool portrait = !e.id && e.mode == Mode::Circle;
        bool giant = e.type == Quetz, gull = e.type == Gull || e.type == Archae;
        float lift = e.flightLift(), flap = e.flap(time);
        if (e.mode == Mode::Dead) {
            lift = e.lastLift * (1 - death.t * death.t);
            flap = std::sin(death.t * pi * (giant ? 5 : 3)) * (1 - fall);
        }
        float span = (giant ? 153 : gull ? 61 : 89) * (.34f + .66f * lift + .32f * death.recoil);
        V center = p + up * ((19 + lift * (48 + 7 * flap)) * (1 - .55f * fall));
        // Foreshorten wings, keeping the hinge visible in a side-on pass.
        V wide = unit(side + V{0, side.y >= 0 ? .19f : -.19f});
        auto wing = [&](float s) {
            V fan = giant ? unit(wide * s + V{-.32f, .13f} - axis * .28f) : wide * s;
            V joint = center + wide * (span * .46f * s) + f * 17 + up * (flap * span * .42f + 11);
            V tip = center + wide * (span * s) - f * 21 +
                    up * (span * .51f * std::sin(time * (gull ? 17 : 11) + e.id - .77f));
            if (giant) {
                // Sweep the far wing back in profile so it still reads against the near one.
                float far = wide.y * s < 0 ? 1.f : -1.f;
                joint = center + fan * span * .34f + up * (33 + flap * 22) + axis * (far * 24);
                tip = center + fan * span * .8f + up * (29 + std::sin(time * 11 + e.id - .77f) * 36) -
                      axis * (56 - far * 37);
            }
            if (portrait) {
                // Open the wings in a three-quarter view within the guide medallion.
                float w = giant ? 124 : gull ? 66 : 88;
                joint = center + V{s * .52f, -.28f} * w;
                tip = center + V{s * 1.13f, -.63f + s * .16f} * w;
            }
            // One wing catches the air first. The wrists then fold over the back.
            if (e.mode == Mode::Dead) {
                float fold = sat(death.fold * (s > 0 ? 1.6f : 1.f));
                float size = giant ? 2.f : 1.f;
                joint += up * (s * death.recoil * size * 24);
                joint = mix(joint, center + (wide * (s * 18) - f * 12 + up * 14) * size, fold);
                tip = mix(tip, center + (wide * (s * 26) - f * 36 + up * (death.bounce * 8 - 5)) * size,
                          fold);
            }
            V rear = center - f * (giant ? 44 : 24);
            tri(center, joint, tip, ink);
            tri(rear, center, tip, ink);
            tri(rear, joint, tip, shade);
            tri(rear, center, joint, hide);
            for (int i = 1; i < 6; ++i) {
                V q = mix(joint, tip, i / 6.f);
                if (gull)
                    barb(q, q - f * (31 - i * 2) + wide * s * 9, 5, shade);
                else
                    taper(q, rear, 1.4f, 0, crest);
            }
            stroke(center, joint, 6, ink);
            stroke(joint, tip, 4, ink);
            taper(center, joint, 2, 1.5f, crest);
            taper(joint, tip, 1.5f, 0, cream);
        };
        float far = wide.y > 0 ? -1 : 1;
        if (e.type == Rhampho) {
            V tail = center - f * 72 - up * (flap * 11);
            part(center, tail, 4, 1, shade);
            taper(tail + f * 9, tail - f * 17, 7, 0, crest);
        }
        if (e.type == Archae)
            for (int i = -2; i <= 2; ++i)
                barb(center, center - f * 52 + side * 8 * i, 6, i % 2 ? crest : hide);
        wing(far);
        if (giant) {
            part(center - f * 30, center + f * 19, 13, 22, hide);
            for (int i = 0; i < 4; ++i)
                barb(center - f * (i * 8), center - f * (i * 11 + 18) + up * 32, 9, crest);
        }
        part(center - f * 20, center + f * 8, 6, 12, hide);
        for (float s : {-1.f, 1.f})
            barb(center - f * 10 + side * s * 5, center - f * 24 - up * 12 + side * s * 9, 3, cream);
        wing(-far);
        V head = center + f * (giant ? 52 : 21) + up * ((giant ? 32 : 9) + ready * 8);
        head += up * ((giant ? 21 : 10) * death.recoil - (giant ? 33 : 10) * death.fold);
        if (giant) {
            part(center + f * 12, head, 17, 13, hide);
            part(center + f * 17 - up * 8, head - up * 6, 6, 5, cream);
            barb(head, head - axis * 30 + up * 42, 16, e.phase ? red : crest);
            barb(head, head + axis * 81 - up * (13 + ready * 16 + entry.roar * 12), 13, crest);
        }
        part(center + f * 6, head, 8, 10, hide);
        if (!gull)
            barb(head, head - axis * 30 + up * 19, 8, crest);
        barb(head - up * 2,
             head +
                 axis * (giant  ? 83
                         : gull ? 24
                                : 43) -
                 up * (5 + t * 8),
             8, gull ? crest : cream);
        eye(head + up * 2 + axis * 3);
        if (e.airborne() && !e.arriving() && !portrait) {
            V shadow = project(e.p);
            for (int i = 0; i < 3; ++i)
                disk(shadow - up * (13 + i * 8.f), 1.3f, cream);
        }
        return;
    }

    bool spiked = e.type == Kentro, hooked = e.type == Sucho;
    bool croc = e.type == Croc, low = croc || e.type == Sail || spiked || e.type == Proto,
         pack = e.type == Raptor || e.type == Utah;
    float k = e.radius() / 22.f;
    float leap = attack && (e.move == Leap || e.move == Pounce)
                     ? std::sin(pi * t) * (e.move == Leap ? 71 : 20)
                     : 0;
    float height = (low ? 17.f : 32.f) * k * (1 - fall * .7f) + leap + breath * 1.8f +
                   std::abs(stride) * 2 - ready * 8 - entry.crouch * 11 + entry.roar * 15;
    if (e.mode == Mode::Dead)
        height += 60 * e.lastLift * (1 - death.t * death.t);
    V hip = p - f * (low ? 19 : 9) * k + up * height;
    V chest = p + f * (low ? 18 : 12) * k + up * (height + (e.type == Theri ? 16 : 4));
    chest += up * (death.recoil * 9 - death.fold * (e.type == Theri ? 15 : 4)) * k;
    auto leg = [&](float s, bool front) {
        V root = front ? chest : hip;
        float cycle = s * (front ? -1 : 1);
        V foot = p + side * (s * k * (low ? 16 : 9)) +
                 f *
                     ((front ? 19.f
                       : low ? -18.f
                             : 0.f) +
                      cycle * (stride * 13 - 7)) *
                     k +
                 up * (leap + std::max(0.f, cycle * std::cos(e.gait)) * 6);
        foot += (up * 14 - f * 16) * (entry.tuck + death.recoil * .57f);
        foot = mix(foot, p + (side * (s * 13) + f * (front ? 29 : -22 + s * 8)) * k, death.fold);
        V knee = mix(root, foot, .39f) + f * (low ? 6 : 13) * k;
        V heel = mix(knee, foot, .61f) - f * (low ? 4 : 10) * k;
        Color color = side.y * s < 0 ? shade : hide;
        part(root, knee, 10 * k, 6 * k, color);
        part(knee, heel, 5 * k, 3 * k, shade);
        limb(heel, foot, 4 * k, 3 * k, ink);
        for (int i = 0; i < 2; ++i)
            barb(foot + side * i * 5, foot + f * (12 - i * 4) + side * i * 6, 3 * k, cream);
        if (pack)
            barb(foot, foot + axis * 12 + up * 11, 3.6f, sun);
    };
    float far = side.y > 0 ? -1 : 1;
    leg(far, false);
    if (low)
        leg(far, true);
    V tail = hip + project(e.tail) * (low ? 63 : 56) * k + up * (breath * 6 + (pack ? 12 : -5));
    if (e.sweeping())
        tail = mix(tail, p + project(e.tail) * (patterns[e.move].length - clubRadius) + up * 10,
                   e.sweepReach(e.age + alpha - 1));
    tail += up * (death.tail - (pack ? 17 : 1) * death.fold);
    V mid = mix(hip, tail, .48f) + side * std::sin(time * 3 + e.id) * (10 - 10 * death.fold);
    part(hip, mid, k * 12, k * 7, hide);
    barb(mid, tail, 8 * k, hide);
    for (int j = 0; j < 4; ++j) {
        V a = mix(mid, tail, .2f * j);
        stroke(a - up * (7 - j), a + up * (7 - j), 3, shade);
        if (croc || pack)
            barb(a, a - f * 11 + up * 13, 4, crest);
    }
    if (spiked) {
        for (int i = 0; i < 13; ++i) {
            float u = i / 12.f;
            V root = (u < .43f ? mix(chest, hip, u / .43f) : mix(hip, tail, (u - .43f) / .57f)) +
                     up * (u > .5f ? 2 : 10);
            V spike = root - f * (12 + u * 24) + up * (20 + 11 * std::sin(i * 2.f) + ready * 11);
            barb(root, spike, 8, i % 2 ? cream : crest);
        }
        if (e.sweeping())
            for (int s : {-1, 1})
                barb(tail, tail - f * 20 + side * (18.f * s) + up * 13, 7, cream);
    }
    if (e.type == Sail) {
        for (int i = 0; i < 13; ++i) {
            V root = mix(hip - f * 10, chest + f * 4, i / 12.f);
            V top = root + up * (21 + std::sin(pi * i / 12) * 28) * (1 - .6f * death.fold) -
                    f * (8 + 16 * death.fold);
            taper(root, top, 6, 3, ink);
            taper(root, top - up * 3, 5, 2, i % 2 ? crest : red);
        }
    }
    if (croc || pack || e.type == Theri)
        for (int j = 0; j < 7; ++j) {
            V root = mix(hip, chest, j / 6.f) + up * 8;
            barb(root, root - f * (pack ? 18 : 7) + up * (pack ? 19 : 15), 5, crest);
        }
    part(hip, chest, 14 * k, 12 * k, hide);
    taper(hip - up * (10 * k), chest - up * (8 * k), 3 * k, 6 * k, cream);
    for (int j = 0; j < 4; ++j) {
        V q = mix(hip, chest, j * .23f) + up * 11 * k;
        taper(q, q - up * (13 * k) - f * 6, 3 * k, 0, shade);
    }
    leg(-far, false);
    if (low)
        leg(-far, true);
    if (!low) {
        V elbow = chest - up * 14, hand = elbow + f * 15 + up * 5;
        if (e.type == Theri)
            hand += f * (8 + 19 * std::sin(pi * t)) + up * (15 * ready);
        elbow += up * (12 * death.fold);
        hand += up * (22 * death.recoil + 9 * death.fold) + f * (11 * death.fold);
        part(chest, elbow, 5 * k, 3 * k, hide);
        limb(elbow, hand, 4, 3, shade);
        for (int i = 0; i < 3; ++i)
            barb(hand + up * i * 3, hand + f * (e.type == Theri ? 36 : 8) - up * (10 - 6 * i), 2.4f,
                 cream);
    }
    V head = chest + f * (low ? 17 : 16) * k + up * ((low ? 3 : 14) * k - ready * 7);
    if (e.type == Theri)
        head += up * 11;
    if (e.type == Allo) {
        for (int i = 0; i < 7; ++i) {
            V root = mix(hip, chest, float(i) / 7) + up * 12;
            barb(root, root + up * (21 + 5 * std::sin(i * 4.f)) - axis * 10, 6, i % 2 ? red : crest);
        }
        head += up * 4;
    }
    if (hooked) {
        head += up * 8;
        for (int i : {-1, 1}) {
            V hook = chest + side * (i * 13) + axis * (26 + ready * 14) - up * 16;
            part(chest, hook, 7, 4, hide);
            barb(hook, hook + axis * 9 - up * 21, 5, cream);
        }
    }
    head += up * (death.recoil * (pack ? 19 : 12) * k);
    head = mix(head, chest + f * (24 * k) - up * (1 + 3 * death.bounce), death.fold);
    if (e.type == Dilo) {
        for (int i = 0; i < 12; ++i) {
            V d = dir(i * pi / 6);
            V tip = head + d * (19 + ready * 15 + death.recoil * 10 - death.fold * 9);
            taper(head, tip, 4, 7, ink);
            taper(head, tip - d * 3, 3, 6, i % 2 ? crest : sun);
        }
    }
    part(chest, head, k * 9, k * 10, hide);
    V snout = head + axis *
                         (croc              ? 36
                          : hooked          ? 32
                          : e.type == Allo  ? 22
                          : e.type == Theri ? 11
                                            : 16) *
                         k;
    if (e.type == Allo) {
        barb(head + up * 8, head + up * 30 + axis * 9, 7, crest);
        barb(head + up * 6 - axis * 8, head + up * 20 - axis * 13, 6, red);
    }
    if (e.type == Utah) {
        for (int j = 0; j < 6; ++j)
            barb(mid + f * j * 4, tail + up * (24 - j * 7) - axis * 12, 5, j % 2 ? crest : cream);
    }
    if (e.type == Proto) {
        V rim = head - axis * 13 + up * 7;
        oval(rim, 17, 24, ink);
        oval(rim, 15, 22, crest);
        oval(rim, 11, 18, shade);
        for (int i = 0; i < 7; ++i)
            disk(rim + dir(i * .58f + 3) * 13, 2.6f, cream);
        barb(snout, snout + axis * 11 + up * 15, 6, cream);
    } else if (e.type == Ovi) {
        oval(head + up * 11, 9, 15, ink);
        oval(head + up * 11, 7, 13, crest);
        barb(snout, snout + axis * 8 - up * 11, 7, sun);
    } else if (e.type == Troodon) {
        for (int i = 0; i < 5; ++i)
            barb(chest + up * 7 - axis * i * 6, chest + up * 23 - axis * (i * 8 + 11), 6,
                 i % 2 ? cream : crest);
    } else if (e.type == Pachy) {
        disk(head + up * 7, 16, ink);
        disk(head + up * 7, 14, crest);
        oval(head + up * 14, 8, 4, bone);
        for (int i = 0; i < 4; ++i)
            barb(head - axis * 8 + up * i * 4, head - axis * (24 - i) + up * i * 6, 4, cream);
    } else if (e.type == Cryo || e.type == Guan || pack) {
        for (int j = 0; j < 5; ++j) {
            V base = head + axis * (7 - j * 4.f) + up * (7 * k);
            barb(base, base - axis * (pack ? 21 : 7) + up * (j == 2 ? 22 : 16), 4, crest);
        }
    }
    V chin = snout - up * (7 + ready * (croc ? 14 : 7));
    part(head - up * 4, chin, 6 * k, 3.8f, cream);
    part(head, snout, 9 * k, 5 * k, hide);
    for (int i = 0; i < (croc ? 9 : 4); ++i) {
        V q = mix(head, snout, float(i) / (croc ? 9 : 4)) - up * 5 * k;
        taper(q, q - up * (3 + ready * 5), 1.8f, 0, bone);
    }
    if (e.type == Allo) {
        taper(head + up * 10 - axis * 4, head + up * 18 + axis * 14, 4, 1, crest);
        for (int j = 0; j < 3; ++j)
            barb(head + up * 7 - axis * 8, head - axis * (21 + j * 4) + up * (6 + j * 6), 4, red);
    }
    eye(head + up * 4 + axis * 4);
    if (croc && (e.mode == Mode::Approach || e.mode == Mode::Enter)) {
        oval(p, 73, 21, rgb(0x286564, 157));
        arc(p, 67, 18, 0, pi, 2, rgb(0xbbe1aa, 210));
    }
}
} // namespace salt
