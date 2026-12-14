# FunyunOS: a platformer launcher for Onion OS / RedOnion

A game launcher for the Miyoo Mini family where you choose games by playing a 2D platformer instead of scrolling a menu. Onion still runs the games; this only replaces how you get to one.

## About me
- New to terminal, git and code. Explain each step plainly, tell me exactly what to type or click, and say what it does before I do it.
- I want to learn as we go, but keep explanations brief unless I ask for more.
- Be direct. Disagree with me when you think I'm wrong.
- Hardware: Miyoo Mini Plus (MM+) running stock **Onion OS** (check exact version from the SD card: `.tmp_update/onionVersion/version.txt`). Mac: 2017 Intel MacBook Pro.

## Design (agreed)
- **Overworld hub** → one **world per console** (~8 consoles, ~1,000 games, ~125 per world).
- **Recents** live in the overworld, next to where you start.
- **Warp pipes** inside each world jump to letter ranges (A–F, G–L, …).
- **Subfolders** (e.g. TinyBest sets) are doors/caves inside a world.
- **Search** drops you in front of the chosen game.
- **Box art** appears in the level so games are recognizable while running. Needs tuning to stay fun.
- **Default character:** a generic body whose head is the current world's console (simple shapes, no logos). Replaceable by user-supplied **character packs**.
- **Movement feels fast,** modeled on Sonic: speed builds up while you hold a direction, top speed is high, and letting go eases you to a stop in front of the nearest game.
- **Rule:** reaching any game must never be slower than the normal menu. Measure it: time from the start of a world to any of its games, compared with the stock menu, on the fake library. If a feature makes it slower, it's wrong.

## Constraints
- **No third-party IP in the repo.** No Nintendo/Sega/etc. sprites, logos or names in assets. Character packs are user-supplied only.
- **License:** Onion and RedOnion are GPL-3.0. If we copy or adapt their code, this project must be GPL-3.0. Decide this before copying anything; default to GPL-3.0.
- **Screen:** 640×480. **Memory:** small (128 MB total on the device); keep assets small and load box art lazily.
- **Controls:** D-pad, A, B, X, Y, L1/L2, R1/R2, Select, Start, Menu. Onion reserves **Menu** (keymon). Map: run/jump on D-pad/A, B = back, etc.; finalize with me.
- **Search input:** no keyboard on the device. Needs an on-screen keyboard or letter-wheel. Look at how Onion/Open MainUI do search first.
- Must work on **both Onion and RedOnion**, as a separate app, not a fork.

