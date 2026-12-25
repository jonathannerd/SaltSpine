# Saltspine 1.15

## The wreck and the counterattack

The opening now lasts 25 seconds. Five shots follow the trade ship through open water, a squall at the wheel, the coral strike, the leap into the dinghy and landfall at dawn. The captain uses the playable hunter’s skin palette, clothing and joint animation in both cutscenes. The dinghy on shore uses the same hull, benches, gunwales and oar as the escape.

Absorb lasts 0.5 seconds. Ichthyornis and Archaeopteryx shells become catchable 44 units above the landing spot. The normal 44-unit catch radius applies during descent and the splash area counts on impact. One catch heals up to 2 HP and cancels only that projectile. The cooldown remains 7 seconds.

Parry now deals 126 base damage and applies twice the knockback of an unarmored full thrust. The calculation includes Flint Edge before tripling damage and Riptide before doubling knockback. Parry still pierces armor.

[At the helm](docs/helm.png) · [Off the wreck](docs/dinghy.png) · [Landfall](docs/landfall.png)

### Files changed in 1.15

| Files | Changes |
| --- | --- |
| `src/opening.cpp`, `src/cinema.hpp`, `src/cinema.cpp`, `src/story.cpp` | Stage the five shots, synchronize the existing sounds and animate the rescue with the same captain. |
| `src/actors.cpp`, `src/paint.hpp`, `src/terrain.cpp` | Share the captain and dinghy drawings across gameplay and both scenes. |
| `src/balance.hpp`, `src/game.hpp`, `src/game.cpp`, `src/enemies.cpp`, `src/effects.cpp`, `src/interface.cpp` | Resolve catches before impacts, remove caught shell warnings, scale Parry from a charged thrust and update ability text. |
| `tests/endless.inc`, `tests/story.inc`, `tests/checks.cpp` | Check airborne and last-moment catches, simultaneous attacks, missed shells, upgraded damage and displacement, scene timing and audio cues. |
| `CMakeLists.txt`, `packaging/Info.plist`, `README.md`, `PROGRESS.md`, `docs/` | Register two new test suites, ship build 16, update the controls and refresh the story captures. |

## The voyage home

Start Run opens a 35-level story. The captain loses his trading ship on a coral reef. Two blue Reedclaws attack as soon as he reaches the first beach. Run east to pick up the spear. The pickup radius is 42 world units. Subsequent spear throws retain the usual 30-unit pickup radius.

Each chapter lasts five levels. Follow the only exit through Beach, Swamp, Jungle, Volcano, Tundra, Desert and Cloud. The Desert exit keeps its climbable pyramid. The seventh boss leads directly into the rescue and victory screen. The opening runs for 25 seconds and the rescue for 14 seconds. Enter skips either scene. The combat clock and enemy AI wait for the scene to finish.

The game saves the Endless unlock when the final defeat animation completes. Selecting Endless Mode starts a fresh armed hunt with the original randomized paths and upgrade rules. Story Mode remains on the title screen. R on the results screen starts a fresh hunt in the same mode and skips the opening. Earlier settings, records and field guide entries carry over. A past high level alone does not unlock Endless Mode.

[Opening](docs/trade-ship.png) · [Reef](docs/shipwreck.png) · [First beach](docs/castaway.png) · [Story bridge](docs/story-bridge.png) · [Tail turn](docs/tail-turn.png) · [Rescue](docs/glider.png) · [Unlocked title](docs/unlocked.png)

### Files changed in 1.14

| Files | Changes |
| --- | --- |
| `src/story.cpp`, `src/cinema.cpp` | Set up the first encounter and animate the trade ship, storm, reef, dinghy, glider and rescue. Both scenes use the existing drawing primitives and sounds. |
| `src/balance.hpp`, `src/game.hpp`, `src/game.cpp`, `src/route.cpp`, `src/endless.cpp` | Track the mode, chapter order, cinematic timing, spear and single crossings. Preserve the original Endless loop. |
| `src/client.hpp`, `src/client.cpp`, `src/main.cpp`, `src/interface.cpp`, `src/terrain.cpp` | Handle title buttons, victory, scene playback, retries, launch flags, story bridges and HUD. Remove seed text from results. |
| `src/save.hpp`, `src/save.cpp` | Add the SALT4 unlock flag and import SALT1–3 saves. |
| `src/enemies.cpp`, `src/actors.cpp`, `src/dinosaurs.cpp`, `src/titans.cpp`, `src/wildlife.cpp`, `src/finale.cpp`, `src/effects.cpp` | Turn the body, feet and tail through windup, sweep and recovery. Use the collision arc for both the 205-degree sweep and 360-degree club attack. Color the two opening Reedclaws blue. |
| `assets/health.wav`, `src/audio.cpp` | Use the supplied 0.4-second clip at 32 kHz mono. Play once on entry into 1–9 HP. Healing to 10 HP or higher rearms the cue. |
| `tests/story.inc`, `tests/checks.cpp`, `tests/endless_pilot.hpp`, `tools/showcase.cpp` | Test the story, opening, tail alignment, old saves and alert behavior. Keep the original capture in Endless Mode. |
| `CMakeLists.txt`, `packaging/Info.plist` | Build version 1.14, bundle build 15, with four additional test suites. |
| `README.md`, `PROGRESS.md`, `docs/` | Update gameplay notes, title capture and the seven linked screenshots. |

