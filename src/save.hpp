#pragma once
#include "game.hpp"
#include <cstdint>
#include <filesystem>
#include <istream>
#include <optional>
#include <ostream>
namespace salt {
struct Enemy;
struct SavedRun {
    Game game;
    Camera cam;
    static void write(std::ostream &output, const Game &g, const Camera &cam);
    static std::optional<SavedRun> parse(std::istream &input);
    static bool store(const Game &g, const Camera &cam);
    static std::optional<SavedRun> load();
    static void clear();
};
struct Save {
    int master = 65, music = 50, effects = 80;
    bool muted = false, reduced = false, endlessUnlocked = false;
    int depth = 0, high = 0;
    // Preserve prior records when loading and rewriting SALT1/SALT2 files.
    int best = 0, fastest = 0;
    std::uint64_t encounters = 0;
    static constexpr std::uint64_t entry(Species type, Dinosaur kind) {
        // Boss variants share a combat species but have separate guide entries.
        static_assert(SpeciesCount + int(Dinosaur::Count) <= 64);
        int bit = kind == Dinosaur::Breakwater ? int(type) : SpeciesCount + int(kind);
        return std::uint64_t{1} << bit;
    }
    bool seen(Species type, Dinosaur kind = Dinosaur::Breakwater) const {
        return (encounters & entry(type, kind)) != 0;
    }
    void sight(const Enemy &e);
    static Save parse(std::istream &input);
    void write(std::ostream &output) const;
    static Save load();
    // Cosmetic state lives separately from settings and score records.
    static int lastPortrait();
    static void rememberPortrait(int id);
    bool store() const;
    void record(int level, int score);
};
} // namespace salt
