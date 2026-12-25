# Saltspine

A single-player dinosaur action game built in C++20 and raylib 6.0. Survive a shipwreck, recover your spear and find a way home across seven chapters. Every fifth level ends with a boss. Finishing the story unlocks Endless Mode.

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
   - **macOS / Linux:** Run `./run.sh` from the folder (requires a C++20 compiler, CMake 3.20+, and Git; raylib 6.0 is fetched automatically if not already installed). On macOS, you can then also open **build/Saltspine.app** directly.
   - **Windows:** Follow the Windows build commands in [Build](#build) below.
   - Pre-built binaries (if published) can be downloaded from the repository’s [Releases](https://github.com/jonathannerd/SaltSpine/releases) page.

## Play

On macOS or Linux, run `./run.sh` from the checkout. The launcher resolves its own location, builds changed sources and forwards its arguments. On macOS you can also open **build/Saltspine.app** after building. The local bundle is ad hoc signed when codesign is available. Distribution signing and notarization are separate release tasks.

### Start a run

Choose **Start run** to play Story Mode. Press **Enter** to skip a scene or a boss entrance. On the first beach, two blue Reedclaws are already closing in. Use **WASD** to run east and walk over the glowing spear. Aim with the mouse. Tap left mouse for a three-hit combo or hold until the tip flashes, then release for a full thrust.

![The trade ship under sail](docs/trade-ship.png)

The 25-second opening follows the captain from [the helm](docs/helm.png) through [the wreck](docs/shipwreck.png) to [the dinghy](docs/dinghy.png). The captain and the dinghy share their artwork with the first beach.

**Story Mode** has 35 levels. Each chapter has four regular levels and a boss. After a clear, pick a reward and walk east. There is one way forward. Climb the pyramid after the Desert boss. Defeat the Cloud boss to finish the story and unlock Endless Mode. Use **R** on the results screen to start a fresh hunt in the same mode. Story retries go straight to the beach.

| Chapter | Levels | Biome |
| --- | --- | --- |
| 1 | 1–5 | Beach |
| 2 | 6–10 | Swamp |
| 3 | 11–15 | Jungle |
| 4 | 16–20 | Volcano |
| 5 | 21–25 | Tundra |
| 6 | 26–30 | Desert |
| 7 | 31–35 | Cloud |

**Endless Mode** starts a fresh, armed hunt with the original branching routes, preview signs, boss rotations and unlimited levels. After victory, select Endless Mode on the congratulations screen or the title screen. Story Mode stays available for replay.

**Low health** turns the health bar red and plays a short alert once when you fall below 10 HP. Recover to at least 10 HP to rearm the alert. Adjust it with **Settings → Effects**.

**Defeats** play out in the arena. Dinosaurs crumple, skid or fold their wings as they fall. A final boss hit brings the camera closer for the collapse and impact. On a fatal hit, the hunter drops to both knees, loses the spear and falls forward before the results appear. Reduced motion keeps the camera steady during the falls.

### Seeded runs in Endless Mode

**Try the Volcano route** with `./run.sh --seed 825`. After level 5 the southeast sign shows Volcano on Medium. Step onto the bridge to see its 20% ability chance. That route starts with a single geyser on level 6. The level 10 boss arena opens with three.

**Play the Desert route** with `./run.sh --seed 3595`. Take the southeast Desert path after level 5. Defeat Styracosaurus at level 10, take a reward and hold D to climb the sandstone steps. After Quetzalcoatlus at level 15, the center path lands you in Swamp. Both transitions work with ordinary movement, even without Jump. R on the results screen starts a new seed.

**Try the new moves** with `./run.sh --seed 1988`. Choose card 2 on each of the first three clears. You get Jump after level 1 and Spear Block after level 3. Press Space to jump, then press Space in the air to dive. Press F or right-click to brace against a charge.

### Upgrades in both modes

Each clear except the Story finale gives you **two choices**. Card 1 always offers a buff. Card 2 **always offers an unequipped ability after a boss**. On regular levels, the biome you just cleared sets the chance that card 2 offers an ability. Otherwise you get a second, different buff. Your seed, route and level determine the roll. The mint frame and **New Ability** banner identify the ability card. The blue background and gold diamonds show which card is selected.

| Difficulty | Biomes | Regular ability chance | Buff strength | Riptide knockback |
| --- | --- | --- | --- | --- |
| Easy | Beach, Swamp | 10% | Standard | +20% |
| Medium | Jungle, Volcano | 20% | Strong | +25% |
| Hard | Tundra, Desert, Cloud | 30% | Elite | +30% |

**Riptide** pushes enemies farther on hits, successful parries and charge blocks. It stacks up to +100% knockback for the run. Try it with a charged thrust near the edge of a Cloud gap. For a quick test, run `./run.sh --seed 44` and take the second card after level 1.

Every buff gets stronger on harder routes. For example, Flint edge adds 2, 3 or 4 damage per hit. Each card shows the gain available before hitting the cap. You recover 2 HP after every level plus 8 extra for a boss. A fresh run resets your upgrades. See the [full buff table](PROGRESS.md#buff-values).

![Choosing between a buff and a guaranteed ability after a boss](docs/upgrade.png)

Press **1** or **2** or click to pick a card. Up to three abilities fit on **Space**, **F / right mouse** and **E**. With all three slots filled, choose which one to replace using 1, 2, 3 or a click. Escape backs out to the two cards. Press **Tab** in play to pause and rearrange your abilities. Pick two slots to exchange them, including empty slots. Cooldowns follow the abilities. Press Tab again to resume. The same screen is available through Escape → Abilities.

![Slot bindings for Jump, Spear Block and Parry](docs/abilities.png)

| Ability | What it does |
| --- | --- |
| Dash | Burst along your movement direction or aim. Dodge through a hit to earn a riposte. |
| Deflect | Face a bite, shove or incoming shot and tap your assigned key. The mint arc guards immediately for 0.2 seconds. Aim at an enemy to return shots. Left-click during the flash to riposte. |
| Tripwire | Plant a stake, move away, then activate again to snap the cord across an enemy. Catch a charge to expose armor. |
| Whirlwind | Sweep through a full circle, striking each target once for 32 base damage. |
| Absorb | Tap as a shot approaches or a bird’s shell falls. The heart counts down the 0.5-second window. One catch heals up to 2 HP. The cooldown is 7 seconds, even on a miss. |
| Spear throw | Throw along your aim for 40 base damage. A hit restores melee immediately. On a miss, walk over the marked spear at the shore. While unarmed you can still move, dash, absorb and use the cord. |
| Jump | Leap over ground attacks for about 0.63 seconds. Press the same key again to plunge into the marked 54-unit radius for 48 base damage. Shots and diving flyers can still hit you. Cooldown of 2.4 seconds. |
| Spear Block | Brace for 0.7 seconds against damage from every direction. A charging enemy stops and becomes exposed. Cooldown of 5 seconds. |
| Parry | Face a melee hit on ticks 2–11 to interrupt it. Parry pierces armor and delivers 3× the damage and 2× the knockback of a full thrust. That’s 126 damage before upgrades. |

### Biomes and field guide

Each biome lasts five levels. The following route choices apply to **Endless Mode**. At most boss exits, walk northeast, east or southeast. Hold D to follow the path. Each sign shows the direction, biome and difficulty. The gold outline marks your current choice. Step onto a bridge or Cloud landing pad to see the buff strength and regular ability odds before committing.

Each of the three signs points to a different biome. Unvisited destinations get priority until you clear all six bridge biomes. When only one or two are left, completed biomes fill the open slots. You can back up to change your mind before crossing the bridge or leaving a Cloud launch pad.

The hunt starts on Beach. Forks exclude your current and previous biome. When the available destinations allow it, about 60% of signs lead to Beach, Jungle or Swamp. The remaining 40% lead to Tundra, Volcano or Desert. Route history takes priority over those odds.

Desert is the only way into Cloud. Walk east beyond the arena rim and climb the pyramid itself. You can turn around until the clouds close in. In Endless Mode after the Cloud boss, run onto a marked pad. The hunter automatically leaps down and lands safely on the next island.

![Northeast, east and southeast routes after a boss](docs/branches.png)

| Biome | Ground effect | First boss | Second boss | Regular inhabitants |
| --- | --- | --- | --- | --- |
| Beach | Turquoise pools grant 22% run speed. | Triceratops | Baryonyx | Pterodactyl, Ichthyornis, Reedclaw, Pipecrest |
| Jungle | Mud slows you and grounded enemies by 44%. | Velociraptor pack | Brontosaurus | Dilophosaurus, Compsognathus, Reedclaw, Pterodactyl |
| Tundra | Ice locks ground velocity and direction until you exit. Jump to break the slide. | Ankylosaurus | Yutyrannus | Pachycephalosaurus, Cryolophosaurus, Ramshield, Ichthyornis |
| Volcano | Opaque geysers interrupt the line of sight. | Tyrannosaurus rex | Carnotaurus | Dimetrodon, Guanlong, Ramshield, Compsognathus |
| Swamp | Turquoise pools grant 22% run speed. | Spinosaurus | Stegosaurus | Deinosuchus, Therizinosaurus, Dilophosaurus, Pipecrest |
| Desert | Quicksand pulls ground creatures inward. Walk outward or jump to escape. | Styracosaurus | Styracosaurus | Oviraptor, Protoceratops, Guanlong, Pachycephalosaurus |
| Cloud | Sky gaps cost 5 HP and return you to the last safe footing. Flyers can cross. | Quetzalcoatlus | Quetzalcoatlus | Archaeopteryx, Troodon, Rhamphorhynchus, Guanlong |

**Volcano** rolls a fresh geyser count for every eruption, including the opening burst. Ordinary levels have one or two jets. Boss levels have one, two or three. Each count is equally likely within its group. After four seconds of steam the arena stays clear for a random 1.5 to 4 seconds. The game rolls this cooldown again after every eruption. Orange rings and rising arrows mark the new sites for one second. When the rings fill, the jets erupt. Only active steam blocks sight. A dinosaur can finish an attack or try its last sighting once. It then searches until it sees you again.

![Two sites warning of the next eruption](docs/vents.png)

**Cloud** hunters steer around gaps, check leap landings and brake if a charge would carry them over a rim. A hunter that falls remembers that gap and leaves extra space. You can still use spear knockback to push it over an edge.

![Walking up the Desert pyramid](docs/pyramid.png)

![Quetzalcoatlus above the sky gaps](docs/cloud.png)

From level 6, Utahraptor, Kentrosaurus, Allosaurus and Suchomimus can join their native waves. A defeated boss becomes eligible as a regular enemy five levels later. Only ordinary waves roll for returning bosses. Their shorter health bars and names distinguish them from the fifth-level encounters.

![Tyrannosaurus rex and three active geysers during the Volcano boss entrance](docs/rex.png)

**Escape → Field guide** shows a silhouette and `???` for each undiscovered creature. Encounter one to reveal its illustration, name and tactics. Bosses count when they land or when you skip the entrance. Each tab counts the species you have seen in that roster. An encounter unlocks the same species wherever it appears. Discoveries persist across hunts.

Click a biome tab or select one with the arrow keys and Enter. Escape returns to the pause menu.

![Beach field guide after the first encounter](docs/guide.png)

**Flight.** A gold ring identifies an airborne target. Aim at its body or shadow for a direct jab, thrust, counter or throw. Airborne targets avoid Whirlwind, low hooks and Tripwire. Pterodactyls swoop along marked lanes. Ichthyornis drops a shell at a marked position. Both land to recover after attacking.

### Boss entrances and difficulty

Ground bosses leap in from the northeast. The three raptors arrive one after another. Quetzalcoatlus banks down out of the sky, and T. rex springs from the far volcanic ledge. Each encounter starts with a roar. Press **Enter** to skip the 2.75-second entrance. Reduced motion disables the impact shake and camera push. The run clock starts counting again when the entrance ends.

![T. rex leaping from the far rim of the volcano](docs/rex-leap.png)

For tail attacks, watch the animal pivot. Its head turns away from the striking tip. The red ring marks the club's path. Dodge inward or out beyond its edge.

Enemy health, damage and speed scale with level × log₂(level). At level 20 that adds about 18% health, 14% damage and 8% speed before boss bonuses and rounding. See [tuning and tests](PROGRESS.md) for the exact values.

**Boss tactics.** Dodge the sand bursts and lure Styracosaurus into a wall. Move between Quetzalcoatlus volleys, then sidestep its dive and thrust on recovery. The three Velociraptors take turns pouncing and flanking. The health bar adds up all survivors and the remaining pack grows more aggressive as members fall. Individual bosses change phase at half health. Watch the inside of the Ankylosaurus tail ring, move between Yutyrannus volleys and step clear of all three Carnotaurus eruption circles.

### Controls and combat tips

| Action | Input |
| --- | --- |
| Riposte | Left-click while the spear tip glows after a perfect defense |
| Use an equipped ability | Space for slot 1, F or right mouse for slot 2, E for slot 3 |
| Rearrange slots | Tab, then select two slots |
| Choose an upgrade | 1, 2 or click |
| Skip a story scene or boss arrival | Enter |
| Pause or resume | Escape |
| Navigate menus | Mouse or arrow keys and Enter |
| Start a new hunt in the same mode | R on results or Enter with New hunt selected |

**Deflect** needs the spear in hand. Tap it just before a bite lands or as a shot reaches the arc. You can guard during spear recovery. A successful block resets the cooldown immediately. Sidestep broken charge rails or use Tripwire during a rush to open the armor.

**Tripwire** plants a stake. Move at least 40 units away and activate it again when white marks cross the cord. A short snap recalls the stake. The cord strains at 475 units and breaks at 520. A perfect evade or deflection charges your next snap.

Each of the seven biomes has an original 16-bar arrangement. The boss score changes from 166 to 182 BPM when the fight enters its second phase. The Settings menu has separate master, music and effects levels, mute and reduced motion. Losing window focus pauses gameplay. Resume with Escape or Resume.

## Build

Use a C++20 compiler and C compiler, CMake 3.20 or newer, Git and desktop graphics libraries. On a fresh Mac, `xcode-select --install` provides Apple's Command Line Tools. Install CMake separately, for example with `brew install cmake`. The full Xcode app is optional. Linux needs the native development headers for OpenGL and raylib's GLFW backend. For an X11 build on Debian-family systems these include `libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./build/bin/saltspine --seed 173
```

An installed raylib 6.0 package is preferred. Otherwise CMake fetches the official repository at tag `6.0` with examples disabled. To supply your own checkout offline, append `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/absolute/path/to/raylib` to the configure command. Fonts and boss calls are copied beside the executable or under the app's Resources directory. The running game uses no network services.

For Windows, use a current Visual Studio C++ toolchain with the Windows SDK. Run the following from a developer shell. The CMake output directory also works with multi-configuration generators.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\bin\saltspine.exe --seed 173
```

Use a separate build tree with `-DCMAKE_BUILD_TYPE=Debug` for single-configuration Debug builds. Use `--config Debug` and `-C Debug` for multi-configuration builds.

## Tests and inspection

The simulation and CTest suites build offline without opening a window, initializing audio or fetching raylib.

```sh
cmake -S . -B build-core -DSALTSPINE_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-core --parallel
ctest --test-dir build-core -C Release --output-on-failure
```

- `--seed 6` starts a repeatable run. Clear level 1 and take the second card to try Dash in slot 1. `--story` starts the campaign directly. `--endless` starts an unlocked Endless hunt directly. Until the unlock, direct starts use Story Mode. The seed option works with either mode.
- `--benchmark` freezes the opening beach after one second. Press Enter to play or Escape to return to the title.
- In Debug, F3 draws contact geometry, aim, state ages, seed and frame timing. Run `--gallery` in a scratch directory to export the hunter’s fall, all 12 boss impacts, other fixed PNGs and the icon set. Run `--voyage` or its alias `--replay` to test at least 50 total clears, fresh seeds across deaths and restarts, menu swaps, the field guide and ability replacement. These commands require a display and write fixed filenames.
- The 54 suites cover shell catches, Parry damage and displacement, a complete 35-level Story run using game inputs, the unarmed opening, the saved unlock, tail rotation, defeat timing, encounter tracking, low-health alerts, all three reward tiers, knockback, biome and boss rotation, randomized geyser cooldowns, pursuit through steam, Cloud navigation, three-way route history and weighting, the full and skipped entrances for all 12 bosses, the difficulty curve, an input-only run from Beach through both new bosses, 1,000 Cloud layouts, 1,000 levels of progression, per-creature sight and momentum, fall recovery, airborne attacks, boss rewards, upgrades, save compatibility and sample-accurate playback across different buffer sizes.
- Your best level tracks progress. The results screen lists time and combat counts. The save file still includes the legacy points field for compatibility. SALT4 stores the Endless unlock and reads SALT1–3 saves. SALT3 discoveries, earlier settings and records are preserved. The unlock requires a Story victory. The last title dinosaur is remembered in a separate portrait.txt next to the records when the directory is writable. Debug, benchmarks, tests and offline captures leave records alone. Settings and records live in `~/Library/Application Support/Saltspine/records.txt` on macOS, `%LOCALAPPDATA%\Saltspine\records.txt` on Windows or `$XDG_DATA_HOME/saltspine/records.txt` on Linux with a fallback under `~/.local/share`.

## How a hit works

`src/client.cpp` samples input once per video frame. In the bundled static GLFW build, `src/buttons.hpp` also latches a complete click inside a single event poll. `Wheel::frame` in `src/game.hpp` carries edges across empty frames and hit-stop. The simulation advances at 120 Hz. `Game::tick` in `src/game.cpp` processes intent and movement, enemy decisions and locked movement, swept contacts, trips, spear and projectile hits, incoming defenses and damage, cleanup and progression. Each actor keeps its previous position for rendering.

**Deflect** locks a 150° forward arc on press. On ticks 1–24 the simulation checks each hostile projectile's path relative to the moving hunter out to the same 76-unit radius shown on screen. A return travels from the contact point toward the cursor at 1.35× speed for 28 damage. A target under the cursor gets a short lead based on its motion at contact. The shot flies straight from then on. A successful defense grants a 54-tick riposte. A miss leaves a 60-tick cooldown from activation.

**Absorb** stays open for 60 ticks. It checks incoming shots against a 44-unit ring. Shells dropped by Ichthyornis and Archaeopteryx enter reach at chest height. At impact you can also catch the shell anywhere its splash would hit you. The closest eligible threat consumes the catch. Other attacks remain dangerous. Ordinary projectile damage still requires contact within 24 units. A catch displays the actual healing or “Absorbed” at full health. Reduced motion keeps the arrows still and omits the inward shot trail.

The first **Tripwire** activation calls `Game::trip` to set the anchor. `Game::contacts` uses the closest point on the finite segment in `src/geometry.hpp`, comparing distance with foot radius plus cord radius. A swept segment test preserves recent crossings for six ticks. `Paint::cord` and the next `Game::trip` read the same contact record. A heavy caught mid-rush enters the down state before `Game::incoming` can apply the rush hit. `Game::resetLine` invalidates stale contacts.

Enemy states and melee reservations live in `src/enemies.cpp`. Route transitions live in `src/route.cpp`. The simulation target has no raylib dependency. In `src/endless.cpp`, separate random streams derive terrain, wave composition and upgrade offers from the run seed, branch history and level. Combat decisions consume a separate stream. The renderer bakes seeded coastlines, props and tidal details, caching the current island and one adjacent island. The hunter and animals use joint positions, tapered paths, separate front and rear layers, and distance-driven strides. Effects and audio use separate non-gameplay state.

## Play review

Core move tables and balance values live in `src/balance.hpp`. The graphical replay begins on seed 6, then restarts on fresh seeds using ordinary controls on the tested Apple Silicon build. Scripted runs check progression and combat mechanics. Human difficulty tuning and Windows and Linux testing remain open.

## Optional gameplay video

With FFmpeg on PATH, the optional Unix `showcase` target captures the scripted run at 1280 × 720, 60 fps. It uses the same renderer, a hidden graphics window and an offline mix of the game's synthesized score, effects and boss recordings. It records a run on seed 3595 through Desert and Cloud, including the final defeat and a check for a fresh seed on restart. Run from a fresh capture directory. The game itself does not need FFmpeg.

```sh
cmake --build build --config Release --target showcase --parallel
mkdir build/footage
cd build/footage
../bin/showcase
ffmpeg -i picture.mp4 -f s16le -ar 32000 -ac 1 -i mix.pcm -c:v copy -c:a aac -b:a 128k -movflags +faststart -n Saltspine.mp4
```

## Credits

Original game code, procedural artwork and synthesized sounds were created for Saltspine. The low-health cue in `assets/health.wav` comes from the supplied `health.mp3`, converted to 32 kHz mono. The three boss calls were generated with OpenAI Sound, trimmed, leveled and mixed into mono WAVs in `assets/`. The source recording and its signed companion file are in `tools/sound/`. [raylib](https://github.com/raysan5/raylib/tree/6.0) is distributed under the [zlib license](assets/RAYLIB-LICENSE.txt). See also the [component notices](assets/RAYLIB-COMPONENTS.txt). [Alegreya SC](https://github.com/google/fonts/tree/main/ofl/alegreyasc) and [Barlow](https://github.com/google/fonts/tree/main/ofl/barlow) are bundled under the SIL Open Font License 1.1. See the [Alegreya SC notice](assets/alegreyasc-OFL.txt) and [Barlow notice](assets/barlow-OFL.txt).
