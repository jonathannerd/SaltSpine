// Optional offline capture. Run in an empty folder with ffmpeg on PATH.
// This target is never linked into Saltspine.
#include "../tests/endless_pilot.hpp"
#include "client.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
using namespace salt;

class Film {
    std::array<std::vector<short>, CueCount> voices;
    std::vector<float> mix;
    Orchestra music;
    int frames = 0;
    FILE *video = nullptr;
    RenderTexture2D small{};
    static constexpr int fps = 60;

  public:
    bool open() {
        if (std::filesystem::exists("picture.mp4") || std::filesystem::exists("mix.pcm"))
            return false;
        for (int i = 0; i < CueCount; ++i)
            voices[i] = soundSamples(Cue(i));
        small = LoadRenderTexture(1280, 720);
        video =
            popen("ffmpeg -nostdin -loglevel error -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - -vf "
                  "vflip -vcodec libx264 -pix_fmt yuv420p -preset veryfast -crf 16 -n picture.mp4",
                  "w");
        return video != nullptr;
    }
    void cue(Cue c, float gain, float pitch = 1) {
        auto &data = voices[c];
        size_t start = size_t(frames) * rate / fps;
        const size_t length = size_t(data.size() / double(pitch));
        if (mix.size() < start + length)
            mix.resize(start + length);
        for (size_t j = 0; j < length; ++j)
            mix[start + j] += data[size_t(j * double(pitch))] * gain;
    }
    void draw(Client &c) {
        if (c.g.island.biome == Biome::Beach && frames % (fps * 15 / 2) == 0)
            cue(Surf, .37f);
        bool fighting = c.page == Page::Play && c.g.stage == Stage::Fight;
        bool boss = fighting && c.g.room == 3 && !c.g.pack.empty();
        size_t first = size_t(frames) * rate / fps, end = size_t(frames + 1) * rate / fps;
        std::vector<short> pcm(end - first);
        music.render(pcm, boss ? bossSong : int(c.g.island.biome), boss && c.g.pack.front().phase,
                     fighting ? .65f : .32f);
        if (mix.size() < end)
            mix.resize(end);
        for (size_t j = first; j < end; ++j)
            mix[j] += pcm[j - first];
        c.art.begin(c.g);
        c.draw();
        c.art.end(Viewport(GetScreenWidth(), GetScreenHeight()));
        BeginTextureMode(small);
        DrawTexturePro(c.art.frame.texture, {0, 0, 2560, -1440}, {0, 0, 1280, 720}, {}, 0, WHITE);
        EndTextureMode();
        Image image = LoadImageFromTexture(small.texture);
        std::fwrite(image.data, 4, 1280 * 720, video);
        UnloadImage(image);
        ++frames;
    }
    bool finish() {
        UnloadRenderTexture(small);
        int status = pclose(video);
        mix.resize(size_t(frames) * rate / fps);
        std::ofstream sound("mix.pcm", std::ios::binary);
        for (size_t i = 0; i < mix.size(); ++i) {
            short sample = short(29400 * std::tanh(mix[i] / 25000) * sat((mix.size() - i) / 16000.f));
            sound.write(reinterpret_cast<char *>(&sample), 2);
        }
        return !status && bool(sound);
    }
};
// Cut together highlights from one uninterrupted, input-driven run.
static bool highlights(Client &c, Film &film) {
    c.select(0);
    bool climbed = false, landed = false;
    for (int i = 0; i < hz * 1600 && c.page != Page::Results; ++i) {
        auto &g = c.g;
        if (c.page == Page::Reward) {
            if (g.level == 5 || g.level == 10) {
                c.focus = draft(g);
                for (int j = 0; j < 82; ++j) {
                    c.art.animate(1.f / 60);
                    film.draw(c);
                }
                film.cue(Pick, .72f);
            }
            c.select(draft(g));
        }
        Input in = voyage(g);
        if (!g.pack.empty() && g.pack[0].arriving() && g.pack[0].age + 1 < arrivalTicks)
            in = {.aim = {1, 0}};
        if (g.stage == Stage::Path)
            in.aim = {1, 0};
        bool stopped = c.stop > 0;
        if (stopped)
            in = {in.move, in.aim};
        c.mouse = c.art.cam.screen(g.h.p + in.aim * 177);
        c.update(step, in);
        int t = g.roomAge - (g.room == 3 ? arrivalTicks - 1 : 0);
        climbed |= g.climbing();
        landed |= g.descent > 0;
        bool take = (g.level == 1 && g.stage == Stage::Fight) || (g.level == 5 && t > 102 && t < 393) ||
                    (g.level == 7 && t > 57 && t < 298) ||
                    (g.level == 10 && ((t > 180 && t < 587) || g.stage == Stage::Finish)) ||
                    (g.level == 12 && t > 129 && t < 472) ||
                    (g.level == 15 && ((t > 131 && t < 450) || t > 989)) || (g.level == 16 && t < 358) ||
                    g.atFork() || g.stage == Stage::Fall;
        if (g.room == 3 && g.stage == Stage::Fight && t <= 0 && g.level <= 15)
            take = true;
        if (take) {
            if (!stopped)
                for (auto &e : g.events)
                    film.cue(e.cue, .92f, isCall(e.cue) ? callPitch(g.island.boss) *
                                             (g.stage == Stage::Finish ? .76f : 1.f) : 1.f);
            if (i % 2 == 0)
                film.draw(c);
        }
    }
    if (c.page != Page::Results || !climbed || !landed)
        return false;
    unsigned previous = c.g.seed;
    for (int j = 0; j < 100; ++j)
        film.draw(c);
    c.select(0);
    return c.page == Page::Play && c.g.seed != previous;
}
int main() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(640, 360, "Saltspine replay");
    SetExitKey(KEY_NULL);
    SetTargetFPS(0);
    Client c;
    c.noRecords = true;
    c.art.init();
    c.seed = 3595;
    Film film;
    if (!film.open())
        return 2;
    c.save.endlessUnlocked = true;
    c.go(Page::Title);
    for (int i = 0; i < 108; ++i) {
        c.art.animate(1.f / 60);
        film.draw(c);
    }
    bool success = highlights(c, film);
    bool saved = film.finish();
    c.art.close();
    CloseWindow();
    std::printf("Fresh seed %u after defeat on seed 3595\n", c.seed);
    return success && saved ? 0 : 1;
}
