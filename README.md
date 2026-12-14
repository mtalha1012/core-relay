# Core Relay

CS-250 Data Structures and Algorithms

Group: Muhammad Talha (541541), Usama Gulzar (540071)

Simulation code is in `include/relay_core.hpp` and `src/relay_core.cpp` (no raylib inside). `src/main.cpp` is the raylib interface. `tests/checks.cpp` is a console check for tasks 1 to 6.

On Windows just use the batch files: `compile.bat` (optionally `compile.bat C:/path/to/raylib-5.5`), then `run.bat` for the game or `run.bat checks` for the console checks.

Manual commands:

```sh
cmake -S . -B build
cmake --build build --config Debug
.\build\Debug\core_relay.exe      # game (build/core_relay on linux or mac)
.\build\Debug\relay_checks.exe    # console traces and checks
```

If raylib is not found, CMake downloads 5.5 by itself. To use a local copy add `-DRELAY_RAYLIB_SOURCE_DIR="C:/path/to/raylib"`. Console checks only: add `-DRELAY_BUILD_WINDOW=OFF`.

### Controls

- Click a robot (or use the Engineer/Scout/Runner buttons) to select it.
- Left click a tile to append a BFS route. Right click does the same for a tile that holds a robot.
- Wait adds one idle tick, Undo Last removes the last command, Clear Plan empties the selected robot only, Clear All empties all three. Editing after a pause or a finished run goes back to planning first.
- Run / Pause / Step / Reset. Plans can be edited before a run and after Reset.
- Fixed Map loads the training level. Type a seed and press Generate (or Enter).
- Training plan, Broken plan (no engineer waits) and Generated win plan buttons fill the plans for demos.
- Blocked destinations get a red border and the reason shows in Recent events.

Font: Roboto (Apache 2.0), ascii subset embedded in `src/font_data.h`.

Sprites: all pictures are in `assets/` (engineer, scout, runner, floor, wall, plate, switch, gate open and closed, core, cart and frozen cart, exit, parking) and are embedded in `src/sprite_data.h`, so the exe needs no extra files. The board sprites are drawn by `python tools/make_tile_sprites.py`. After changing any picture run `python tools/embed_sprites.py` to rebuild the header.

The game starts in full screen. F11 or the Full screen button switches, Esc leaves it. The window is also resizable.
