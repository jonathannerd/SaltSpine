#include "paint.hpp"
#include <initializer_list>
namespace salt {
namespace {
// Small convex facets keep the painted edges sharp at both render resolutions.
void facet(std::initializer_list<V> points, Color color) {
    auto first = points.begin();
    for (auto it = first + 2; it != points.end(); ++it)
        tri(*first, *(it - 1), *it, color);
}
void sunset(float t) {
    DrawRectangleGradientV(0, 0, 1280, 378, rgb(0x226282), rgb(0xffbd8b));
    DrawRectangleGradientV(0, 104, 1280, 255, rgb(0xfb8674, 0), rgb(0xffb56b));
    V solar{701, 222};
    for (int i = 10; i > 0; --i)
        disk(solar, 119 + i * 15, rgb(0xffce6e, 11));
    disk(solar, 117, rgb(0xffda72));
    disk(solar, 112, rgb(0xffed9e));
    disk(solar - V{0, 7}, 104, rgb(0xfff2bd));
    Random rng{39212};
    for (int i = 0; i < 31; ++i) {
        V p{rng.get(395, 1300) + 12 * std::sin(t * .14f + i), rng.get(30, 314)};
        float size = rng.get(46, 193);
        Color tint = rgb(0xffc687, 125);
        taper(p, p + V{size, 0}, rng.get(2, 7), 0, tint);
        taper(p, p - V{size * .38f, 0}, 3.2f, 0, tint);
        if (i % 3 == 0)
            taper(p + V{0, 9}, p + V{size * .71f, 9}, 1.3f, 0, cream);
    }
    for (int i = 0; i < 3; ++i) {
        V p{551.f + i * 67 + std::sin(t * .22f + i) * 12, 110.f - i * 19 + 7 * std::sin(t * .8f + i)};
        float scale = i == 1 ? 1.f : .62f;
        float flap = std::sin(2.7f * t + i * 2.f) * 12;
        for (float s : {-1.f, 1.f}) {
            V wrist = p + V{s * 16, -9 + flap * .32f} * scale;
            taper(p, wrist, 4 * scale, 2.2f * scale, ink);
            taper(wrist, wrist + V{24 * s, -1 + flap} * scale, 2.3f * scale, 0, ink);
        }
        taper(p + V{-8, 6} * scale, p + V{12, -6} * scale, 2.5f * scale, 0, ink);
    }
    for (int layer = 0; layer < 2; ++layer) {
        Color shade = rgb(layer ? 0x316577 : 0xaa6f69);
        for (int i = 0; i < 14; ++i) {
            float x = rng.get(360, 1320);
            float h = rng.get(26, 141) * (std::abs(x - 709) < 110 ? .3f : 1.f);
            V peak{x, 374 - h + layer * 21};
            facet({peak,
                   {x + 28, peak.y + 4},
                   {x + 67, 353},
                   {x + 134, 380},
                   {x - 124, 380},
                   {x - 38, peak.y + h * .34f}},
                  shade);
            tri(peak, {x + 28, peak.y + 4}, {x + 58, 343}, rgb(0xffb96c, 80));
        }
    }
    DrawRectangleGradientV(0, 374, 1280, 156, rgb(0x167383), rgb(0x2cd5bc));
    stroke({0, 375}, {1280, 375}, 4, rgb(0xffda87));
    for (int i = 0; i < 360; ++i) {
        V p{rng.get(360, 1290), rng.get(377, 516)};
        p.x += std::sin(i + t * 1.3f) * 9;
        bool bright = std::abs(p.x - solar.x) < rng.get(12, 132);
        taper(p, p + V{rng.get(7, 64), 0}, rng.get(.5f, 2.4f), 0,
              bright ? rgb(0xffeb96, 215) : rgb(0xabffdc, 115));
    }
    DrawRectangleGradientV(0, 516, 1280, 204, rgb(0xffbf65), rgb(0xd16541));
    for (int i = 0; i < 74; ++i) {
        float x = i * 18.f;
        auto shore = [&](float u) {
            return V{u, 491 + 13 * std::sin(u * .02f + t * .55f) + 6 * std::cos(u * .044f - t * .75f)};
        };
        V a = shore(x), b = shore(x + 18);
        quad(a, b, {b.x, 525}, {a.x, 525}, rgb(0xffbe68));
        stroke(a, b, 12, rgb(0xffe8a2));
        taper(a - V{6, 9}, b - V{0, 7}, 3, 0, bone);
    }
    for (int i = 0; i < 250; ++i) {
        V p{rng.get(400, 1300), rng.get(524, 725)};
        taper(p, p + V{rng.get(4, 42), -1}, rng.get(.8f, 3), 0, rgb(i % 2 ? 0x944346 : 0xffec94, 127));
    }
}
void rex(float t) {
    Color shadow = rgb(0x15263b), deep = rgb(0x203957), base = rgb(0x24657b), light = rgb(0x469c9f),
          gold = rgb(0xffbe57), throat = rgb(0xffbe74), rust = rgb(0xda5440);
    float breath = std::sin(t * 1.75f) * 4;
    oval({1100, 565}, 311, 31, rgb(0x782f42, 156));
    oval({1058, 564}, 211, 16, rgb(0x502b45, 163));
    auto foot = [&](V p, bool near) {
        limb(p - V{-17, 56}, p, 17, 23, shadow);
        taper(p - V{-15, 60}, p, 11, 16, near ? base : deep);
        for (int j = 0; j < 3; ++j) {
            V toe = p + V{-54.f + j * 16, 7.f + j * 4};
            limb(p, toe, 19, 10, shadow);
            limb(p - V{0, 4}, toe - V{0, 3}, 12, 5, near ? base : deep);
            tri(toe + V{5, -9}, toe + V{-19, 10}, toe + V{5, 5}, shadow);
            tri(toe + V{2, -6}, toe + V{-14, 7}, toe + V{3, 3}, cream);
        }
    };
    // Far leg bends forward at the knee and back at the ankle.
    limb({1079, 309}, {970, 427}, 67, 41, shadow);
    limb({970, 427}, {1023, 489}, 41, 22, shadow);
    limb({1072, 312}, {971, 426}, 46, 31, deep);
    limb({970, 428}, {1023, 489}, 32, 14, deep);
    oval({982, 551}, 68, 10, rgb(0x43273e, 198));
    foot({1007, 539}, false);
    // Tail and back.
    float sway = 16 * std::sin(t * 1.27f);
    V tail{1392, 215 + sway};
    limb({1116, 248}, tail, 119, 32, shadow);
    taper({1110, 225}, tail, 90, 22, base);
    taper({1100, 175}, tail, 51, 8, light);
    V loin{1107, 243 + breath * .4f};
    V ribs{1018, 255 + breath}, neck{926, 182 + breath};
    V nape{824 + 5 * std::sin(t * 1.7f), 159 + breath};
    limb(ribs, loin, 117, 129, shadow);
    limb(ribs, neck, 116, 86, shadow);
    limb(neck, nape, 86, 62, shadow);
    limb(ribs, loin, 107, 119, base);
    limb(ribs, neck, 107, 76, base);
    limb(neck, nape, 76, 54, base);
    facet({nape + V{-12, 42}, neck + V{-29, 68}, ribs + V{-73, 93}, ribs + V{9, 75}, neck + V{7, 30},
           nape},
          deep);
    taper(nape + V{2, 43}, neck + V{-29, 68}, 14, 16, throat);
    taper(neck + V{-29, 68}, ribs + V{-42, 90}, 16, 3, throat);
    taper(nape + V{3, -48}, neck + V{8, -74}, 8, 5, light);
    for (int i = 0; i < 5; ++i) {
        V fold = neck + V{-33.f + i * 21, -30.f + i * 9};
        taper(fold, fold + V{-24, 70}, 6, 0, deep);
        taper(fold + V{4, 5}, fold + V{-16, 50}, 3, 0, light);
    }
    facet({{944, 305 + breath},
           {934, 240 + breath},
           {1095, 327},
           {1030, 368 + breath},
           {980, 371 + breath},
           {927, 349 + breath}},
          deep);
    facet({{928, 304 + breath},
           {975, 309 + breath},
           {1047, 346},
           {1007, 362 + breath},
           {965, 351 + breath}},
          rgb(0xb97358));
    tri({935, 304 + breath}, {974, 332 + breath}, {950, 350 + breath}, throat);
    // A warm rim runs along the crest, fading into bands down the flank.
    auto ridge = [&](float x) {
        float u = (x - 1080) / 166.f;
        return V{x, 111 + 32 * u * u + breath * .6f};
    };
    for (int j = 0; j < 13; ++j) {
        float x = 903 + 34 * j;
        V a = ridge(x), b = ridge(x + 34);
        quad(a, b, b + V{0, 46}, a + V{0, 46}, base);
        stroke(a, b, 7, shadow);
        stroke(a + V{0, 4}, b + V{0, 4}, 4, gold);
        float height = 54 + 36 * std::sin(j * 1.76f);
        taper(a + V{15, 7}, a + V{-6, height + 26}, 16, 0, deep);
        taper(a + V{14, 7}, a + V{1, height * .76f}, 9, 0, rust);
        taper(b + V{-3, 8}, b + V{-10, 31}, 4, 0, light);
    }
    for (int j = 0; j < 42; ++j) {
        V p{974.f + (j * 47) % 254, 180.f + (j * 51) % 90 + breath};
        taper(p, p + V{12, -3}, 2.5f, 0, j % 3 ? light : deep);
    }
    auto arm = [&](V p, Color col) {
        V joint = p + V{17, 32}, palm = p + V{-26, 47};
        limb(p, joint, 16, 11, shadow);
        limb(joint, palm, 11, 9, shadow);
        limb(p, joint, 10, 6, col);
        limb(joint, palm, 6, 4, col);
        for (float d : {0.f, 10.f}) {
            V a = palm + V{d, 0};
            limb(palm, a + V{-12, 11}, 7, 4, ink);
            taper(a + V{-12, 11}, a + V{-9, 24}, 4, 0, cream);
        }
    };
    arm({954, 335 + breath}, deep);
    arm({1008, 310 + breath}, light);
    // Broad thigh, shin and planted three-toed foot.
    V hip{1136, 281 + breath}, knee{1071, 411}, ankle{1176, 499};
    limb(hip, knee, 88, 53, shadow);
    limb(knee, ankle, 53, 23, shadow);
    limb(hip, knee, 79, 44, base);
    limb(knee, ankle, 44, 16, base);
    facet({{1043, 392}, {1092, 282}, {1122, 262}, {1087, 370}, {1046, 422}}, light);
    facet({{1079, 423}, {1123, 350}, {1214, 284}, {1192, 360}, {1139, 427}, {1188, 490}, {1166, 502}},
          deep);
    for (int j = 0; j < 4; ++j) {
        V p{1207.f - 12 * j, 275.f + j * 27};
        taper(p, p - V{58, 10}, 13, 0, deep);
        taper(p, p - V{42, 12}, 4, 0, rust);
    }
    taper({1034, 399}, {1098, 450}, 5, 0, throat);
    oval({1131, 585}, 75, 11, rgb(0x43273e, 202));
    foot({1158, 570}, true);
    // Articulate the whole skull at the neck, with a second hinge for the jaw.
    EndMode2D();
    float call = std::pow(sat(std::sin(t * 1.55f)), 4.f);
    V pivot = nape + V{-11 * call, 3 - 11 * call};
    BeginMode2D({rv(pivot * 2), {922, 211}, -12.f + 7 * call, 1.86f});
    V hinge{914, 268};
    float opening = .08f + .17f * call + .037f * std::sin(t * 3);
    auto jaw = [&](V p) { return hinge + turn(p - hinge, -opening); };
    V chin = jaw({764, 379}), lip = jaw({728, 345});
    // Leave sky between the teeth ahead of the tongue.
    facet({hinge, {804, 270}, jaw({848, 317}), jaw({775, 348}), chin, {904, 329}}, shadow);
    tri({833, 276}, jaw({868, 314}), {901, 291}, rgb(0x863444));
    tri(jaw({764, 347}), jaw({847, 310}), jaw({882, 319}), rgb(0xef6651));
    facet({lip, chin, jaw({849, 367}), {938, 311}, {950, 256}}, shadow);
    for (int j = 0; j < 11; ++j) {
        V a = jaw({745.f + 12 * j, 346.f - 4 * j});
        tri(a, a + V{3, -(12.f + j % 3 * 3)}, a + V{10, -3}, cream);
    }
    facet({jaw({740, 348}), jaw({767, 371}), jaw({844, 358}), {927, 307}, {886, 299}}, base);
    facet({jaw({741, 348}), jaw({767, 367}), jaw({808, 358}), {899, 303}}, light);
    taper(jaw({753, 359}), jaw({839, 356}), 7, 0, throat);
    // Squared snout, heavy brow and cheek arch.
    facet({{867, 227},
           {697, 276},
           {687, 247},
           {702, 208},
           {784, 179},
           {821, 129},
           {890, 112},
           {940, 140},
           {970, 210},
           {948, 284},
           {912, 312},
           {851, 283},
           {772, 297},
           {708, 294},
           {697, 276}},
          shadow);
    facet({{693, 261}, {704, 288}, {768, 296}, {863, 279}, {829, 255}}, ink);
    for (int j = 0; j < 12; ++j) {
        V a{711.f + 12 * j, 282.f + (j < 5 ? j * .75f : 4.f - (j - 5) * 2.f)};
        tri(a, a + V{4.f, 14.f + (j % 4 == 2 ? 9.f : 2.f)}, a + V{11, -1}, cream);
    }
    facet({{854, 211},
           {701, 267},
           {697, 247},
           {710, 215},
           {794, 186},
           {825, 140},
           {883, 122},
           {930, 148},
           {960, 210},
           {937, 272},
           {903, 303},
           {852, 269},
           {776, 286},
           {713, 281},
           {701, 267}},
          base);
    facet(
        {{704, 245}, {715, 215}, {792, 186}, {831, 146}, {885, 124}, {940, 166}, {865, 163}, {835, 203}},
        light);
    facet({{709, 220}, {768, 193}, {797, 181}, {831, 139}, {895, 120}, {861, 149}, {807, 202}}, rust);
    taper({704, 217}, {799, 183}, 5, 2, gold);
    taper({792, 188}, {838, 136}, 5, 0, gold);
    facet({{701, 266}, {765, 260}, {823, 241}, {864, 250}, {821, 272}, {774, 287}, {711, 281}}, deep);
    taper({709, 277}, {837, 264}, 3, 0, throat);
    facet({{889, 202}, {949, 181}, {920, 219}, {938, 264}, {897, 292}, {864, 250}}, deep);
    tri({879, 227}, {920, 207}, {895, 266}, base);
    taper({881, 238}, {895, 285}, 5, 0, light);
    tri({730, 235}, {754, 222}, {739, 243}, shadow);
    tri({770, 237}, {808, 207}, {800, 238}, deep);
    tri({781, 233}, {804, 216}, {797, 234}, shadow);
    for (int j = 0; j < 8; ++j)
        disk({716.f + 13 * j, 268.f - j * .77f}, 2.1f, shadow);
    facet({{805, 194}, {839, 158}, {899, 154}, {871, 199}, {827, 213}}, shadow);
    oval({842, 188}, 19, 15, rust);
    disk({840, 188}, 12, sun);
    oval({835, 190}, 4, 10, ink);
    disk({833, 185}, 3, bone);
    taper({811, 191}, {896, 145}, 13, 3, shadow);
    taper({802, 185}, {881, 141}, 10, 2, rust);
    taper({799, 179}, {873, 138}, 4, 0, gold);
    taper({824, 211}, {870, 202}, 3, 0, light);
    for (int j = 0; j < 3; ++j)
        taper({891.f + 14 * j, 146.f + j * 5}, {877.f + 11 * j, 176.f + j * 10}, 5, 0, base);
    EndMode2D();
    BeginMode2D({{}, {}, 0, 2});
}
void foliage(V p, float length, float angle, Color color) {
    V d = dir(angle);
    for (int i = 0; i < 11; ++i) {
        float f = i / 11.f;
        V a = p + d * (length * f) + V{0, length * f * f * .35f};
        V b = p + d * (length * (f + .1f)) + V{0, length * (f + .1f) * (f + .1f) * .35f};
        taper(a, b, 5 * (1 - f), 3 * (1 - f), color);
        for (float sign : {-1.f, 1.f})
            taper(a, a + (perp(d) * sign + d * .73f) * (length * .25f * (1 - f)),
                  length * .052f * (1 - f), 0, color);
    }
}
} // namespace
void Paint::titleScene(const Game &g) {
    float t = reducedMotion ? 0 : time;
    sunset(t);
    if (titleDino == Dinosaur::Rex || titleDino == Dinosaur::Breakwater)
        rex(t);
    else {
        Enemy d;
        d.kind = titleDino;
        d.type = King;
        d.face = unit({-1, .12f});
        d.tail = unit({1, -.22f + .1f * std::sin(t * 1.55f)});
        d.lock = d.face;
        d.gait = -1.24f + .16f * std::sin(1.85f * t);
        d.state(Mode::Circle);
        bool tall = titleDino == Dinosaur::Bronto, sail = titleDino == Dinosaur::Spino;
        if (sail) {
            d.state(Mode::Shed, 100);
            d.age = int(22 + 15 * std::sin(t * 2));
        }
        bool plates = titleDino == Dinosaur::Stego;
        float size = tall ? 2.61f : sail ? 2.67f : plates ? 2.69f : 3.04f;
        V base{plates ? 1141.f : 1044.f, 546.f};
        if (plates)
            d.face = unit({-1, -.16f});
        oval(base + V{0, 29}, 299, 37, rgb(0x782f42, 156));
        oval(base + V{0, 28}, 203, 22, rgb(0x502b45, 163));
        EndMode2D();
        BeginMode2D({rv(base * 2), {}, 0, size * 2});
        dinosaur(d, {}, true);
        EndMode2D();
        BeginMode2D({{}, {}, 0, 2});
    }
    oval({647, 611}, 131, 18, rgb(0x7d3548, 182));
    oval({632, 608}, 58, 10, ink);
    EndMode2D();
    BeginMode2D({{1264, 1210}, {}, 0, 4.25f});
    hunter(g, {});
    EndMode2D();
    BeginMode2D({{}, {}, 0, 2});
    for (int i = 0; i < 6; ++i) {
        float wave = .035f * std::sin(t * 1.7f + i);
        foliage({1291, 733}, 144 + i * 29, -3.3f + i * .27f + wave, i % 2 ? rgb(0x113541) : ink);
        foliage({466, 731}, 113 + i * 22, -1.93f + i * .35f + wave, i % 2 ? rgb(0x174454) : ink);
        foliage({1305, -16}, 131 + i * 30, 1.8f + i * .24f + wave, i % 2 ? rgb(0x16424f) : ink);
    }
    for (int j = 0; j < 58; ++j) {
        V p{480.f + float((j * 53) % 811) + 6 * std::sin(t + j),
            697 - std::fmod(j * 253.f + t * 23, 303.f)};
        disk(p, j % 3 + 1, Fade(sun, sat(std::sin(j + t * 2)) * .9f));
    }
}
} // namespace salt
