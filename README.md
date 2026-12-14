# FunyunOS

FunyunOS is a game launcher for the Miyoo Mini family of handhelds. You pick a game by running and jumping through a 2D platformer instead of scrolling through a menu.

It is an app that runs on top of [Onion OS](https://github.com/OnionUI/Onion) and [RedOnion](https://github.com/Amiga500/Onion). It doesn't replace them. Onion still runs your games, keeps your saves and handles everything else. FunyunOS only changes how you get to a game.

The name is a pun on Onion OS. This project isn't connected to Onion OS, RedOnion, Miyoo or any snack brand.

## Status

Early work. The hub, one world per console, subfolder caves and search all run in the browser, using a fake SD card with 1,000 made-up games. Nothing runs on the Miyoo yet.

## How it will work

- The hub world has a door for each console, and your recent games sit next to where you start.
- Each console has its own world, with your games laid out along the way and their box art shown.
- Warp pipes jump you to a letter range, and doors lead into subfolders such as curated sets.
- Search drops you right in front of the game you typed.
- The default character has a plain body with the current console as its head. You can add your own character packs. The repo includes no sprites from other games.

## Building

The game is written in C with SDL 1.2, the same library Onion's own apps use. The browser version is built with [Emscripten](https://emscripten.org), installed in `tools/emsdk` (see [CLAUDE.md](CLAUDE.md)).

To build the browser version and play it at http://localhost:8000:

```bash
make serve
```

To rebuild the fake Onion SD card that the browser version uses:

```bash
make sdcard
```

## Controls

In the browser: arrow keys to run, Space to jump (press it again in the air to double jump), Up to play the game you're standing at or go in, Down on top of a pipe to go through it, Q and W to jump between letter sections, Z to go back, and 1 and 2 to switch console. S opens search: type part of a name, pick with Up and Down, and press Enter to drop in front of the game. Jump into the die at the start of the hub or a world for a random game.

On the Miyoo the same buttons are D-pad, A, L1/R1, B, L2/R2 and Select. Search has an on-screen keyboard you move around with the D-pad.

## License

GPL-3.0. See [LICENSE](LICENSE).
