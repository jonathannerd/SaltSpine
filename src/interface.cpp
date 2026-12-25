#include "client.hpp"
#include <cstdio>
namespace salt {
namespace {
constexpr int glyph(Ability a) {
    return 20 + int(a);
}
constexpr std::array groundName{"Turquoise pools", "Mud puddles", "Ice patches", "Geysers",
                                "Turquoise pools", "Quicksand",   "Sky gaps"};
constexpr std::array groundEffect{
    "Run 22% faster in the shallows.",        "Mud slows you and grounded enemies.",
    "Ice locks speed and direction for all.", "Glowing vents erupt in 1 second.",
    "Run 22% faster in the shallows.",        "Walk outward or jump to escape.",
    "A fall costs 5 HP. Jump to cross."};
constexpr std::array keysFor{"SPACE", "F / RMB", "E"};
std::string clockText(int t) {
    char text[32];
    std::snprintf(text, sizeof text, "%d:%02d", t / 7200, t / 120 % 60);
    return text;
}
std::string abilityText(const Game &g, Ability a, bool second) {
    if (a == Ability::Spin && second)
        return TextFormat("Hit each foe once for %d.", g.power(blades[Spin].power));
    if (a == Ability::Throw && !second)
        return TextFormat("Hit for %d to return instantly.", g.power(throwDamage));
    if (a == Ability::Jump && second)
        return TextFormat("Press again to dive for %d.", g.power(diveDamage));
    if (a == Ability::Parry && second)
        return TextFormat("%d damage, double knockback.", g.parryPower());
    return second ? skill(a).second : skill(a).first;
}
const char *buffText(const Game &g, Gift gift) {
    const int n = g.buffAmount(gift);
    switch (gift) {
    case Heal: return TextFormat("Restore %d HP now.", n);
    case Edge: return TextFormat("+%d damage on every spear hit.", n);
    case Heart: {
        int gain = std::min(heartHeal[int(tierFor(g.island.biome))], g.h.maxHP + n - g.h.hp);
        return TextFormat("+%d max HP. Gain %d HP now.", n, gain);
    }
    case Fleet: return TextFormat("+%d%% movement speed.", n);
    case Reach: return TextFormat("+%d reach on spear strikes and spins.", n);
    case Ward: return TextFormat("+%d shield. Carries between levels.", n);
    case Mending: return TextFormat("Heal %d extra HP after each level.", n);
    case Knockback: return TextFormat("+%d%% knockback against dinosaurs.", n);
    default: return "";
    }
}
Color tierColor(Biome biome) {
    switch (tierFor(biome)) {
    case Tier::Easy: return mint;
    case Tier::Medium: return sun;
    case Tier::Hard: return rgb(0xff997b);
    }
    return bone;
}
void diamond(V p, float r, Color col) {
    quad(p - V{r, 0}, p - V{0, r}, p + V{r, 0}, p + V{0, r}, col);
}
void stitch(V a, V b, Color col) {
    int n = int(len(a - b) / 9);
    for (int i = 0; i < n; ++i)
        stroke(mix(a, b, float(i) / n), mix(a, b, (i + .55f) / n), 1.2f, col);
}
void crest(V p, float r, Color c) {
    for (int i = -3; i <= 3; ++i) {
        V d = dir(i * .45f - pi * .5f);
        taper(p + d * r * .67f, p + d * r * (i % 2 ? 1.07f : 1.36f), r * .17f, 0, c);
    }
    V last = p;
    for (int i = 0; i <= 75; ++i) {
        float u = i / 75.f;
        V next = p + dir(u * 12.2f + 1.4f) * (r * .9f * u);
        stroke(last, next, 1 + u * r * .19f, c);
        last = next;
    }
}
// The mint frame identifies an ability even when the other card has focus.
// The blue fill and gold diamonds on the plank still show the active selection.
void abilityFrame(Rectangle r, bool selected) {
    float left = r.x - 2, right = r.x + r.width + 1, top = r.y - 3, bottom = r.y + r.height + 3;
    const float cut = 16;
    const std::array<V, 8> corners{{{left + cut, top},
                                    {right - cut, top},
                                    {right, top + cut},
                                    {right, bottom - cut},
                                    {right - cut, bottom},
                                    {left + cut, bottom},
                                    {left, bottom - cut},
                                    {left, top + cut}}};
    for (size_t i = 1; i + 1 < corners.size(); ++i)
        tri(corners.front(), corners[i], corners[i + 1], selected ? rgb(0x304d9e) : rgb(0x113842));
    auto border = [&](float w, Color c) {
        for (size_t i = 0; i < corners.size(); ++i) {
            stroke(corners[i], corners[(i + 1) % corners.size()], w, c);
            disk(corners[i], w * .5f, c);
        }
    };
    border(16, rgb(0x21eace, 46));
    border(10, rgb(0x07313a));
    border(6, mint);
    if (selected) {
        stitch({left + 19, top + 9}, {right - 19, top + 9}, rgb(0xf7d9a4, 155));
        diamond({left + 17, top + (bottom - top) / 2}, 5, sun);
        diamond({right - 17, top + (bottom - top) / 2}, 5, sun);
    }
    for (int s : {-1, 1}) {
        float x = s == 1 ? right : left;
        for (float y : {top + 32, bottom - 32}) {
            diamond({x, y}, 8, ink);
            diamond({x, y}, 5, mint);
        }
    }
}
} // namespace
void Client::plank(Rectangle r, bool selected) {
    V p{r.x, r.y}, x{r.width, 0}, y{0, r.height};
    Color color = selected ? rgb(0x304d9e) : rgb(0x152838, 248);
    quad(p + V{-6, 5}, p + x + V{4, 0}, p + x + y + V{-7, 4}, p + y + V{2, 6}, rgb(0x0a1626, 155));
    quad(p, p + x + V{4, 1}, p + x + y - V{6, 0}, p + y + V{3, -1}, color);
    taper(p, p + x, 1.7f, 1, selected ? sun : rgb(0x9e7852));
    taper(p + y, p + x + y, 1, 1.5f, selected ? sun : rgb(0x9e7852));
    if (selected) {
        stitch(p + V{11, 6}, p + x + V{-12, 6}, rgb(0xf7d9a4, 155));
        diamond(p + y * .5f + V{15, 0}, 4, sun);
        diamond(p + y * .5f + x - V{18, 0}, 4, sun);
    }
}
void Client::button(int i, const char *msg) {
    Rectangle r = bounds(i);
    plank(r, focus == i);
    art.label(msg, {r.x + r.width * .5f, r.y + r.height * .5f - 1}, page == Page::Title ? 34 : 25,
              focus == i ? sun : bone, .5f, true, 1);
}
void Client::icon(V p, int i, float r, Color c) {
    auto v = [&](float x, float y) { return p + V{x * r, y * r}; };
    switch (i) {
    case glyph(Ability::Cord):
        arc(v(-.22f, 0), .45f * r, .51f * r, 0, pi * 2, 2.5f, c);
        arc(v(.22f, .1f), .45f * r, .51f * r, 0, pi * 2, 2.5f, c);
        stroke(v(-.55f, .7f), v(.5f, -.8f), 2.5f, c);
        break;
    case Ward:
    case glyph(Ability::Deflect):
        for (int j = -2; j <= 2; ++j) {
            V d = dir(-pi * .5f + j * .41f);
            taper(v(0, .6f), v(0, .43f) + d * r * 1.2f, 1, r * .21f, c);
        }
        break;
    case Edge:
    case Reach:
    case glyph(Ability::Throw):
        taper(v(-.75f, .77f), v(.55f, -.55f), 2, 4, c);
        tri(v(.11f, -.49f), v(.8f, -.89f), v(.49f, -.11f), c);
        disk(v(-.3f, -.4f), 5, red);
        break;
    case Knockback:
        // A spear driving through an impact flash.
        for (int sign : {-1, 1}) {
            taper(v(.19f, sign * .33f), v(.35f, sign * .96f), 3, 0, sun);
            taper(v(.43f, sign * .26f), v(.93f, sign * .58f), 3, 0, sun);
        }
        taper(v(-.96f, 0), v(-.21f, 0), 2, 3, c);
        quad(v(-.5f, 0), v(-.15f, -.29f), v(.6f, 0), v(-.15f, .29f), c);
        break;
    case Fleet:
    case glyph(Ability::Dash):
        for (float j : {-.42f, .09f}) {
            taper(v(j - .3f, -.52f), v(j + .3f, 0), 1, 3.5f, c);
            taper(v(j - .3f, .52f), v(j + .3f, 0), 1, 3.5f, c);
        }
        break;
    case Heart:
    case Mending:
    case Heal:
        for (int j = 0; j < 4; ++j)
            taper(p, p + dir(j * pi * .5f) * r * .73f, 4, 6, c);
        break;
    case glyph(Ability::Empty):
        diamond(p, r * .4f, c);
        diamond(p, r * .26f, ink);
        break;
    case glyph(Ability::Spin):
        for (float j : {0.f, pi}) {
            arc(p, r * .82f, r * .82f, j, j + 2.41f, 3, c);
            tri(p + dir(j + 2.21f) * r * 1.08f, p + dir(j + 2.21f) * r * .55f,
                p + dir(j + 2.97f) * r * .9f, c);
        }
        disk(p, r * .22f, c);
        break;
    case glyph(Ability::Absorb):
        for (int side : {-1, 1}) {
            V tip = v(side * .59f, 0);
            for (int sign : {-1, 1})
                limb(v(side * .98f, sign * .36f), tip, r * .08f, r * .09f, c);
        }
        heart(p, r * .44f, c);
        break;
    case glyph(Ability::Jump):
        for (int j : {-1, 1}) {
            taper(v(j * .73f, .3f), v(0, -.84f), r * .10f, r * .14f, c);
            taper(v(j * .63f, .85f), v(0, -.1f), r * .07f, r * .10f, sun);
        }
        break;
    case glyph(Ability::Block):
        for (int j : {-1, 1}) {
            limb(v(0, -.85f), v(j * .78f, -.58f), r * .09f, r * .1f, c);
            limb(v(j * .78f, -.58f), v(j * .62f, .37f), r * .10f, r * .09f, c);
            limb(v(j * .62f, .37f), v(0, .89f), r * .09f, r * .1f, c);
        }
        diamond(p, r * .28f, sun);
        break;
    case glyph(Ability::Parry):
        for (int j : {-1, 1}) {
            taper(v(-.71f * j, .77f), v(.52f * j, -.46f), 1, r * .14f, c);
            tri(v(.2f * j, -.51f), v(.8f * j, -.88f), v(.52f * j, -.16f), c);
        }
        diamond(v(0, -.78f), r * .18f, sun);
        break;
    default: crest(p, r, c);
    }
}
namespace {
void routeSign(Paint &art, const Game &g, int lane) {
    constexpr std::array directions{"NE", "E", "SE"};
    constexpr std::array colors{0xffcf70, 0x8eec88, 0xb9eeff, 0xff9060, 0xc0c27d, 0xffaa53, 0xbff5ff};
    const auto biome = g.paths[lane];
    bool selected = g.lane == lane;
    Color trim = selected ? sun : rgb(colors[int(biome)]);
    Color tag = tierColor(biome);
    Color face = selected ? rgb(0x263f78) : dark;
    // Anchor each sign to its lane. Ease the selected one off the planks
    // as the hunter reaches it, leaving the character and spear in view.
    float y = art.cam.screen({610, pathY(lane, 610)}).y;
    float u = selected ? sat((g.h.p.x - 404) / 145) : 0;
    y += (lane == 2 ? -92 : 92) * u * u * (3 - 2 * u);
    V p{936, std::round(std::clamp(y, 134.f, 590.f))};
    auto board = [&](V base, float pad, Color col) {
        V a = base + V{-pad, -26 - pad}, b = base + V{294 + pad, -26 - pad};
        V c = base + V{294 + pad, 26 + pad}, d = base + V{-pad, 26 + pad};
        quad(a, b, c, d, col);
        tri(b, base + V{318 + pad, 0}, c, col);
    };
    board(p + V{0, 5}, 3, rgb(0x081326, 153));
    board(p, 3, selected ? sun : rgb(0x081728));
    board(p, 0, face);
    quad(p + V{0, -26}, p + V{48, -26}, p + V{48, 26}, p + V{0, 26}, Fade(trim, .13f));
    stroke(p + V{0, -26}, p + V{0, 26}, 5, trim);
    V arrow = p + V{24, -10};
    V d = unit({1, float(lane - 1)}), n = perp(d);
    stroke(arrow - d * 8, arrow + d * 8, 3, trim);
    for (int side : {-1, 1})
        stroke(arrow + d * 8, arrow + n * (side * 7.f) + d, 3, trim);
    art.label(directions[lane], p + V{24, 11}, 17, trim);
    art.label(biomeNames[int(biome)], p + V{62, -1}, 31, bone, 0, true);
    V badge = p + V{244, 0};
    quad(badge + V{-42, -13}, badge + V{47, -13}, badge + V{42, 13}, badge + V{-47, 13}, tag);
    art.label(rewardsFor(biome).name, badge, 17, dark, .5f, false, 1);
}
} // namespace
void Client::hud() {
    auto &s = g.score;
    auto &h = g.h;
    if (art.damage > 0)
        DrawRectangle(0, 0, 1280, 720, Fade(red, art.damage * .71f));
    plank({28, 23, 249, 61});
    crest({59, 55}, 17, cream);
    art.label(TextFormat("%d / %d", h.hp, h.maxHP), {91, 40}, 22, bone, 0);
    if (!h.shield)
        art.label("VITALITY", {258, 41}, 15, cream, 1, false, 2);
    stroke({92, 65}, {259, 65}, 11, rgb(0x090f21));
    stroke({92, 65}, {92 + 167.f * h.hp / h.maxHP, 65}, 8, h.lowHealth() ? red : rgb(0xf26c4f));
    for (int j = 1; j < 6; ++j)
        stroke({92 + j * 167.f / 6, 60}, {92 + j * 167.f / 6, 70}, 2, ink);
    if (h.shield)
        art.label(TextFormat("+%d SHIELD", h.shield), {258, 40}, 16, mint, 1);
    plank({29, 88, 249, 33});
    art.label(TextFormat("%02d   /   %s", g.level, biomeNames[int(g.island.biome)]), {44, 104}, 18, sun,
              0);
    art.label(g.stage == Stage::Path ? "CLEARED"
              : g.room == 3          ? "BOSS"
                                     : TextFormat("WAVE  %d / %d", g.wave + 1, g.island.waves),
              {261, 104}, 17, bone, 1);
    const bool intro = g.room == 3 && !g.pack.empty() && g.pack.front().arriving();
    // Leave the flight path clear until the last dinosaur has arrived.
    if (!intro || g.pack.front().age >= callTick) {
        plank({1114, 23, 137, 61});
        art.label(clockText(s.ticks), {1183, 43}, 26, bone);
        art.label("TAB   Skills", {1183, 68}, 16, cream);
    }
    if (g.room == 3 && !g.pack.empty()) {
        auto &boss = g.pack.front();
        int hp = 0, alive = 0;
        for (auto &e : g.pack) {
            hp += std::max(0, e.hp);
            alive += e.hp > 0;
        }
        plank({411, 15, 458, 58});
        art.label(std::string(dinosaurs[int(boss.kind)]) +
                      (boss.type == Raptor ? std::string("   /   ") + std::to_string(alive) + " left"
                       : boss.open         ? "   /   Exposed"
                       : boss.phase        ? "   /   Enraged"
                                           : ""),
                  {640, 32}, 26, boss.open ? mint : cream, .5f, true);
        stroke({432, 56}, {847, 56}, 12, dark);
        stroke({432, 56}, {432 + 415.f * hp / std::max(1, g.bossMaxHP), 56}, 8, boss.open ? mint : red);
        diamond({640, 56}, 6, cream);
    }
    if (g.stage != Stage::Fight && g.stage != Stage::Path)
        return;
    const char *hint = nullptr;
    if (g.story() && g.stage == Stage::Path)
        hint = g.climbing() ? "Climb the pyramid" : nullptr;
    else if (g.dropping() && h.p.x >= 490)
        hint = "Descending";
    else if (g.climbing()) {
        const auto dest = g.paths[1];
        hint = TextFormat("Climb east    /    %s    /    %s", biomeNames[int(dest)],
                          rewardsFor(dest).name);
    } else if (g.atFork()) {
        for (int i = 0; i < 3; ++i)
            routeSign(art, g, i);
        if (g.lane < 0)
            hint = g.dropping() ? "Choose a landing    /    Run east to leap down"
                                : "Choose a bridge    /    Harder routes give better upgrades";
        else {
            const auto &tier = rewardsFor(g.paths[g.lane]);
            hint = TextFormat("%s buffs    /    %d%% ability chance    /    Back up to switch",
                              tier.buff, tier.abilityPercent);
        }
    } else if (g.stage == Stage::Path)
        hint = TextFormat("Cross east   >   %s", biomeNames[int(g.island.biome)]);
    else if (h.ground.fall)
        hint = "Fell through    /    -5 HP";
    else if (h.action == Action::Jumping) {
        auto equipped = std::find(g.slots.begin(), g.slots.end(), Ability::Jump);
        if (equipped != g.slots.end())
            hint = TextFormat("%s    Dive toward your aim", keysFor[equipped - g.slots.begin()]);
    } else if (g.island.biome == Biome::Volcano && g.inPool())
        hint = "In steam    /    Enemies aim where they last saw you";
    else if (h.riposte)
        hint = "LMB    Riposte";
    else if (intro)
        hint = "Enter    Skip arrival";
    else if (g.spear.stranded)
        hint = "WASD    Run east to pick up the spear";
    else if (g.spear.out)
        hint = g.spear.flying ? "Spear in flight" : "Walk over the glowing spear to recover it";
    else if (!g.moved)
        hint = "WASD    Move         Mouse    Aim";
    else if (!h.swings && g.level == 1)
        hint = "LMB    Tap to jab or hold and release to pierce";
    else if (g.line.on)
        hint = "Tap Tripwire again when the cord flashes white";
    else if (g.level == 2 && g.roomAge < 610)
        hint = "Flying foes    Thrust or throw. Spin when they land.";
    else if (!g.story() && g.roomAge < 258 && g.level % 5 == 1 && g.level > 1)
        hint = TextFormat("Entering %s    /    %s    /    %d%% ability chance",
                          biomeNames[int(g.island.biome)], rewardsFor(g.island.biome).name,
                          rewardsFor(g.island.biome).abilityPercent);
    else if (g.level > 1 && g.level % 5 == 1 && g.roomAge < 630)
        hint = groundEffect[int(g.island.biome)];
    else if (g.level == 1 && g.roomAge < 700)
        hint = "Turquoise pools speed you up";
    else if (g.roomAge < 265 && g.room != 3 && g.level < 6)
        hint = "Tab    Inspect or rearrange abilities";
    auto nearBottom = [&](V p) {
        auto q = art.cam.screen(p);
        return q.y > 595 && std::abs(q.x - 640) < 300;
    };
    bool moveBelt = !g.atFork() && (nearBottom(h.p) || (g.spear.out && nearBottom(g.spear.p)));
    if (hint) {
        float w = MeasureTextEx(art.text, hint, 22, .5f).x + 44;
        float hintY = g.atFork() ? 32 : g.room != 3 && !moveBelt ? 48 : moveBelt ? 663 : 103;
        if (intro)
            hintY = 638;
        float hintX = intro ? 194.f : 640.f;
        plank({hintX - w * .5f, hintY, w, 38});
        art.label(hint, {hintX, hintY + 18}, 22, h.riposte ? mint : bone);
    }
    belt(moveBelt ? (g.room == 3 ? 118 : 51) : 670);
    if (art.bonus > 0)
        art.label("Double trip", {640, 236}, 34, ink, .5f, true);
    if (art.overlay)
        art.label(TextFormat("%d FPS   %.2f ms   Seed %u", GetFPS(), GetFrameTime() * 1000, g.seed),
                  {25, 690}, 21, bone, 0);
    if (page == Page::Play) {
        V m = mouse;
        for (int j = 0; j < 4; ++j) {
            V d = dir(j * pi * .5f);
            stroke(m + d * 4, m + d * 12, 5, ink);
            stroke(m + d * 4, m + d * 11, 2, bone);
        }
        disk(m, 2, ink);
    }
}
void Client::belt(float y) {
    auto &h = g.h;
    plank({364, y - 31, 552, 62});
    for (int i = 0; i < 3; ++i) {
        V p{402.f + i * 179, y};
        Ability a = g.slots[i];
        auto &details = skill(a);
        int cd = a == Ability::Cord ? g.line.cool : h.cooldown(a);
        bool unusable = g.spear.out && a != Ability::Dash && a != Ability::Cord && a != Ability::Absorb;
        bool dive = a == Ability::Jump && h.action == Action::Jumping;
        bool active = dive || (a == Ability::Block && h.action == Action::Blocking) ||
                      (a == Ability::Deflect && h.guarding()) ||
                      (a == Ability::Absorb && h.action == Action::Absorbing);
        Color col = active                                  ? mint
                    : cd || a == Ability::Empty || unusable ? rgb(0x879099)
                    : a == Ability::Cord && g.line.on       ? sun
                                                            : mint;
        disk(p, 24, dark);
        if (active) {
            disk(p, 23, Fade(mint, .22f));
            arc(p, 24, 24, 0, 2 * pi, 3, mint);
        } else
            arc(p, 24, 24, -pi * .5f, pi * (1.5f - 2.f * cd / std::max(1, details.cooldown)), 2, col);
        icon(p, glyph(a), 15, col);
        art.label(keysFor[i], p + V{33, -10}, 15, sun, 0);
        art.label(dive ? "Dive" : details.name, p + V{33, 10}, 19, a == Ability::Empty ? col : bone, 0);
        if (active)
            art.label("Active", p + V{106, -10}, 15, mint);
        else if (cd)
            art.label(TextFormat("%.1f", cd * step), p + V{106, -10}, 15, mint);
    }
}
void Client::loadout() {
    bool replace = page == Page::Replace;
    art.label(replace ? TextFormat("Equip %s", skill(g.abilityOffer).name) : "Abilities", {640, 107}, 61,
              cream, .5f, true);
    art.label(replace        ? "Choose the ability to give up"
              : selected < 0 ? "Choose a slot, then its destination"
                             : "Choose a slot to swap with the highlighted ability",
              {640, 164}, 23, bone);
    for (int i = 0; i < 3; ++i) {
        auto r = bounds(i);
        Ability a = g.slots[i];
        auto &s = skill(a);
        plank(r, i == focus);
        float x = r.x + r.width * .5f;
        art.label(TextFormat("%d   /   %s", i + 1, keysFor[i]), {x, 252}, 22, sun);
        disk({x, 318}, 42, dark);
        arc({x, 318}, 42, 42, 0, pi * 2, selected == i && !replace ? 5 : 1,
            selected == i && !replace ? sun : cream);
        icon({x, 318}, glyph(a), 29, mint);
        art.label(s.name, {x, 396}, 37, cream, .5f, true);
        art.label(abilityText(g, a, false), {x, 442}, 19, bone);
        art.label(abilityText(g, a, true), {x, 469}, 19, bone);
    }
    button(3, replace ? "Back" : "Done");
    art.label(replace ? "1 / 2 / 3    Replace      Esc    Return to rewards"
                      : "1 / 2 / 3    Select      Tab    Return",
              {640, 665}, 20, cream);
}
void Client::title() {
    DrawRectangleGradientH(0, 0, 860, 720, rgb(0x081629, 244), rgb(0x102338, 0));
    quad({0, 0}, {524, 0}, {461, 720}, {0, 720}, rgb(0x112438, 227));
    stitch({510, 0}, {447, 720}, rgb(0xc9a56e));
    crest({252, 113}, 44, sun);
    for (int s : {-1, 1}) {
        V a{252.f + 64 * s, 111};
        taper(a, a + V{119.f * s, 0}, 1.6f, 0, cream);
        diamond(a, 4, cream);
    }
    art.label("SALTSPINE", {251, 202}, 88, ink, .5f, true, 1.5f);
    art.label("SALTSPINE", {251, 198}, 88, cream, .5f, true, 1.5f);
    art.label("T H E    R E E F    H U N T", {251, 257}, 18, sun, .5f, false, 2);
    int off = savedRun.has_value();
    if (off)
        button(0, "Continue");
    if (save.endlessUnlocked) {
        button(off, "Endless mode");
        button(off + 1, "Story mode");
    } else
        button(off, "Start run");
    button(options() - 2, "Settings");
    button(options() - 1, "Quit");
    if (save.depth)
        art.label(TextFormat("BEST LEVEL   %d", save.depth), {245, 646}, 20, cream);
}
void Client::guide() {
    static constexpr std::array<const char *, SpeciesCount> tips{
        "Sidestep the red wedge after it turns.",
        "Sidestep the pearl or deflect it back.",
        "Trip the rush. Strike its exposed flank.",
        "",
        "Thrust at its shadow. Spin after it lands.",
        "Dodge the shell or use Absorb as it falls.",
        "Two venom shots. Cross both firing lines.",
        "A quick dart, then a retreat. Lead it.",
        "Dodge sideways and follow the skid.",
        "Slip between the three ice shards.",
        "Circle behind the sail to avoid fire.",
        "Clear the landing ring. Strike on impact.",
        "Watch the ripples. Sidestep its lunge.",
        "Keep outside the claws. Use long thrusts.",
        "",
        "Step past the pounce, then avoid the claw sweep.",
        "Slip through the quills. Close in during the tail swing.",
        "Sidestep its landing and keep moving past the bite.",
        "Dodge the hook and bite. Watch for paired venom shots.",
        "Duck past its frill. Punish the rush.",
        "Evade three shards or bait a close dart.",
        "Sidestep the pounce, then back away.",
        "Sidestep the dive. Absorb the falling shell.",
        "Cut through its spray. Expect a dive.",
        "Move sideways between gusts."};
    static constexpr std::array<const char *, int(Dinosaur::Count)> tactics{
        "",
        "Sidestep the jaws once the bite locks.",
        "Hug its flank inside the spiked tail arc.",
        "Back out of the stomp. Strike on recovery.",
        "Cross the moving spray before the bite.",
        "Bait a wall charge. Avoid the horn sweep.",
        "Only one pounces at once. Focus one.",
        "Stay inside the ring as the club swings.",
        "The hook pulls you in. Attack from behind.",
        "Shift to a new gap for the second volley.",
        "Leave all three circles. Expect a charge.",
        "Leave the sand bursts. Dodge its horns.",
        "Thrust at its shadow between volleys."};
    plank({86, 37, 1108, 646});
    art.label("Field guide", {640, 75}, 49, cream, .5f, true);
    for (int j = 0; j < biomeCount; ++j) {
        button(j, biomeNames[j]);
        if (guideBiome == j)
            diamond({bounds(j).x + bounds(j).width / 2, 168}, 5, mint);
    }
    int discovered = 0;
    for (int j = 0; j < 6; ++j) {
        bool boss = j >= 4;
        int index = guideBiome + (j == 5 ? biomeCount : 0);
        Enemy e;
        e.kind = boss ? routeBosses[index] : Dinosaur::Breakwater;
        e.type = boss ? (e.kind == Dinosaur::Pack      ? Raptor
                         : e.kind == Dinosaur::Quetzal ? Quetz
                                                       : King)
                      : natives[guideBiome][j];
        e.face = e.lock = e.flyer() ? unit({.42f, 1.f}) : unit({1, .22f});
        e.tail = -e.face;
        e.state(Mode::Circle);
        e.gait = 1.3f;
        float x = j % 2 ? 660 : 126, y = 241.f + 133 * (j / 2);
        if (j == 5 && guideBiome >= int(Biome::Desert)) {
            bool desert = guideBiome == int(Biome::Desert);
            art.label("PASSAGE", {x + 18, y - 26}, 16, mint, 0, false, 1.4f);
            const char *name = desert ? "The sun stairs" : g.story() ? "The last crossing"
                                                                         : "Leap of faith";
            const char *tip = g.story() ? (desert ? "Climb the pyramid on the eastern rim."
                                                 : "Defeat the guardian above the clouds.")
                              : desert ? "Climb east to reach the Cloud biome."
                                       : "Choose a path and run east to jump down.";
            art.label(name, {x + 18, y + 4}, 31, cream, 0, true);
            art.label(tip, {x + 18, y + 36}, 18, bone, 0);
            continue;
        }
        V center{x + 65, y + 9};
        oval(center, 63, 48, rgb(0x25475b));
        oval(center + V{0, 23}, 42, 7, rgb(0x10283c));
        float scale = e.type == King                    ? .37f
                      : e.type == Quetz                 ? .31f
                      : e.flyer() && e.type != Gull     ? .46f
                      : e.type == Gull                  ? .53f
                      : e.type == Ram || e.type == Croc ? .61f
                      : e.type == Pipe                  ? .69f
                      : e.type == Raptor                ? .72f
                                                        : .83f;
        EndMode2D();
        BeginMode2D({rv((center + V{0, e.flyer() ? 35.f : 21.f}) * 2), {}, 0, scale * 2});
        bool known = save.seen(e.type, e.kind);
        discovered += known;
        art.portrait(e, known);
        EndMode2D();
        BeginMode2D({{}, {}, 0, 2});
        if (!known) {
            art.label("???", {x + 145, y + 4}, 36, rgb(0x99b6c3), 0, false, 3);
        } else {
            art.label(boss          ? (guideBiome >= int(Biome::Desert) ? "BOSS"
                                       : j == 4                         ? "BOSS    /    FIRST VISIT"
                                                                        : "BOSS    /    SECOND VISIT")
                      : e.flyer()   ? "FLYING"
                      : e.armored() ? "ARMORED"
                                    : "GROUND",
                      {x + 145, y - 26}, 16, boss ? sun : mint, 0, false, 1.4f);
            art.label(boss ? dinosaurs[int(e.kind)] : species[e.type].name, {x + 145, y + 4}, 31, cream, 0,
                      true);
            art.label(boss ? tactics[int(e.kind)] : tips[e.type], {x + 145, y + 36}, 18, bone, 0);
        }
        if (j < 4)
            stitch({x, y + 77}, {x + 489, y + 77}, rgb(0x707771));
    }
    auto rare = hunters[guideBiome];
    const auto &local = natives[guideBiome];
    bool extra = std::find(local.begin(), local.end(), rare) == local.end();
    if (extra) {
        Enemy elite;
        elite.type = rare;
        elite.state(Mode::Circle);
        elite.face = elite.flyer() ? unit({.42f, 1.f}) : unit({1, .13f});
        elite.tail = -elite.face;
        oval({183, 630}, 56, 34, rgb(0x25475b));
        EndMode2D();
        BeginMode2D({{365, elite.flyer() ? 1306.f : 1303.f}, {}, 0, elite.flyer() ? .68f : 1.18f});
        art.portrait(elite, save.seen(rare));
        EndMode2D();
        BeginMode2D({{}, {}, 0, 2});
        if (save.seen(rare)) {
            ++discovered;
            art.label(TextFormat("LEVEL 6+    /    %s", species[rare].name), {268, 613}, 22, sun, 0);
            art.label(tips[rare], {268, 642}, 19, bone, 0);
        } else
            art.label("???", {268, 630}, 32, rgb(0x99b6c3), 0, false, 3);
    }
    int total = (guideBiome >= int(Biome::Desert) ? 5 : 6) + int(extra);
    art.label(TextFormat("%d / %d   SEEN", discovered, total), {1151, 77}, 19,
              discovered == total ? mint : cream, 1, false, 1);
    button(biomeCount, "Back");
}
void Client::pause() {
    plank({154, 67, 972, 588});
    art.label("Hunt paused", {640, 115}, 61, cream, .5f, true);
    const char *names[] = {"Resume", "Abilities", "Field guide", "New hunt", "Settings", "Title"};
    for (int i = 0; i < 6; ++i)
        button(i, names[i]);
    const auto &tier = rewardsFor(g.island.biome);
    const char *rows[][2] = {{"WASD    /    Mouse", "Move and aim independently"},
                             {"LMB", "Tap for a combo. Hold to charge."},
                             {"Tab", "Rearrange abilities"},
                             {"Level rewards", TextFormat("%s buffs and a %d%% ability chance.",
                                                         tier.buff, tier.abilityPercent)},
                             {groundName[int(g.island.biome)], groundEffect[int(g.island.biome)]},
                             {"Boss clear", g.story() && g.level == storyLevels
                                                ? "Win this fight to finish the story."
                                                : "Guaranteed ability offer and +8 extra HP."}};
    for (int j = 0; j < 6; ++j) {
        art.label(rows[j][0], {495, 192 + j * 41.f}, 20, sun, 0);
        art.label(rows[j][1], {690, 192 + j * 41.f}, 20, bone, 0);
    }
    stitch({211, 467}, {1074, 467}, cream);
    art.label(TextFormat("Level %d    /    %s", g.level, biomeNames[int(g.island.biome)]), {216, 509},
              31, cream, 0, true);
    if (g.story())
        art.label(TextFormat("CHAPTER  %d / 7", 1 + (g.level - 1) / 5), {217, 578}, 22, sun, 0, false, 2);
    else
        art.label(tier.name, {217, 578}, 22, tierColor(g.island.biome), 0, false, 2);
    art.label(TextFormat("+%d damage   /   +%d reach   /   +%d%% speed   /   +%d%% knockback",
                         g.bonusDamage, g.extraReach, g.speedBonus, g.knockbackBonus),
              {1060, 510}, 21, mint, 1);
    art.label(TextFormat("%d / %d HP     /     %d shield     /     Heal %d per level", g.h.hp, g.h.maxHP,
                         g.h.shield, g.mend + 2),
              {1060, 578}, 21, bone, 1);
}
void Client::settings() {
    plank({318, 52, 644, writeFailed || !audio.active ? 612.f : 570.f});
    art.label("Settings", {640, 112}, 61, cream, .5f, true);
    const char *titles[] = {"Master", "Music", "Effects", "Mute", "Reduced motion"};
    int values[] = {save.master, save.music, save.effects};
    for (int i = 0; i < 5; ++i) {
        Rectangle b = bounds(i);
        float y = b.y + b.height * .5f;
        plank(b, focus == i);
        art.label(titles[i], {411, y}, 25, bone, 0);
        if (i < 3) {
            stroke({585, y}, {803, y}, 7, dark);
            V knob{585 + values[i] * 2.18f, y};
            stroke({585, y}, knob, 5, sun);
            diamond(knob, 8, cream);
            art.label(std::to_string(values[i]), {863, y}, 24, cream, 1);
        } else
            art.label((i == 3 ? save.muted : save.reduced) ? "On" : "Off", {863, y}, 24, sun, 1);
    }
    button(5, "Back");
    if (writeFailed || !audio.active)
        art.label(writeFailed ? "Could not save settings" : "Audio unavailable", {640, 616}, 19, sun);
}
void Client::choice() {
    const auto &tier = rewardsFor(g.island.biome);
    art.label(TextFormat("LEVEL  %d  %s     /     %d OF %d HP     /     %d SHIELD", g.level,
                         g.room == 3 ? "BOSS DEFEATED" : "CLEARED", g.h.hp, g.h.maxHP, g.h.shield),
              {640, 72}, 20, sun, .5f, false, 2);
    art.label("Choose an upgrade", {640, 140}, 62, cream, .5f, true);
    for (int i = 0; i < 2; ++i) {
        auto r = bounds(i);
        Gift item = g.offer[i];
        Card c = cards[item];
        float x = r.x + r.width * .5f;
        bool ability = i == 1 && g.abilityOffer != Ability::Empty;
        auto &a = skill(g.abilityOffer);
        if (ability) {
            abilityFrame(r, focus == i);
            V center{x, 248};
            constexpr float w = 116;
            quad(center + V{-w, -18}, center + V{w, -18}, center + V{w, 18}, center + V{-w, 18}, mint);
            for (int sign : {-1, 1}) {
                V end = center + V{w * sign, 0};
                tri(end - V{0, 18}, end + V{15.f * sign, 0}, end + V{0, 18}, mint);
                diamond(end, 4, dark);
            }
            art.label("2    /    NEW ABILITY", center, 22, dark, .5f, false, 1.1f);
        } else {
            plank(r, focus == i);
            art.label(TextFormat("%d    /    %s buff", i + 1, tier.buff), {x, 248}, 22, sun);
        }
        V pos{x, 335 + (save.reduced ? 0.f : 4 * std::sin(art.time * 3 + i))};
        if (ability) {
            disk(pos, 63, Fade(mint, .11f));
            for (int sign : {-1, 1}) {
                V end = pos + V{75.f * sign, 0};
                taper(end, end + V{66.f * sign, 0}, 1.5f, 0, mint);
                diamond(end, 6, mint);
                diamond(pos + V{92.f * sign, 0}, 3, bone);
            }
        }
        disk(pos, 55, dark);
        arc(pos, 55, 55, 0, pi * 2, ability ? 3 : 2, ability ? mint : cream);
        icon(pos, ability ? glyph(g.abilityOffer) : int(item), 34, mint);
        if (ability) {
            art.label(a.name, {x, 425}, 44, mint, .5f, true);
            art.label(abilityText(g, g.abilityOffer, false), {x, 471}, 21, bone);
            art.label(abilityText(g, g.abilityOffer, true), {x, 500}, 21, bone);
            continue;
        }
        art.label(c.name, {x, 436}, 46, cream, .5f, true);
        art.label(buffText(g, item), {x, 492}, 22, bone);
    }
    std::string equipment;
    for (int i = 0; i < 3; ++i) {
        if (i)
            equipment += "       /       ";
        equipment += std::string(keysFor[i]) + "   " + skill(g.slots[i]).name;
    }
    art.label(equipment, {640, 566}, 18, bone);
    art.label(g.full() && g.abilityOffer != Ability::Empty
                  ? "All slots full    /    Pick 2 to choose what to replace"
                  : "1  /  2     or click to equip",
              {640, 604}, 23, cream);
    art.label(
        g.story() ? (g.room == 3 && g.island.biome == Biome::Desert ? "Climb the pyramid"
                                                                        : "Cross the bridge to the east")
        : g.room == 3 && g.island.biome == Biome::Desert  ? "Next    /    Ascend the pyramid to Cloud"
        : g.room == 3 && g.island.biome == Biome::Cloud ? "Next    /    Choose a path and leap down"
        : g.room == 3 ? "Next    /    Pick a bridge to a new biome"
                      : TextFormat("%s    /    %s    /    %d%% ability chance",
                                   biomeNames[int(g.island.biome)], tier.name, tier.abilityPercent),
        {640, 656}, 19, mint);
}
void Client::victory() {
    DrawRectangle(0, 0, 1280, 720, Fade(dark, .38f));
    plank({222, 142, 836, 435});
    crest({640, 199}, 33, sun);
    art.label("Safe aboard", {640, 277}, 67, cream, .5f, true, 1);
    art.label("Congrats for beating the game!", {640, 344}, 31, bone);
    art.label("You can now keep playing in Endless Mode.", {640, 385}, 29, mint);
    button(0, "Endless mode");
    button(1, "Title");
    art.label(writeFailed ? "Could not save the unlock. It is available this session."
                          : "7 CHAPTERS     /     35 LEVELS     /     7 BOSSES",
              {640, 542}, 17, sun, .5f, false, 2);
}
void Client::results() {
    auto &s = g.score;
    plank({636, 26, 590, 669});
    art.label(TextFormat("Level %d reached", g.level), {931, 84}, 50, cream, .5f, true);
    art.label(TextFormat("Felled by %s",
                         g.pitLoss                                ? "a sky gap"
                         : (g.cause == King || g.cause == Raptor) ? dinosaurs[int(g.causeKind)]
                                                                  : species[g.cause].name),
              {931, 131}, 21, bone);
    stitch({699, 177}, {1162, 177}, cream);
    art.label(TextFormat("Best level   %d", std::max(g.level, save.depth)), {931, 216}, 33, sun, .5f,
              true);
    const char *items[] = {"Time",
                           "Dinosaurs defeated",
                           "Bosses defeated",
                           "Perfect defenses",
                           "Tripwire catches",
                           "Unhurt clearings"};
    int values[] = {0, s.defeated, (g.level - 1) / 5, s.perfects, s.trips, s.clean};
    for (int i = 0; i < 6; ++i) {
        float y = 282.f + i * 40;
        art.label(items[i], {727, y}, 23, bone, 0);
        art.label(i == 0 ? clockText(s.ticks) : std::to_string(values[i]), {1135, y}, 23, cream, 1);
    }
    stitch({699, 527}, {1162, 527}, cream);
    button(0, "New hunt");
    button(1, "Title");
    art.label(writeFailed ? "Records unavailable" : "R    New hunt      /      Esc    Title", {931, 651},
              18, cream);
}
void Client::draw() {
    art.reducedMotion = save.reduced;
    if (page == Page::Title || (page == Page::Settings && back == Page::Title))
        art.titleScene(g);
    else if (g.cinematic() || page == Page::Victory)
        cinema();
    else
        art.world(g);
    if (page == Page::Victory)
        return victory();
    if (page == Page::Play) {
        if (g.cinematic())
            return;
        if (g.fallen() || (g.stage == Stage::Finish && g.room == 3))
            return;
        hud();
        float fade = g.atFork()                        ? sat((g.h.p.x - g.exitX() + 68) / 68)
                     : g.level > 1 && g.level % 5 == 1 ? sat(1 - g.roomAge / 24.f)
                                                       : 0;
        if (fade > 0)
            DrawRectangle(0, 0, 1280, 720, Fade(dark, fade));
    } else if (page == Page::Title)
        title();
    else if (page == Page::Results)
        results();
    else {
        DrawRectangle(0, 0, 1280, 720, rgb(0x06182d, 156));
        if (page == Page::Guide)
            guide();
        if (page == Page::Settings)
            settings();
        if (page == Page::Pause)
            pause();
        if (page == Page::Loadout || page == Page::Replace)
            loadout();
        if (page == Page::Reward)
            choice();
    }
}
} // namespace salt

#ifndef NDEBUG
namespace salt {
// The bundle icon uses the same ammonite carving as the HUD.
void Client::exportIcon() {
    MakeDirectory("Saltspine.iconset");
    RenderTexture2D tile = LoadRenderTexture(1024, 1024);
    BeginTextureMode(tile);
    ClearBackground(BLANK);
    DrawRectangleRounded({24, 24, 976, 976}, .43f, 60, ink);
    DrawRectangleRounded({48, 48, 928, 928}, .4f, 60, rgb(0x205269));
    DrawRectangleRounded({59, 59, 906, 906}, .4f, 60, rgb(0x172f48));
    crest({512, 566}, 323, sun);
    EndTextureMode();
    Image source = LoadImageFromTexture(tile.texture);
    ImageFlipVertical(&source);
    for (int d : {16, 32, 128, 256, 512})
        for (int scale : {1, 2}) {
            Image image = ImageCopy(source);
            ImageResize(&image, d * scale, d * scale);
            ExportImage(image,
                        TextFormat("Saltspine.iconset/icon_%dx%d%s.png", d, d, scale == 2 ? "@2x" : ""));
            UnloadImage(image);
        }
    UnloadImage(source);
    UnloadRenderTexture(tile);
}
} // namespace salt
#endif
