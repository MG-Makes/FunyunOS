# FunyunOS

FunyunOS is a game launcher for the Miyoo Mini family of handhelds. You pick a game by running and jumping through a 2D platformer instead of scrolling through a menu.

It is an app that runs on top of [Onion OS](https://github.com/OnionUI/Onion) and [RedOnion](https://github.com/Amiga500/Onion). It doesn't replace them. Onion still runs your games, keeps your saves and handles everything else. FunyunOS only changes how you get to a game.

The name is a pun on Onion OS. This project isn't connected to Onion OS, RedOnion, Miyoo or any snack brand.

## Status

Early work. Nothing to install yet.

## How it will work

- The hub world has a door for each console, and your recent games sit next to where you start.
- Each console has its own world, with your games laid out along the way and their box art shown.
- Warp pipes jump you to a letter range, and doors lead into subfolders such as curated sets.
- Search drops you right in front of the game you typed.
- The default character has a plain body with the current console as its head. You can add your own character packs. The repo includes no sprites from other games.

## Building

Notes for building are in [CLAUDE.md](CLAUDE.md) for now. To make a fake Onion SD card with 1,000 made-up games for testing:

```bash
python3 tools/make_fake_sdcard.py
```

## License

GPL-3.0. See [LICENSE](LICENSE).