### Verification on Apple Silicon for 1.14

All 52 tests passed in Release, Debug and a simulation build with AddressSanitizer and UndefinedBehaviorSanitizer. The pilot finished Story Mode on seed 55 with 12 HP, 34 upgrade choices and seven bosses cleared. The graphical Endless replay cleared 52 levels across four retries. An isolated save profile retained the unlock after reload. The game loaded all 12,800 mono samples from the converted health clip exactly.

No placeholder assets were added. The macOS build is locally signed. Distribution signing, notarization, rights clearance for the supplied audio and testing on other platforms remain release tasks.

## Routes and rewards

Each bridge and Cloud landing pad shows its direction, destination and difficulty. Step onto one to check the buff strength and the chance of an ability on regular clears. Back up to change routes. The current boss is named during combat.

Run `./run.sh --seed 825` and take the southeast bridge after level 5 to enter Volcano on Medium. The first geyser on level 6 clears for 365 ticks (3.04 seconds). A one-second warning marks two new eruption sites. The level 10 boss fight opens with three geysers.

Run `./run.sh --seed 3595` for all three difficulty options after Beach. Take the southeast path into Desert. Walk east up the pyramid to Cloud after level 10 and take the middle launch pad to Swamp after level 15. Both transitions work with just the spear.

[Bridge choices](docs/branches.png) · [Bridge rewards](docs/route-rewards.png) · [Riptide](docs/upgrade.png) · [Pause](docs/pause.png) · [Settings](docs/settings.png) · [Geyser warning](docs/vents.png) · [Three-vent boss fight](docs/rex.png) · [T. rex leap](docs/rex-leap.png) · [Desert](docs/desert.png) · [The pyramid](docs/pyramid.png) · [Cloud](docs/cloud.png) · [The descent](docs/descent.png) · [Upward grip](docs/north.png) · [Sliding](docs/sliding.png)

## Buff values

| Upgrade | Easy · Beach, Swamp | Medium · Jungle, Volcano | Hard · Tundra, Desert, Cloud | Limit |
| --- | --- | --- | --- | --- |
| Spring water | 10 HP | 13 HP | 16 HP | Missing HP |
| Flint edge | +2 damage | +3 damage | +4 damage | +24 |
| Amber heart | +3 max HP, heal 5 | +4 max HP, heal 7 | +5 max HP, heal 9 | Healing stops at new maximum |
| Swift current | +5% speed | +7% speed | +9% speed | +25% |
| Long haft | +8 reach | +10 reach | +12 reach | +48 |
| Coral plate | +6 shield | +8 shield | +10 shield | Lasts until spent |
| Fresh spring | +1 HP per clear | +2 HP per clear | +3 HP per clear | +4 per clear |
| Riptide | +20% knockback | +25% knockback | +30% knockback | +100% |

The biome just cleared sets the size of each upgrade. Bonuses add together and stay with the player across biomes. The final stack stops at the cap and the card prints the remaining gain. Capped upgrades leave the pool. Riptide preserves armor resistance and existing attack damage. It applies to regular attacks, spins, throws, dives, trips, reflected hits, parries and charge blocks.

## Current tuning