## Tech approach
- Write the game **once in C + SDL** (check which SDL version Onion's own apps use and match it).
- Compile the same code to **WebAssembly with Emscripten** for a browser prototype I can play on my Mac with the keyboard. No separate rewrite for the device.
- Onion's own apps use **SDL 1.2** (`SDL/SDL.h`, SDL_image, SDL_ttf). Emscripten's SDL 1.2 support for images and fonts is partial, so keep drawing and input behind a thin layer of our own.
- **Browser build on the Mac:** Emscripten 7.0.5 lives in `tools/emsdk/` (ignored by git). Load it with `source tools/emsdk/emsdk_env.sh`. emsdk needs Python 3.10+, and the Mac's own Python is 3.9, so set `EMSDK_PYTHON` to the uv-managed Python 3.12 (`~/.local/bin/uv python find 3.12`) when running `./emsdk install` or `./emsdk update`. A test SDL 1.2 program (`emcc hello.c -o hello.html`) built and ran in the browser. Serve builds over http (e.g. `python3 -m http.server`), since browsers won't load .wasm from a file.
- **Device build:** use the same Docker image Onion's Makefile uses, `aemiii91/miyoomini-toolchain:latest`, but run it in **GitHub Actions**, not on the Mac. Current Docker Desktop doesn't support macOS 13, which this Mac runs. Each push builds the Miyoo app folder as a downloadable artifact.
- Ship as an Onion app folder under `App/` on the SD card.

## Code layout
- `src/platform.h`, `src/platform_sdl.c`: the only code that touches SDL. Drawing, text, images (with box-art shrinking), input, main loop. Browser and device differences are `#ifdef __EMSCRIPTEN__` here.
- `src/library.c`: reads `Emu/*/config.json` and scans ROM folders, subfolders and `miyoogamelist.xml` names. Display names drop the extension and trailing `(...)`/`[...]` tags.
- `src/level.c`: builds and draws a level. Three kinds: the hub (welcome sign, a glowing winged search magnifier you jump into, the 5 recent games on rising ledges, then a door per console with the console sitting on top), a console's world (lobby with a pipe back to the hub, the magnifier, a pipe per letter section and a wooden door per subfolder, then the sections), and a cave (one subfolder, same layout). Pipes are platforms: jump on, press Down. Levels with 24 games or fewer skip letter sections. Going into something plays a short animation first (`exit_t`).
- `src/player.c`: running, boost, jumping, double jump, one-way platforms (Down drops through), glide-to-stop on the floor you're on, pipe warps, the drop-in after search, shadow, dust puffs, speed trail, camera. `src/tuning.h` holds every feel number.
- `src/style.h`, `src/style.c`: the look in one place. One dark outline colour, flat colours with a light top strip, a dark plum UI panel, wood for signs. Panels, plates, button icons and the bottom hint bar.
- `src/font.c`: FunyunOS's own pixel font (5x7 with descenders), drawn at 2x, 3x or 4x with an outline. No font file is needed on the device.
- `src/search.c`: the search screen. QWERTY on-screen keyboard for the D-pad, or typing in the browser. Matches anywhere in a name, best first (name starts with it, then a word starts with it, then anywhere), across all consoles.
- `src/character.c`: the character (orange pear-shaped body, scarf, mitts, and a generic portrait-handheld head with eyes and blush on the screen; it flips on a double jump), console icons, and world colours per console folder name.
- `src/launch.c`: builds the `cmd_to_run.sh` line and the recents entry. The device version writes them; untested on the device.
- `src/main.c`: ties it together. Keeps a stack of levels (hub, world, cave), opens search, runs the timer (from opening until a game is picked, then "You chose a game in X seconds!" flashes for about 2 s), shows a pretend launch note in the browser and logs the command, and on the device saves the last game to `App/FunyunOS/state.txt` so it comes back in front of it. Exits with 0 only when it wrote `cmd_to_run.sh`.
- `web/shell.html`: the browser page, with on-screen Miyoo-style buttons for phones.
- Browser test hook: `Module.ccall('funyun_test_frames', null, ['number','number'], [frames, heldMask])` runs frames at exactly 60/s with buttons held (bit n = `Button` n in platform.h) and prints `TEST depth=... level=... x=... focus=...` to the console. `Module.ccall('funyun_test_search', null, ['string'], ['knight'])` types into an open search screen. The on-screen buttons send keys that never type text (Insert = A, Delete = B, Home = X, End = Y, Page Up/Down = L1/R1, F1/F2 = L2/R2, F3 = Select). Use it instead of real key presses: the hidden browser pane throttles frames.

## Controls (tentative, not signed off)
D-pad left/right run, A jump (again in the air for a double jump), Up or X play or go in, Down on a pipe goes through it (Down on a ledge drops through), L1/R1 previous/next section, B back to the lobby and then back outside, L2/R2 previous/next console's world, Select search. In search: D-pad and A type, B deletes (or closes when empty), L1/R1 pick a result, Start goes there. Keyboard in the browser: arrows, Space (A), Z (B), X, Q/W (L1/R1), 1/2 (L2/R2), S (Select), Enter (Start), Esc closes search.

## Publishing the browser build
`make web`, then publish `build/web/index.html`, `index.js` and `index.wasm` as the FunyunOS artifact (slug `5ae04ae9-ac32-4d80-a589-14c1c9a5d2f4`). The artifact host doesn't serve `.data` files, so the fake SD card is embedded in the wasm (`--embed-file`), and `-sMINIFY_HTML=0` stops Emscripten writing `<!doctypehtml>`, which the host rejects.

## How Onion works (verified in source, Dec 2026)
Repos: `OnionUI/Onion` (main), `Amiga500/Onion` (RedOnion). Main loop: `static/build/.tmp_update/runtime.sh`.
- **Launching a game:** write the command to `/mnt/SDCARD/.tmp_update/cmd_to_run.sh` and exit. `runtime.sh` runs it. Reference implementation: `static/packages/App/Random Game/App/RandomGamePicker/random.sh` and `src/randomGamePicker/`.
- **Per-console config:** `Emu/<SYSTEM>/config.json` gives `label`, `launch` (launch.sh), `rompath` (e.g. `Roms/GBA`), `imgpath` (e.g. `Roms/GBA/Imgs`), `extlist` (valid ROM extensions). Command format: `LD_PRELOAD=/mnt/SDCARD/miyoo/lib/libpadsp.so "<emu>/launch.sh" "<rompath>"` (confirm against current source).
- **Recents:** `Roms/recentlist.json` (or `recentlist-hidden.json` when recents are hidden). random.sh shows how to add an entry; do the same when launching.
- **Returning to the launcher after quitting a game:** Onion only does this for **AdvanceMENU**: `/tmp/run_advmenu` + `/tmp/quick_switch`, see `check_main_ui` in runtime.sh, `bin/adv/run_advmenu.sh`, `bin/adv/advexec.sh`. Not yet solved for us. Options:
  1. A small, generic hook PR to Onion and RedOnion ("run this custom frontend instead of MainUI").
  2. **Preferred workaround, no Onion files changed:** Onion runs every `.tmp_update/startup/*.sh` at boot. A startup script bind-mounts our launcher script over `bin/adv/run_advmenu.sh` (Onion already bind-mounts MainUI the same way). Our launcher then gets the AdvanceMENU return path: launch a game the way `advexec.sh` does (write `cmd_to_run.sh`, `touch /tmp/quick_switch`, exit), and the end of our run script touches `/tmp/run_advmenu` if `/tmp/quick_switch` exists. Setting the startup app to AdvanceMENU boots into FunyunOS. The cost: AdvanceMENU itself can't be used at the same time. Test on the device.
  3. Fallback: a background process that kills MainUI when it starts and relaunches us. Causes a flash of the stock menu.
- **How the return path works today:** `advexec.sh` writes `cmd_to_run.sh` and touches `/tmp/quick_switch`; `run_advmenu.sh` then touches `/tmp/run_advmenu`; after the game, `check_main_ui` sees `/tmp/run_advmenu` and runs `run_advmenu.sh` instead of MainUI. `launch_game` deletes `/tmp/quick_switch` before running the game, so the game ends without it and `cmd_to_run.sh` gets removed.
- **Startup app** option (`config/startup/app`) can boot into AdvanceMENU; we may want an equivalent.
- **RedOnion** replaces Miyoo's closed MainUI with Open MainUI, vendored at `third-party/open-mainui` (catalog code in `src/catalog/`, search in `src/app/search.c`). Use it as the reference for how games, folders, box art, `miyoogamelist.xml` names and search are handled.
- **RedOnion differs:** its `runtime.sh` has changed a lot from Onion's, and it adds Kids Mode, a second hard-coded menu replacement (`kids_mode_armed` in `check_main_ui`). Two special cases make a good argument for a generic "custom frontend" setting in RedOnion. Upstream Onion's last commit was Jan 2026, so a PR there may not be merged.
- **Box art:** `<imgpath>/<ROM file name without extension>.png`. The folder is flat: games in subfolders still use `Roms/<SYS>/Imgs/<name>.png`.
- **Game list cache:** MainUI keeps a SQLite cache per console at `Roms/<SYS>/<SYS>_cache6.db`. We could read it for a fast start, but it may be missing or stale, so build our own cache from the folders and only rebuild when they change.

## Plan
1. **Read my library.** Until I bring the SD card, use the fake card: `python3 tools/make_fake_sdcard.py` builds `test/sdcard/` (8 consoles, 1,000 made-up games, subfolders, box art, multi-disc PS games, arcade `miyoogamelist.xml`, recents). With the real card, read-only: compare it with the fake one and fix the generator. Never write to the card without asking.
2. **Answer the return-path question** (above) before building much. It's the main technical risk.
3. **Prototype in the browser:** hub, one world from my real library, warp pipes, a game "launch" (simulated), the console-head character. I play it and give feedback. Done so far (Dec 13): one world per console from the fake card, Sonic-style running and boost, glide-to-stop, lobby pipes per letter section, L1/R1 section hops, console heads, box art, pretend launch with timing, the hub world with recents and console doors, subfolder caves, search with an on-screen keyboard. Measured: hub to a game in the middle of the Arcade world in 2.2 s.
4. Add search, subfolders, recents, box art; tune feel.
5. Build for the device, copy to SD card, test on the MM+.
6. Publish on my GitHub. Decided: **public** repo. Still to confirm: repo name `FunyunOS` and the GPL-3.0 license.

## Open questions for me
- Project name: **FunyunOS** (a pun on Funyuns and Onion OS. It is an app, not firmware, so the README must say it runs on top of Onion; don't use their logo, packaging or lettering). Confirm the repo name before creating it on GitHub.
- Exact Onion version on my device.
- Button mapping sign-off.
