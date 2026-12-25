#include "buttons.hpp"
#include "client.hpp"
#include <charconv>
#include <chrono>
#include <iostream>
using namespace salt;
int main(int argc, char **argv) {
    unsigned seed = unsigned(std::chrono::system_clock::now().time_since_epoch().count());
    bool direct = false, gallery = false, bench = false, story = false;
    int status = 0;
#ifndef NDEBUG
    bool voyage = false;
#endif
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--seed" && i + 1 < argc) {
            std::string number = argv[++i];
            auto result = std::from_chars(number.data(), number.data() + number.size(), seed);
            if (result.ec != std::errc{} || result.ptr != number.data() + number.size())
                return 2;
            direct = true;
        } else if (arg == "--benchmark")
            bench = true;
        else if (arg == "--endless")
            direct = true;
        else if (arg == "--story")
            direct = story = true;
#ifndef NDEBUG
        else if (arg == "--gallery")
            gallery = true;
        else if (arg == "--voyage" || arg == "--replay")
            voyage = true;
#endif
        else {
            std::cerr << "Usage: saltspine [--seed N] [--story | --endless] [--benchmark]\n";
            return 2;
        }
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
    InitWindow(1152, 648, "Saltspine");
    if (!IsWindowReady())
        return 1;
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL);
    SetTargetFPS(120);
    Buttons::listen();
    Client c;
    c.seed = seed;
    c.art.init();
    c.save = Save::load();
    if (!gallery) {
        c.audio.init();
        c.audio.sync(c.save);
    }
#ifndef NDEBUG
    c.noRecords = true;
    if (gallery) {
        c.gallery();
        c.exit = true;
    }
    if (voyage) {
        status = c.replayEndless() ? 0 : 1;
        c.exit = true;
    }
#endif
    if (!bench && !direct && !c.noRecords)
        c.savedRun = SavedRun::load();
    const Run mode = story || !c.save.endlessUnlocked ? Run::Story : Run::Endless;
    if (bench) {
        c.noRecords = true;
        c.start(direct ? seed : 173, mode, true);
        for (int i = 0; i < hz; ++i)
            c.update(step, {});
    } else if (direct)
        c.start(seed, mode);
    else
        c.go(Page::Title);
    while (!c.exit && !WindowShouldClose()) {
        float dt = std::min(GetFrameTime(), .1f);
        Viewport view(GetScreenWidth(), GetScreenHeight());
        if (!bench)
            c.input(view, dt);
        else if (IsKeyPressed(KEY_ENTER))
            bench = false;
        else if (IsKeyPressed(KEY_ESCAPE)) {
            bench = false;
            c.go(Page::Title);
        }
        c.audio.update(dt, c.g, c.page == Page::Play && c.g.stage == Stage::Fight && !bench);
        c.art.begin(c.g);
        c.draw();
        c.art.end(view);
    }
    ShowCursor();
    c.audio.close();
    c.art.close();
    CloseWindow();
    return status;
}
