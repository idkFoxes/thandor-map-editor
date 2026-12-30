# Thandor Map Editor

Update:
Released AppImage and new Windows version, see releases!


A Vulkan map editor for Thandor, with stock and custom maps, an asset browser, terrain tools, unit and building inspection, and Simulation Lab experiments for KI.DAT-driven AI.

**Ingame AI validation:** Recorded testing against native open-thandor passed **all 55 maps, four seeds per map, through tick 75,000**—**62.5 simulated minutes per run**. The matrix covers **220 cases** and checks 12 audited state channels at every tick.

These screenshots show **0.9.781**, captured again on November 9, 2026. Most are cropped to the feature being described; the first image shows the complete editor.

![Thandor in editor visuals](docs/screenshots/attack_test.png)

## Build from source

Use CMake 3.24 or newer, Python 3, Git, a C++20 toolchain, Vulkan development files, and `glslc`. The default CMake configuration fetches GLFW and Dear ImGui. Test15 is bundled and builds with GCC on Linux x86-64 and MinGW-w64 on Windows x64.

On Linux, install the GLFW development prerequisites for X11 and Wayland, then run:

```sh
THANDOR_BUILD_TESTS=0 ./build_linux.sh
```

On Windows, run these commands from a 64-bit MinGW-w64 environment with GCC, Ninja, and Vulkan development tools on your path:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DTHANDOR_EDITOR_JANDRENATOR=ON -DTHANDOR_EDITOR_BUILD_TESTS=OFF
cmake --build build --parallel
```

To cross-build and package the Windows editor from Linux, run `./build_windows_from_linux.sh`. Keep the generated `shaders/` and `assets/` beside the executable. The editor uses the original game assets from your Thandor installation.

## Editor overview

The stock map selector opens at the current map and shows its in-game title beside the asset name. Use **Settings → Language** to switch between English and German. The choice is saved in the editor preferences, and map titles and scenario labels use the corresponding text from the game PCK files.

![Complete editor workspace on Springquell](docs/screenshots/main-view.png)

## Custom maps and map identity

Browse saved `.thmap` projects and loose `.lev` maps. The editor scans `maps/` beside the executable or AppImage, including subfolders, as well as the game’s map folders. Use **Refresh file list** for files added while the editor is open. Loose `.lev` maps need their referenced terrain and assets.

New `.thmap` projects are ZIP archives with a `map.ini` at the root. You can replace the 256 × 256 true-color TGA tiles under `textures/terrain/` in a ZIP tool. Preserve the alpha channel at tile edges and leave `map.ini` in place. The editor still opens legacy PCK-based projects.

This capture focuses on the load dialog. Riverwatch and Volcanic crossing are demonstration projects based on Springquell and Lavam.

![Load dialog listing two demonstration thmap projects](docs/screenshots/custom_maps.png)

In **Map settings**, set the internal map name, display name and author. The project keeps the display name and author for the native game's Custom maps browser.

![Map name, display name and author fields for the Riverwatch demonstration project](docs/screenshots/map_metadata.png)

In **Players**, choose the active factions and **Human player slot**, which sets the default faction offered to the player. Custom games assign the other active factions to AI; the player can change the selected faction before starting.

## Terrain generation

Generate hills, mountains, lakes, rivers, depressions, plateaus and plains on new or loaded maps. Work on the whole map or select an area with a lasso or rectangle. Options protect buildings, player starts and existing water.

The **Terrain** tab has independent overlay checkboxes. **Building Resource Fields** shows Xenite and Tritium extractor sites. **Building Placement** checks the terrain beneath the selected ordinary building or the default building footprint. When several terrain checks are enabled, each cell shows them in strips in the order listed.

**Base and Factory Access Routes** shows clear corridors for ground units. It treats parked units and retractable barriers as clearable. Cyan routes link faction bases and share corridors where possible. A faction starts at its pioneer until it has a headquarters. Routes leave from a clear building edge. If no edge connects, a ring marks the nearest reachable start within headquarters sight range. When those starts cannot connect, the overlay tries the factions’ factory exits. Amber routes follow the factory’s authored spawn and exit points and continue forward through the clear area outside the door before turning to join the network. The inspector reports factory starts and pairs or exits with no ground connection.

**Faction Resource Routes** traces ground routes from each faction to every reachable Xenite and Tritium deposit. Adjacent terrain cells of the same resource type form one deposit. Use **Faction filter** to inspect one faction. Grey markers show deposits beyond the selected faction’s reach. Enable both route checkboxes to see the base, factory and resource routes together. **Alternate routes** shows dashed detours. For base routes, the planner tries closing a narrow crossing on the primary route and can show a much longer backup. Enable **Alternate routes** by itself to see detours for both route types.

Routes favor flatter ground and the middle of drivable corridors. Corners use Bézier curves where terrain and obstacle clearance permit them. **Mark route cells** shows the actual grid cells beneath the curved display.

**Wall rows**, **Turret sites**, and **Rally points** can be shown separately or alongside routes. Gold rows show standard walls across a route between steep ground or water. Red triangles show turret positions with a clear ground approach beside the route. Cyan diamonds show rally areas with room for vehicles. Turret and rally sites require overlapping routes from factions that start out hostile and favor sheltered ground or the approach to a crossing. Site analysis uses the enabled route types and includes detours when **Alternate routes** is on. With the route layers off, it checks both primary route types and displays the selected site markers.

**Radar sites** ranks reachable, buildable positions by the new ground the stock radar can reveal after terrain occlusion. It considers approaches to walls and ground at or beside turret sites. Where radar and turret markers share a footprint, either structure can use the site. **Pioneer staging sites** marks reachable ground beside suggested turrets and outside their footprints. **Alternate base sites** checks headquarters sites at least 10 world units from existing bases, with room for a nearby factory pad. It shows only complete sets with one site per ground faction and comparable Pioneer travel distances. The **Faction filter** applies to these three planning overlays.

Under **Fog of war preview**, **Tint visible terrain by faction** colours ground that is currently in sight and dims it to the brightness of discovered terrain. Overlapping faction colours blend together. The tint can be used with fog shading off.

### Mountain preview and settings

Choose a terrain type and pattern, then adjust relief, feature size, border blending and the seed. The preview below shows generated mountains and reserved building areas alongside the controls that produced them.

![Mountain preview beside the terrain generation controls](docs/screenshots/terrain_generation_preview.png)

Apply the preview to keep it, reroll for another result, or discard it. Applied terrain generation can be undone with **Ctrl+Z**.

### Drawn river routes

Use a direction or draw a river route. Tune channel width, depth and crossings. **Drivable river** checks ground traversal before applying; this example uses a drawn route and shallow water.

![River preview with its drawn route and channel settings](docs/screenshots/terrain_generation_river.png)

## Simulation Lab

Run independent simulations on the same map, experiment with original KI.DAT parameter values, and inspect the selected run in the 3D viewport. These examples use Lucas03.

### Experiment setup and parameter sweeps

Set concurrent games, thread limit, tick interval, simulated duration and seed. Keep the same seed across runs to compare parameter variants. **Draw stock host seed** draws a session seed using the stock host's RNG step.

The sweep shown here varies **Xenite mine: build priority** across 2,048, 5,120 and 8,192. The preview lists the exact values before the experiment starts.

| Experiment settings | Parameter sweep and value preview |
| --- | --- |
| ![Lab controls for three games, five simulated minutes and a shared base seed](docs/screenshots/simulation_lab_setup.png) | ![Named KI parameter with minimum, maximum and the three preview values](docs/screenshots/simulation_lab_weights.png) |

### Original KI profiles

The editor creates `ki.dat.ini` on first startup. Saving an edited value creates `ki.dat_custom.ini`; choose the default or custom profile for the next experiment. Running experiments retain their starting values. Named parameters show their original integer values and decoded units where known.

![Original KI profile selector and named building-clearance parameter with its decoded distance](docs/screenshots/ki_profiles.png)

### Inspect a run's world

Select a run to inspect its units, buildings and AI activity. This viewport crop shows the third parameter variant at tick 2,400, with the run selector kept in view.

![Selected third simulation run on Lucas03 at tick 2400](docs/screenshots/simulation_lab_comparison.png)

### Completed results

The results below come from a completed three-run experiment at tick **6,000**, or **five simulated minutes**. The table shows each KI value, tick and build count; the selected run summary includes research results. This short UI demonstration is separate from the recorded 75,000-tick validation matrix linked above.

![Completed experiment progress, three-run table and selected run build and research summary](docs/screenshots/simulation_lab_results.png)

## Buildings and units

Browse faction assets and select placed buildings or units to inspect their identity, faction, position, orientation and gameplay properties. This close view pairs a Headquarters on `hansolo/s10_flug` with its object inspector.

![Headquarters close-up and its selected-object inspector](docs/screenshots/building_and_unit_info.png)

## Fog of war

Inspect a faction's visibility during simulation. This viewport crop shows Lucas03 at tick 1,800, with the visible base and the surrounding fog boundary.

![Faction visibility around the Lucas03 base at tick 1800](docs/screenshots/fog_of_war_viewing.png)

## Resource validation

Open **Map settings → Map validation**. The validator checks resource-field objects whose terrain cell lacks the matching Xenite or Tritium support flag. **Show resource support** displays the selected resource overlay. This Asgard capture shows 21 checked deposits with no mismatches.

**Validate current map** checks the open map, including unsaved edits. **Scan all maps** checks stock PCK maps and saved `.thmap` and loose `.lev` files found in the editor's map folders. The results list opens on **All errors** and shows only the checks with errors for each map. Choose **Faction slot warnings** to review valid legacy configurations such as a default player on the last active faction. OpenThandor's Custom Maps menu assigns AI to all active factions except the selected player. Ground-factory checks use the model's production lane and the space in front of the exit.

Click a resource row or factory error to open the map and select the placement. A faction finding opens the corresponding control in **Players**. The editor prompts before switching away from a map with unsaved changes.

![Resource validation panel reporting 21 checked deposits and no mismatches](docs/screenshots/map_validation.png)

## Lighting and shadows

Map settings include lighting colors and direction, a lighting-cycle preview, terrain and resource animation seeds, and object shadows. This crop focuses on those controls for Hargonatoll.

![Map lighting colors and direction, animation seeds and enabled object shadows](docs/screenshots/map_settings.png)

Interface scale, logging and FPS display are available from **Settings**.

## Jandrenator AI in Simulation Lab

Select **Jandrenator AI (Test15)** in Simulation Lab to use the alternative AI. Both modes share the experiment duration, run count, worker limit, tick interval and seed controls. Use **Start experiment**, **Pause**, **Resume** and **Clear** to control playback. Select a run in **Simulation runs** at the top left of the map viewport to switch between live runs. Jandrenator also has its own difficulty and AI settings.

A Jandrenator run finishes when the game reports a match end, the experiment reaches its duration, or gameplay stays idle for the configured limit. The next queued run takes the freed worker slot. Under **Experiment settings**, **Idle limit (minutes)** defaults to five simulated minutes. Set it to zero to run without an idle limit.

The normal editor build includes the Test15 engine on Linux x86-64 with GCC and Windows x64 with MinGW-w64. CMake compiles the [bundled engine source](third_party/open-thandor/) into the editor executable. Use `-DTHANDOR_EDITOR_JANDRENATOR=OFF` for a stock-only build. Simulations use the original Thandor PCKs. Run settings live in `advanced_ai_jandrenator.ini` beside the editor or AppImage. Each run reads its own settings snapshot. Results are under `exclude/jandrenator-runs/` beside the editor or AppImage.

| Control | Effect |
|---|---|
| Jandrenator difficulty | Test15's `stufe` from 0 to 7. Tier 0 uses original AI rules with the chosen switches. Tier 1 adds grace, aircraft, coils and research. Tiers 2–7 add stronger defenses, with more production, extraction and armor at higher tiers. |
| Opponent strength | The original mission slider at 80–120%. This is the base extraction scale. Tiers 2–7 also apply their own multiplier. |
| Grace period | `-1` follows the tier, `0` disables grace, or set up to 600 minutes. Defense stays active and hostile action can end grace early. |
| Original AI repairs | Fixes stalled attacks and pioneers, blocked purchases, and other original AI behavior. |
| Log AI decisions | Includes the native decision trace in each run's `runner.log`. |
| Spectate | Lets AI control every faction. Otherwise the map's default human faction is idle and grace can apply against it. |
| Vehicles make way | Lets idle friendly vehicles move aside when blocked. |
| Group movement formations | Gives a group separate destinations and places lighter vehicles forward. |
| Record player commands | Enables native recording and periodic player-state samples. Headless runs have no manual player input. |
| Stagger attacks in waves | Sends attack groups in up to five waves from tier 2. |
| Closer player building placement | Enables Test15's 75% player building clearance. Headless runs issue no manual building orders. |

Both modes use the editor’s 3D viewport. The native feed includes model poses, animated textures, projectiles, effects, dynamic lights and faction fog, along with army health and faction technology. The 100% opponent setting uses the same neutral extraction scale as OpenThandor’s Jandrenator mode. Stock mode also provides KI.DAT sweeps.

## Local validation

Keep local validation builds, logs and captures under the Git-ignored `exclude/` directory.

## Bug reports

Join the [Thandor community](https://thandor.cc/) and post in the [Discord bug-report channel](https://discord.com/channels/263613631348867072/1534527583503257692).

## License GPL 3
Map editor is released under [GPL-3 license](LICENSE)