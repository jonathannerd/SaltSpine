#pragma once
#include "audio.hpp"
#include "paint.hpp"
#include <random>
#include <unordered_set>
namespace salt {
enum class Page { Title, Play, Pause, Settings, Reward, Results, Loadout, Replace, Guide, Victory };
struct Client {
    Game g;
    Wheel clock;
    Paint art;
    Audio audio;
    Save save;
    std::optional<SavedRun> savedRun, levelStart;
    Page page = Page::Title, back = Page::Title;
    unsigned seed = 0;
    std::mt19937 random{std::random_device{}()};
    std::unordered_set<unsigned> played;
    std::array<Dinosaur, 6> titleDeck{Dinosaur::Rex,   Dinosaur::Trike,  Dinosaur::Spino,
                                      Dinosaur::Stego, Dinosaur::Bronto, Dinosaur::Anky};
    size_t remainingTitles = 0;
    void nextSeed();
    V mouse{}, oldMouse{};
    int guideBiome = 0;
    int selected = -1;
    Page returnTo = Page::Play;
    int focus = 0, stop = 0, lockout = 0;
    bool exit = false, suppress = false, noRecords = false, writeFailed = false;
    float uiTime = 0;
    void go(Page next);
    void start(unsigned seed, Run mode = Run::Endless, bool retry = false);
    void resume();
    void cinema();
    void victory();
    void discover();
    void input(Viewport view, float dt);
    void update(float dt, Input in);
    void follow(float dt);
    void draw();
    void hud();
    void title();
    void pause();
    void choice();
    void loadout();
    void guide();
    void belt(float y);
    void results();
    void settings();
    void icon(V p, int i, float r, Color col);
    void plank(Rectangle r, bool selected = false);
    int options() const;
    void select(int index);
    Rectangle bounds(int index) const;
    void button(int index, const char *msg);
    void gallery();
    void exportIcon();
    bool replayEndless();
};
} // namespace salt
