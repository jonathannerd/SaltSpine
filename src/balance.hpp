#pragma once
#include <array>
#include <cmath>
namespace salt {
constexpr int hz = 120, fullHP = 30;
constexpr int enemyFallTicks = 90, bossFallTicks = 252, hunterFallTicks = 234;
constexpr int kneeTick = 54, spearDropTick = 78, proneTick = 168;
constexpr float step = 1.f / hz, runSpeed = 300, body = 15;
constexpr float width = 530, depth = 365, bridge = 250, roomSpacing = width + bridge + 468;
constexpr int brace = 18, charged = 66, bufferWindow = 12, comboWindow = 48;
constexpr int dashTime = 23, dashCooldown = 84, guardTime = 35, guardCooldown = 60;
constexpr int safeFrom = 2, safeUntil = 17, perfectUntil = 9, guardUntil = 24, counterTime = 54;
constexpr int absorbTime = 60, absorbHeal = 2;
constexpr float hitRadius = body + 9, deflectRadius = 76, absorbRadius = 44, absorbHeight = 44;
constexpr float dashLength = 112, minLine = 40, strain = 475, breaking = 520;
constexpr int lineArm = 12, lineGrace = 6, recall = 90, missed = 150, caught = 240;
constexpr int stagger = 96, exposedTime = 150;
constexpr int hitProtection = 60, hurtTime = 18, chainWindow = 420;
constexpr int throwDamage = 40;
constexpr int tripDamage = 16, chargedTripDamage = 26;
constexpr int pearlLife = 240, pearlDamage = 28;
constexpr float minThrust = 125, sweepDegrees = 145, guardHalf = 75, armorHalf = 62.5f;
constexpr float torsoBack = 40, torsoFront = 58, torsoRadius = 50, bossFoot = 32;
constexpr float clubRadius = 24, clubSpan = 205, shoveSpan = 105;
constexpr float ramLane = 33, bossLane = 55, reflectSpeed = 1.35f;
constexpr int pointsPerfect = 40, pointsMulti = 75, pointsClean = 100;
enum Swing { Jab, Advance, Hook, Thrust, Counter, Spin };
struct Blade {
    int start, live, end;
    float reach, radius, advance;
    int power;
};
constexpr std::array<Blade, 6> blades{{{6, 7, 14, 110, 10, 0, 12},
                                       {7, 8, 15, 127, 11, 16, 15},
                                       {12, 12, 23, 116, 10, 0, 23},
                                       {5, 11, 27, 178, 14, 0, 42},
                                       {3, 10, 15, 150, 12, 30, 31},
                                       {6, 36, 16, 150, 13, 0, 32}}};
enum Species {
    Reed,
    Pipe,
    Ram,
    King,
    Ptero,
    Gull,
    Dilo,
    Compy,
    Pachy,
    Cryo,
    Sail,
    Guan,
    Croc,
    Theri,
    Raptor,
    Utah,
    Kentro,
    Allo,
    Sucho,
    Proto,
    Ovi,
    Troodon,
    Archae,
    Rhampho,
    Quetz,
    SpeciesCount
};
struct Beast {
    const char *name;
    int hp;
    float r, speed;
    int value;
};
constexpr std::array<Beast, SpeciesCount> species{
    {{"Reedclaw", 26, 18, 205, 100},           {"Pipecrest", 40, 23, 135, 160},
     {"Ramshield", 92, 35, 125, 240},          {"Breakwater", 540, 65, 115, 1200},
     {"Pterodactyl", 32, 21, 165, 155},        {"Ichthyornis", 24, 17, 179, 135},
     {"Dilophosaurus", 39, 22, 140, 170},      {"Compsognathus", 19, 15, 239, 105},
     {"Pachycephalosaurus", 61, 26, 150, 190}, {"Cryolophosaurus", 48, 24, 138, 180},
     {"Dimetrodon", 50, 26, 128, 185},         {"Guanlong", 36, 20, 174, 160},
     {"Deinosuchus", 71, 29, 123, 215},        {"Therizinosaurus", 55, 25, 152, 195},
     {"Velociraptor", 102, 30, 205, 400},      {"Utahraptor", 74, 25, 224, 275},
     {"Kentrosaurus", 112, 32, 122, 310},      {"Allosaurus", 102, 31, 187, 330},
     {"Suchomimus", 81, 27, 157, 290},         {"Protoceratops", 86, 28, 153, 238},
     {"Oviraptor", 46, 21, 188, 220},          {"Troodon", 58, 23, 219, 245},
     {"Archaeopteryx", 37, 20, 212, 193},      {"Rhamphorhynchus", 54, 23, 168, 241},
     {"Quetzalcoatlus", 388, 48, 193, 1200}}};
enum Move {
    Bite,
    Spit,
    Bash,
    Shove,
    Rush,
    Tide,
    Rain,
    Jaws,
    Stomp,
    Quills,
    Torrent,
    Dive,
    Drop,
    Venom,
    Dart,
    Skull,
    Frost,
    Flame,
    Leap,
    Ambush,
    Claw,
    Pounce,
    Gore,
    Hammer,
    HookClaw,
    Blizzard,
    Eruption,
    MoveCount
};
struct Pattern {
    int wind, track, active, rest, power;
    float length;
    bool block;
};
constexpr std::array<Pattern, MoveCount> patterns{
    {{48, 24, 24, 64, 4, 145, true},     {75, 50, 1, 160, 5, 315, true},
     {90, 48, 67, 80, 7, 345, false},    {54, 30, 14, 66, 6, 135, true},
     {105, 50, 100, 100, 9, 550, false}, {92, 0, 36, 84, 7, 205, false},
     {84, 54, 37, 96, 4, 315, true},     {62, 32, 21, 69, 8, 181, true},
     {97, 39, 12, 93, 9, 168, false},    {87, 0, 1, 79, 5, 293, true},
     {77, 39, 49, 86, 4, 352, true},     {78, 35, 38, 107, 5, 365, true}, // diving pass
     {92, 36, 10, 120, 4, 68, false},                                     // dropped shell
     {76, 32, 28, 139, 3, 338, true},                                     // venom doublet
     {37, 12, 17, 76, 3, 139, true},                                      // skirmisher
     {66, 22, 41, 94, 6, 317, false},                                     // skull rush
     {86, 33, 1, 151, 4, 277, true},                                      // ice fan
     {86, 32, 43, 119, 5, 204, false},                                    // fire breath
     {86, 29, 47, 105, 6, 81, false},                                     // jumping strike
     {68, 23, 28, 125, 7, 233, true},                                     // ambush
     {62, 26, 26, 85, 6, 132, true},                                      // claws
     {64, 19, 34, 81, 5, 281, true},                                      // pack pounce
     {72, 26, 22, 76, 7, 172, true},                                      // horn rake
     {97, 0, 46, 94, 8, 210, false},                                      // club
     {70, 37, 31, 81, 7, 217, true},                                      // hook
     {99, 21, 46, 91, 4, 320, true},                                      // blizzard
     {114, 48, 19, 90, 8, 87, false}}};
enum Gift { None, Heal, Edge, Heart, Fleet, Reach, Ward, Mending, Knockback, GiftCount };
enum class Tier { Easy, Medium, Hard };
struct RewardTier {
    const char *name, *buff;
    int abilityPercent;
};
constexpr std::array<RewardTier, 3> rewardTiers{{
    {"EASY", "Standard", 10}, {"MEDIUM", "Strong", 20}, {"HARD", "Elite", 30}
}};
struct Card {
    const char *name;
    std::array<int, 3> amount; // Easy, Medium, Hard
};
constexpr std::array<Card, GiftCount> cards{{
    {"", {}},
    {"Spring water", {10, 13, 16}},
    {"Flint edge", {2, 3, 4}},
    {"Amber heart", {3, 4, 5}},
    {"Swift current", {5, 7, 9}},
    {"Long haft", {8, 10, 12}},
    {"Coral plate", {6, 8, 10}},
    {"Fresh spring", {1, 2, 3}},
    {"Riptide", {20, 25, 30}}
}};
constexpr std::array heartHeal{5, 7, 9};
enum class Dinosaur {
    Breakwater,
    Rex,
    Stego,
    Bronto,
    Spino,
    Trike,
    Pack,
    Anky,
    Bary,
    Yuty,
    Carno,
    Styraco,
    Quetzal,
    Count
};
constexpr std::array<const char *, int(Dinosaur::Count)> dinosaurs{
    "Breakwater",  "Tyrannosaurus rex", "Stegosaurus",   "Brontosaurus", "Spinosaurus",
    "Triceratops", "Velociraptor pack", "Ankylosaurus",  "Baryonyx",     "Yutyrannus",
    "Carnotaurus", "Styracosaurus",     "Quetzalcoatlus"};
enum class Biome { Beach, Jungle, Tundra, Volcano, Swamp, Desert, Cloud, Count };
constexpr std::array biomeNames{"Beach", "Jungle", "Tundra", "Volcano", "Swamp", "Desert", "Cloud"};
constexpr int biomeCount = int(Biome::Count);
constexpr int pitDamage = 5, fallTicks = 36, landingGrace = 72, descentTicks = 44;
constexpr float sandPull = 86.f;
constexpr int geyserBurst = 4 * hz, geyserWarning = hz;
constexpr int minVentRest = 3 * hz / 2, maxVentRest = 4 * hz;
constexpr Tier tierFor(Biome b) {
    if (b == Biome::Beach || b == Biome::Swamp)
        return Tier::Easy;
    if (b == Biome::Jungle || b == Biome::Volcano)
        return Tier::Medium;
    return Tier::Hard;
}
constexpr const RewardTier &rewardsFor(Biome b) {
    return rewardTiers[int(tierFor(b))];
}
// Bridge weighting is independent of payouts. Keep existing seeds and route history stable.
constexpr bool favoredRoute(Biome b) {
    return b == Biome::Beach || b == Biome::Jungle || b == Biome::Swamp;
}
constexpr std::array<std::array<Species, 4>, biomeCount> natives{{{Ptero, Gull, Reed, Pipe},
                                                                  {Dilo, Compy, Reed, Ptero},
                                                                  {Pachy, Cryo, Ram, Gull},
                                                                  {Sail, Guan, Ram, Compy},
                                                                  {Croc, Theri, Dilo, Pipe},
                                                                  {Ovi, Proto, Guan, Pachy},
                                                                  {Archae, Troodon, Rhampho, Guan}}};
constexpr std::array hunters{Sucho, Utah, Kentro, Allo, Sucho, Proto, Rhampho};
constexpr std::array storyRoute{Biome::Beach,   Biome::Swamp,  Biome::Jungle, Biome::Volcano,
                                Biome::Tundra,  Biome::Desert, Biome::Cloud};
constexpr int storyLevels = int(storyRoute.size()) * 5;
constexpr int openingTicks = 25 * hz, rescueTicks = 14 * hz;
constexpr std::array routeBosses{
    Dinosaur::Trike,   Dinosaur::Pack,    Dinosaur::Anky,    Dinosaur::Rex,    Dinosaur::Spino,
    Dinosaur::Styraco, Dinosaur::Quetzal, Dinosaur::Bary,    Dinosaur::Bronto, Dinosaur::Yuty,
    Dinosaur::Carno,   Dinosaur::Stego,   Dinosaur::Styraco, Dinosaur::Quetzal};
constexpr Biome biomeAt(int level) {
    return Biome(((level - 1) / 5) % int(Biome::Count));
}
constexpr Dinosaur bossAt(int level) {
    return routeBosses[((level - 1) / 5) % routeBosses.size()];
}
constexpr int jumpTime = 76, diveTime = 14, blockTime = 84, diveDamage = 48;
constexpr float fullStrikeKick = 4.f;
constexpr float diveRange = 115, diveRadius = 54, mudSpeed = .56f;
// Level one is the baseline. Bound locomotion separately to preserve readable attacks.
struct Difficulty {
    float health, damage, speed;
};
inline Difficulty difficulty(int level) {
    float n = float(level <= 1 ? 1 : level > 1001 ? 1001 : level);
    float growth = n * std::log2(n);
    return {1 + .0021f * growth, 1 + .00165f * growth, 1 + std::fmin(.60f, .00096f * growth)};
}
// The visible masonry and the hunter share the same step dimensions.
constexpr float pyramidBase = 598, ledgeWidth = 16, ledgeRise = 13;
constexpr int climbSteps = 32;
constexpr float pyramidExit = pyramidBase + climbSteps * ledgeWidth;
constexpr int arrivalTicks = 330, callTick = 130;
enum class Ability { Empty, Dash, Deflect, Cord, Spin, Absorb, Throw, Parry, Jump, Block, Count };
struct Skill {
    const char *name, *first, *second;
    int cooldown;
};
constexpr std::array<Skill, int(Ability::Count)> skills{
    {{"Empty", "Gain an ability", "after a level.", 0},
     {"Dash", "Burst in your move direction.", "Dodge through a hit to counter.", dashCooldown},
     {"Deflect", "Face bites or shots for 0.2s.", "Aim to send shots back.", guardCooldown},
     {"Tripwire", "Plant a cord. Move away.", "Press again to trip foes.", caught},
     {"Whirlwind", "Spin your spear in a full circle.", "Hit each foe once for 32.", 252},
     {"Absorb", "Catch a shot or falling shell in 0.5s.", "Heal up to 2 HP. Reuse in 7s.", 840},
     {"Spear throw", "Hit for 40 to return instantly.", "Miss? Walk over it to retrieve.", 138},
     {"Parry", "Face a melee hit just in time.", "Triple thrust damage, double push.", 147},
     {"Jump", "Leap over ground attacks.", "Press again to dive at your aim.", 288},
     {"Spear block", "Stop charges and block all hits.", "Lasts 0.7s. Reuse in 5s.", 600}}};
inline const Skill &skill(Ability a) {
    return skills[int(a)];
}
} // namespace salt