| System | Values and design choices |
| --- | --- |
| Volcano | Each eruption rolls one or two jets on ordinary levels or one to three on boss levels. Each allowed count is equally likely. At 120 Hz the cycle has 480 ticks of steam, a new random delay of 180–480 ticks (1.5–4 seconds) and 120 warning ticks. The delay uses a separate seeded roll for each cycle. The new plume rises in half the previous time. The radius stays at 60–71 units. Pausing freezes the cycle. |
| Steam pursuit | Enemies head out of active vents at 1.15 times walking speed. They can make one attack at a last sighting, counting an existing attack. They search until sight returns. |
| Cloud pursuit | Walking enemies steer around gaps with a 12-unit margin, increased to 21 units around the last gap they fell into. Charges check ahead and leaps check the last five ticks of travel. Knockback can still cause a fall. |
| Bridges | Route frequency stays independent of rewards. About 60% of signs lead to Beach, Jungle or Swamp and 40% to Volcano, Tundra or Desert when enough options are available. Unique choices and unplayed biomes have priority. The visit list resets after all six bridge destinations have been cleared. Cloud follows Desert automatically. |
| Quicksand | Radial pull of up to 86 world units per second versus a base run speed of 300. Applies to grounded hunters and ground dinosaurs. Jumping clears the pull. |
| Sky gaps | The actor's center crossing the rim triggers 5 HP of damage. Survivors fall for 0.30 seconds and return to the most recent grounded point at least 9 units clear of all gaps. They get 0.60 seconds of fall protection. The hunter also gets hit protection on landing. |
| Flyers | They steer away from gaps, may dive across them and keep flying to a bank if their dive ends above a gap. Perching over a gap is disabled. |
| Transitions | Desert always leads to Cloud. After Cloud, select a destination by running east on one of three pads. Takeoff is automatic, with a 44-tick landing on the next island. Neither passage requires an ability. |
| Combat | Jump dive radius is 54 units, down from 84. Damage stays at 48. Ice preserves ground velocity until the center leaves the patch or the actor goes airborne. Steam blocks individual sight lines. New patrols search until they see the player. |
| Scaling | Let n be the current level, bounded to 1–1001, and g = n × log₂(n). Health scales by 1 + 0.0021g, damage by 1 + 0.00165g and speed by 1 + min(0.60, 0.00096g). Boss multipliers remain 1.32 for HP, 1.25 for damage and 1.18 for speed. |
| Boss arrival | At 120 Hz the entrance lasts 330 ticks. The pack lands on ticks 94, 107 and 120. Other bosses reach their positions on tick 109. The call begins on tick 130. Press Enter to skip. The camera shakes briefly on a ground impact and during the call. Reduced motion suppresses both. |
| Pyramid | Sand connects the eastern rim to the first step at x = 598. Climb 32 steps of 16 units across and 13 units up. The upper courses continue beyond the camera. The transition to Cloud occurs at x = 1110. |
| Waves | From level 6, the first wave of a new biome includes its featured hunter. Other waves have a 44% hunter roll. Five levels after a boss is beaten, ordinary waves have a 30% chance to include an eligible returning boss. Solitary veterans have 38% of their base health and paired raptors have 78%, before level scaling. |
| Rewards | Two cards, with one guaranteed buff. The second offers an ability 10% of the time on Easy, 20% on Medium and 30% on Hard. Boss clears still guarantee an ability. Three slots can be rearranged. |
| Music | Beach 104 BPM, Jungle 121, Tundra 81, Volcano 134, Swamp 94, Desert 112 and Cloud 99. Boss music goes from 166 to 182 BPM in the second phase. The arrangements run for 16 bars per cycle at 32 kHz. |
| Assets | The game draws its artwork and synthesizes the score. Three original OpenAI Sound calls play at species-specific pitches. A synthesized growl covers a missing clip. No placeholder assets. Bundled fonts and dependency notices remain in assets. |

## Files changed in 1.11

| Files | Changes |
| --- | --- |
| `src/balance.hpp`, `src/game.hpp`, `src/endless.cpp` | Set biome tiers, ability odds, upgrade values and caps. Track the cooldown for each eruption. Preserve route weighting. |
| `src/game.cpp` | Apply movement and knockback bonuses, including special attacks and defenses. |
| `src/route.cpp`, `src/terrain.cpp` | Reset cooldown state on entry. Animate the warning from the rolled start time. |
| `src/interface.cpp` | Simplify signs, remove upcoming boss hints, display reward values and draw the Riptide icon. |
| `src/client.cpp`, `tools/showcase.cpp` | Use verified replay seeds for the new reward rolls. |
| `tests/checks.cpp`, `tests/endless.inc`, `tests/navigation.inc`, `tests/highlands.inc` | Cover reward tiers, stacking, actual enemy displacement, repeated geyser timings, branches and playthroughs. |
| `CMakeLists.txt`, `packaging/Info.plist` | Register two new suites and set release 1.11, bundle build 12. |
| `README.md`, `PROGRESS.md`, `docs/` | Update examples, tuning and captures of bridges, rewards, pause, pyramid, descent and Volcano. |

No external assets or placeholders were added. The new Riptide icon is drawn in code.

## Version 1.11 verification on Apple Silicon

- All 45 CTest suites passed in Release, Debug and a simulation build with AddressSanitizer and UndefinedBehaviorSanitizer.
- Over 10,000 regular clears per biome at the same level and seeds, the ability rates were 10.24% on Easy, 19.84% on Medium and 29.46% on Hard. An ability appeared on all 100,000 tested boss clears.
- The test drove 6,000 ordinary and 6,000 boss eruption cycles. All 301 cooldown lengths appeared in each group. Mean clear times were 2.754 and 2.767 seconds. Tests also checked the full one-second warning, pausing, independent rolls, site spacing and eruption counts.
- The graphical replay cleared 53 levels across four losses with fresh retry seeds. Across 2,048 input-driven runs, the pilot reached level 13.75 on average. One reached the test cutoff of level 80 and the rest ended in defeat. No pilot stalled.
- The macOS app uses local ad hoc signing. Human balance testing, Steam distribution, notarization and Windows and Linux runtime testing remain open.
