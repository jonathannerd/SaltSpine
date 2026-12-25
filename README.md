# Saltspine

A single-player action roguelike built in C++20 and raylib 6.0. Survive a shipwreck, recover your spear, and fight through seven biomes filled with dinosaurs and bosses. Beat Story Mode to unlock Endless Mode with branching routes and unlimited levels.

![The hunter facing a Stegosaurus on the shore at sunset](docs/title.png)

## Download

1. **Get the source** from [SaltSpine on GitHub](https://github.com/jonathannerd/SaltSpine):
   - Click **Code → Download ZIP** and unzip it, **or**
   - Clone it with Git:
     ```sh
     git clone https://github.com/jonathannerd/SaltSpine.git
     cd SaltSpine
     ```
2. **Build and launch:**
   - **macOS / Linux:** Run `./run.sh` from the folder (requires a C++20 compiler, CMake 3.20+, and Git; raylib 6.0 is fetched automatically if not installed). On macOS, you can then open **build/Saltspine.app** directly.
   - **Windows:** Configure and build with CMake and Visual Studio (`cmake -S . -B build -A x64 && cmake --build build --config Release --parallel`), then run `build\bin\saltspine.exe`.
   - Pre-built binaries (if published) are available on the [Releases](https://github.com/jonathannerd/SaltSpine/releases) page.
