#include "save.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
namespace salt {
namespace fs = std::filesystem;
static fs::path folder() {
#ifdef _WIN32
    if (auto p = std::getenv("LOCALAPPDATA"))
        return fs::path(p) / "Saltspine";
#elif defined(__APPLE__)
    if (auto p = std::getenv("HOME"))
        return fs::path(p) / "Library/Application Support/Saltspine";
#else
    if (auto p = std::getenv("XDG_DATA_HOME"))
        return fs::path(p) / "saltspine";
    if (auto p = std::getenv("HOME"))
        return fs::path(p) / ".local/share/saltspine";
#endif
    return {};
}
int Save::lastPortrait() {
    auto dir = folder();
    if (dir.empty())
        return 0;
    std::ifstream data(dir / "portrait.txt");
    int id = 0;
    return (data >> id) ? id : 0;
}
void Save::rememberPortrait(int id) {
    auto dir = folder();
    if (dir.empty())
        return;
    std::error_code error;
    fs::create_directories(dir, error);
    if (!error)
        std::ofstream(dir / "portrait.txt") << id << '\n';
}
void Save::sight(const Enemy &e) {
    // Skipping an entrance puts the boss straight on the ground.
    if (!e.arriving() || e.age >= e.touchdown())
        encounters |= entry(e.type, e.kind);
}
Save Save::parse(std::istream &input) {
    Save s;
    std::string tag, extra;
    if (!(input >> tag >> s.master >> s.music >> s.effects >> s.muted >> s.reduced >> s.best >>
          s.fastest) ||
        (tag != "SALT1" && tag != "SALT2" && tag != "SALT3" && tag != "SALT4") ||
        (tag != "SALT1" && !(input >> s.depth >> s.high)) ||
        ((tag == "SALT3" || tag == "SALT4") && !(input >> s.encounters)) ||
        (tag == "SALT4" && !(input >> s.endlessUnlocked)) || (input >> extra))
        return {};
    // Treat an invalid discovery mask as an empty journal. Keep valid records.
    constexpr int usedBits = SpeciesCount + int(Dinosaur::Count);
    if (s.encounters > (UINT64_MAX >> (64 - usedBits)))
        s.encounters = 0;
    for (auto v : {s.master, s.music, s.effects})
        if (v < 0 || v > 100)
            return {};
    if (s.best < 0 || s.fastest < 0 || s.depth < 0 || s.high < 0)
        return {};
    return s;
}
void Save::write(std::ostream &output) const {
    output << "SALT4 " << master << ' ' << music << ' ' << effects << ' ' << muted << ' ' << reduced
           << ' ' << best << ' ' << fastest << ' ' << depth << ' ' << high << ' ' << encounters
           << ' ' << endlessUnlocked << '\n';
}
Save Save::load() {
    auto path = folder();
    if (path.empty())
        return {};
    std::ifstream data(path / "records.txt");
    return parse(data);
}
bool Save::store() const {
    auto dir = folder();
    if (dir.empty())
        return false;
    std::error_code error;
    fs::create_directories(dir, error);
    if (error)
        return false;
    auto tmp = dir / "records.tmp";
    std::ofstream output(tmp);
    write(output);
    output.close();
    if (!output)
        return false;
    fs::rename(tmp, dir / "records.txt", error);
    return !error;
}
void Save::record(int level, int score) {
    depth = std::max(depth, level);
    high = std::max(high, score);
}
namespace {
void putV(std::ostream &o, V v) {
    o << v.x << ' ' << v.y << ' ';
}
bool getFloat(std::istream &i, float &v) {
    return (i >> v) && std::isfinite(v);
}
bool getV(std::istream &i, V &v) {
    return getFloat(i, v.x) && getFloat(i, v.y);
}
template <class Enum> bool getEnum(std::istream &i, Enum &value, int maxInclusive) {
    int raw = 0;
    if (!(i >> raw) || raw < 0 || raw > maxInclusive)
        return false;
    value = Enum(raw);
    return true;
}
} // namespace
void SavedRun::write(std::ostream &o, const Game &g, const Camera &cam) {
    o << std::setprecision(std::numeric_limits<float>::max_digits10);
    o << "SALTRUN1\n";
    putV(o, cam.center);
    o << cam.zoom << '\n';
    o << int(g.stage) << ' ' << int(g.run) << ' ' << g.level << ' ' << g.bossMaxHP << ' ' << g.seed
      << ' ' << g.random << ' ' << g.routeSeed << ' ' << g.room << ' ' << g.wave << ' ' << g.timer
      << ' ' << g.serial << ' ' << g.roomAge << ' ' << g.paused << ' ' << g.harmed << ' ' << g.moved
      << ' ' << g.planted << ' ' << g.guarded << ' ' << g.evaded << ' ' << g.pitLoss << ' '
      << g.healthWarned << ' ' << int(g.cause) << ' ' << int(g.causeKind) << ' ' << g.descent << ' '
      << g.lane << ' ' << int(g.previous) << ' ' << g.ventTick << ' ' << g.ventRest << ' '
      << g.ventRound << ' ' << g.bonusDamage << ' ' << g.extraReach << ' ' << g.speedBonus << ' '
      << g.mend << ' ' << g.knockbackBonus << ' ' << int(g.abilityOffer) << ' ' << int(g.lastOffer)
      << '\n';
    for (auto a : g.slots)
        o << int(a) << ' ';
    for (auto gift : g.offer)
        o << int(gift) << ' ';
    for (auto b : g.paths)
        o << int(b) << ' ';
    o << '\n';
    for (auto d : g.defeated)
        o << d << ' ';
    for (auto v : g.visits)
        o << v << ' ';
    for (auto t : g.toured)
        o << t << ' ';
    o << '\n';
    o << g.island.terrain << ' ' << g.island.theme << ' ' << g.island.waves << ' '
      << int(g.island.biome) << ' ' << int(g.island.boss) << ' ' << g.island.pools.size() << '\n';
    for (const auto &pool : g.island.pools) {
        putV(o, pool.p);
        o << pool.r << '\n';
    }
    const auto &h = g.h;
    putV(o, h.ground.safe);
    o << h.ground.fall << ' ' << h.ground.grace << ' ';
    putV(o, h.glide.delta);
    putV(o, h.diveTarget);
    o << h.diveHeight << ' ';
    putV(o, h.p);
    putV(o, h.prev);
    putV(o, h.aim);
    putV(o, h.vel);
    putV(o, h.lock);
    putV(o, h.cape);
    o << h.hp << ' ' << h.maxHP << ' ' << h.shield << ' ' << int(h.action) << ' ' << int(h.swing)
      << ' ' << h.blade.start << ' ' << h.blade.live << ' ' << h.blade.end << ' ' << h.blade.reach
      << ' ' << h.blade.radius << ' ' << h.blade.advance << ' ' << h.blade.power << ' ' << h.age
      << ' ' << h.combo << ' ' << h.comboLeft << ' ' << h.dashCD << ' ' << h.guardCD << ' ' << h.inv
      << ' ' << h.riposte << ' ' << h.swings << ' ';
    for (auto c : h.cool)
        o << c << ' ';
    o << h.gait << ' ' << h.aimDistance << ' ' << h.buffered << ' ' << h.released << '\n';
    putV(o, g.spear.p);
    putV(o, g.spear.prev);
    putV(o, g.spear.aim);
    o << g.spear.out << ' ' << g.spear.flying << ' ' << g.spear.stranded << '\n';
    putV(o, g.line.base);
    putV(o, g.line.previousEnd);
    o << g.line.age << ' ' << g.line.cool << ' ' << g.line.on << ' ' << g.line.boost << '\n';
    const auto &sc = g.score;
    o << sc.kills << ' ' << sc.links << ' ' << sc.perfects << ' ' << sc.multi << ' ' << sc.clean
      << ' ' << sc.defeated << ' ' << sc.trips << ' ' << sc.chain << ' ' << sc.best << ' ' << sc.last
      << ' ' << sc.ticks << '\n';
    o << g.pack.size() << '\n';
    for (const auto &e : g.pack) {
        putV(o, e.ground.safe);
        o << e.ground.fall << ' ' << e.ground.grace << ' ';
        putV(o, e.glide.delta);
        putV(o, e.lastSeen);
        o << e.lastGap << ' ' << e.obscured << ' ' << e.seeking << ' ' << e.returning << ' '
          << e.clearingGap << ' ' << e.pace << ' ' << e.force << ' ' << int(e.type) << ' '
          << int(e.kind) << ' ' << e.maxHP << ' ' << e.rank << ' ';
        putV(o, e.p);
        putV(o, e.prev);
        putV(o, e.face);
        putV(o, e.tail);
        putV(o, e.lock);
        putV(o, e.target);
        putV(o, e.kick);
        putV(o, e.contact);
        o << int(e.mode) << ' ' << int(e.move) << ' ' << e.id << ' ' << e.hp << ' ' << e.age << ' '
          << e.duration << ' ' << e.flank << ' ' << e.attack << ' ' << e.struck << ' ' << e.grace
          << ' ' << e.open << ' ' << e.flash << ' ' << e.bar << ' ' << e.used << ' ' << e.phase
          << ' ' << e.first << ' ' << e.rainDue << ' ' << e.gait << ' ' << e.reef << ' ';
        putV(o, e.deathPush);
        o << e.lastLift << ' ' << e.sweepStart << '\n';
    }
    o << g.shots.size() << '\n';
    for (const auto &s : g.shots) {
        putV(o, s.p);
        putV(o, s.prev);
        putV(o, s.v);
        o << s.id << ' ' << s.power << ' ' << s.life << ' ' << s.returned << ' ' << int(s.source)
          << ' ' << int(s.kind) << '\n';
    }
}
std::optional<SavedRun> SavedRun::parse(std::istream &i) {
    std::string tag, extra;
    SavedRun saved;
    auto &g = saved.game;
    if (!(i >> tag) || tag != "SALTRUN1")
        return std::nullopt;
    if (!getV(i, saved.cam.center) || !getFloat(i, saved.cam.zoom) || saved.cam.zoom <= 0)
        return std::nullopt;
    if (!getEnum(i, g.stage, int(Stage::Won)) || g.stage == Stage::Lost || g.stage == Stage::Won ||
        !getEnum(i, g.run, int(Run::Endless)))
        return std::nullopt;
    if (!(i >> g.level >> g.bossMaxHP >> g.seed >> g.random >> g.routeSeed >> g.room >> g.wave >>
          g.timer >> g.serial >> g.roomAge >> g.paused >> g.harmed >> g.moved >> g.planted >>
          g.guarded >> g.evaded >> g.pitLoss >> g.healthWarned) ||
        g.level < 1 || g.bossMaxHP < 0 || g.room < 0 || g.room > 3 || g.wave < 0 || g.timer < 0 ||
        g.serial < 0 || g.roomAge < 0)
        return std::nullopt;
    if (!getEnum(i, g.cause, SpeciesCount - 1) ||
        !getEnum(i, g.causeKind, int(Dinosaur::Count) - 1) || !(i >> g.descent >> g.lane) ||
        g.descent < 0 || g.lane < -1 || g.lane > 2 ||
        !getEnum(i, g.previous, int(Biome::Count)) ||
        !(i >> g.ventTick >> g.ventRest >> g.ventRound >> g.bonusDamage >> g.extraReach >>
          g.speedBonus >> g.mend >> g.knockbackBonus) ||
        g.ventTick < 0 || g.ventRest < 0 ||
        !getEnum(i, g.abilityOffer, int(Ability::Count) - 1) ||
        !getEnum(i, g.lastOffer, int(Ability::Count) - 1))
        return std::nullopt;
    for (auto &a : g.slots)
        if (!getEnum(i, a, int(Ability::Count) - 1))
            return std::nullopt;
    for (auto &gift : g.offer)
        if (!getEnum(i, gift, GiftCount - 1))
            return std::nullopt;
    for (auto &b : g.paths)
        if (!getEnum(i, b, int(Biome::Count)))
            return std::nullopt;
    for (auto &d : g.defeated)
        if (!(i >> d) || d < 0)
            return std::nullopt;
    for (auto &v : g.visits)
        if (!(i >> v) || v < 0)
            return std::nullopt;
    for (auto &t : g.toured)
        if (!(i >> t))
            return std::nullopt;
    size_t poolCount = 0;
    if (!(i >> g.island.terrain >> g.island.theme >> g.island.waves) || g.island.waves < 0 ||
        !getEnum(i, g.island.biome, int(Biome::Count) - 1) ||
        !getEnum(i, g.island.boss, int(Dinosaur::Count) - 1) || !(i >> poolCount) ||
        poolCount > 64)
        return std::nullopt;
    g.island.pools.resize(poolCount);
    for (auto &pool : g.island.pools)
        if (!getV(i, pool.p) || !getFloat(i, pool.r) || pool.r < 0)
            return std::nullopt;
    auto &h = g.h;
    if (!getV(i, h.ground.safe) || !(i >> h.ground.fall >> h.ground.grace) || h.ground.fall < 0 ||
        h.ground.grace < 0 || !getV(i, h.glide.delta) || !getV(i, h.diveTarget) ||
        !getFloat(i, h.diveHeight) || !getV(i, h.p) || !getV(i, h.prev) || !getV(i, h.aim) ||
        !getV(i, h.vel) || !getV(i, h.lock) || !getV(i, h.cape) ||
        !(i >> h.hp >> h.maxHP >> h.shield) || h.maxHP < 1 || h.hp < 0 || h.hp > h.maxHP ||
        h.shield < 0 || !getEnum(i, h.action, int(Action::Blocking)) || !getEnum(i, h.swing, Spin) ||
        !(i >> h.blade.start >> h.blade.live >> h.blade.end) || !getFloat(i, h.blade.reach) ||
        !getFloat(i, h.blade.radius) || !getFloat(i, h.blade.advance) || !(i >> h.blade.power) ||
        !(i >> h.age >> h.combo >> h.comboLeft >> h.dashCD >> h.guardCD >> h.inv >> h.riposte >>
          h.swings) ||
        h.blade.start < 0 || h.blade.live < 0 || h.blade.end < 0 || h.blade.power < 0)
        return std::nullopt;
    for (auto &c : h.cool)
        if (!(i >> c))
            return std::nullopt;
    if (!getFloat(i, h.gait) || !getFloat(i, h.aimDistance) || !(i >> h.buffered >> h.released))
        return std::nullopt;
    if (!getV(i, g.spear.p) || !getV(i, g.spear.prev) || !getV(i, g.spear.aim) ||
        !(i >> g.spear.out >> g.spear.flying >> g.spear.stranded))
        return std::nullopt;
    if (!getV(i, g.line.base) || !getV(i, g.line.previousEnd) ||
        !(i >> g.line.age >> g.line.cool >> g.line.on >> g.line.boost))
        return std::nullopt;
    auto &sc = g.score;
    if (!(i >> sc.kills >> sc.links >> sc.perfects >> sc.multi >> sc.clean >> sc.defeated >>
          sc.trips >> sc.chain >> sc.best >> sc.last >> sc.ticks))
        return std::nullopt;
    size_t packCount = 0;
    if (!(i >> packCount) || packCount > 256)
        return std::nullopt;
    g.pack.resize(packCount);
    for (auto &e : g.pack) {
        if (!getV(i, e.ground.safe) || !(i >> e.ground.fall >> e.ground.grace) ||
            e.ground.fall < 0 || e.ground.grace < 0 || !getV(i, e.glide.delta) ||
            !getV(i, e.lastSeen) ||
            !(i >> e.lastGap >> e.obscured >> e.seeking >> e.returning >> e.clearingGap) ||
            !getFloat(i, e.pace) || !getFloat(i, e.force) ||
            !getEnum(i, e.type, SpeciesCount - 1) ||
            !getEnum(i, e.kind, int(Dinosaur::Count) - 1) || !(i >> e.maxHP >> e.rank) ||
            e.maxHP < 0 || e.rank < 0 || !getV(i, e.p) || !getV(i, e.prev) || !getV(i, e.face) ||
            !getV(i, e.tail) || !getV(i, e.lock) || !getV(i, e.target) || !getV(i, e.kick) ||
            !getV(i, e.contact) || !getEnum(i, e.mode, int(Mode::Dead)) ||
            !getEnum(i, e.move, MoveCount - 1) ||
            !(i >> e.id >> e.hp >> e.age >> e.duration >> e.flank >> e.attack >> e.struck >>
              e.grace >> e.open >> e.flash >> e.bar >> e.used >> e.phase >> e.first >> e.rainDue) ||
            !getFloat(i, e.gait) || !(i >> e.reef) || !getV(i, e.deathPush) ||
            !getFloat(i, e.lastLift) || !getFloat(i, e.sweepStart))
            return std::nullopt;
    }
    size_t shotCount = 0;
    if (!(i >> shotCount) || shotCount > 512)
        return std::nullopt;
    g.shots.resize(shotCount);
    for (auto &s : g.shots) {
        if (!getV(i, s.p) || !getV(i, s.prev) || !getV(i, s.v) ||
            !(i >> s.id >> s.power >> s.life >> s.returned) ||
            !getEnum(i, s.source, SpeciesCount - 1) ||
            !getEnum(i, s.kind, int(Dinosaur::Count) - 1))
            return std::nullopt;
    }
    if (i >> extra)
        return std::nullopt;
    g.paused = false;
    g.h.buffered = g.h.released = false;
    g.events.clear();
    return saved;
}
bool SavedRun::store(const Game &g, const Camera &cam) {
    auto dir = folder();
    if (dir.empty())
        return false;
    std::error_code error;
    fs::create_directories(dir, error);
    if (error)
        return false;
    auto tmp = dir / "run.tmp";
    std::ofstream output(tmp);
    write(output, g, cam);
    output.close();
    if (!output)
        return false;
    fs::rename(tmp, dir / "run.txt", error);
    return !error;
}
std::optional<SavedRun> SavedRun::load() {
    auto dir = folder();
    if (dir.empty())
        return std::nullopt;
    std::ifstream data(dir / "run.txt");
    if (!data)
        return std::nullopt;
    return parse(data);
}
void SavedRun::clear() {
    auto dir = folder();
    if (dir.empty())
        return;
    std::error_code error;
    fs::remove(dir / "run.txt", error);
}
} // namespace salt
