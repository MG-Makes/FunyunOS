# FunyunOS

FunyunOS is a game launcher for the Miyoo Mini family of handhelds. You pick a game by running and jumping through a 2D platformer instead of scrolling through a menu.

It is an app that runs on top of [Onion OS](https://github.com/OnionUI/Onion) and [RedOnion](https://github.com/Amiga500/Onion). It doesn't replace them. Onion still runs your games, keeps your saves and handles everything else. FunyunOS only changes how you get to a game.

The name is a pun on Onion OS. This project isn't connected to Onion OS, RedOnion, Miyoo or any snack brand.

You can [try it in your browser](https://mg-makes.github.io/FunyunOS/) with made-up games. On a computer, use the arrow keys to move and Space to jump. On a phone, use the on-screen buttons.

![The desk you start on](screenshots/1-desk.png)

![A game and its details](screenshots/4-game.png)

![A folder and what's in it](screenshots/6-folder.png)

The screenshots use made-up games.

## Status

This is an early version. It runs on my Miyoo Mini Plus with stock Onion 4.3.1. I haven't tried it on RedOnion, the original Miyoo Mini or the Mini Flip. You can download it from the [releases page](https://github.com/MG-Makes/FunyunOS/releases).

Back up your SD card before you try it.

## What's in it

- You start in the overworld, a desk with your recent games, your favorites and a cartridge for each console.
- Each console has its own world, with its games shown as SD cards with box art. Longer lists are split by letter, and USB plugs jump you between the sections.
- Subfolders are folders you walk into.
- Search drops you in front of the game you typed.
- A die picks a random game.
- A timer shows how long it took you to choose.

The character and scenery are original. The repo includes no sprites or logos from other games or consoles.

## Installing

Download the zip from the [releases page](https://github.com/MG-Makes/FunyunOS/releases) and unzip it. Back up your SD card first.

1. Drag the `FunyunOS` folder into the `App` folder on your SD card.
2. Copy `funyunos.sh` into `.tmp_update/startup` on the card. That folder is hidden on a Mac. Press Command + Shift + . in Finder to see it. Make the `startup` folder if it isn't there.
3. Eject the card, start the Miyoo and open FunyunOS from Apps.

To start the Miyoo in FunyunOS, choose Tweaks > System > Startup > Application > AdvanceMENU. The startup script puts FunyunOS in AdvanceMENU's place so you come back to it after a game, which means you can't use AdvanceMENU while it's installed. To remove FunyunOS, delete the folder and the script, then restart.

## Building

`make device` builds the Miyoo files into `build/device/`. It needs the Miyoo toolchain, so GitHub Actions runs it on every push and saves the result as an artifact called `FunyunOS-miyoo`.

The game is written in C with SDL 1.2, the same library Onion's own apps use. The browser version is built with [Emscripten](https://emscripten.org), installed in `tools/emsdk` (see [CLAUDE.md](CLAUDE.md)).

To build the browser version and play it at http://localhost:8000:

```bash
make serve
```

The browser version uses a fake SD card with about 1,450 made-up games. To rebuild it:

```bash
make sdcard
```

## Controls

| Miyoo | Browser | What it does |
| --- | --- | --- |
| D-pad left and right | Arrow keys | Run |
| A | Space | Jump, and jump again in the air |
| Up or X | Up or X | Play a game or go into something |
| Down | Down | Go through a plug, or drop off a ledge |
| B | Z | Go back |
| L1 and R1 | Q and W | Previous and next letter section |
| L2 and R2 | 1 and 2 | Previous and next console |
| Y | C | Next song, then music off |
| Select | S | Search |
| Menu | | Quit to Onion's menu |

You can also jump into the die for a random game, or into the round search button. Search has an on-screen keyboard you move around with the D-pad. In the browser you can type.

## Credits

Music: all ten songs are by congusbongus, from OpenGameArt. They are in `web/music/`. I turned the Ogg and MP3 files into mono, 22 kHz files and changed their volume so they play at the same level. The XM file is unchanged.

Released under [CC0](https://creativecommons.org/publicdomain/zero/1.0/):
- ["Napping on a Cloud"](https://opengameart.org/content/napping-on-a-cloud)
- ["Heckin' Crows"](https://opengameart.org/content/heckin-crows)
- ["Two Left Socks"](https://opengameart.org/content/two-left-socks)

Released under [CC-BY 4.0](https://creativecommons.org/licenses/by/4.0/):
- ["Sippy Pop"](https://opengameart.org/content/sippy-pop)
- ["Magic Crystal"](https://opengameart.org/content/magic-crystal)
- ["Along the way"](https://opengameart.org/content/along-the-way)
- ["Baby Bear"](https://opengameart.org/content/baby-bear)
- ["Strap Yourselves In"](https://opengameart.org/content/strap-yourselves-in)
- ["Headscratcher"](https://opengameart.org/content/headscratcher) (from its MP3)

Released under [CC-BY 3.0](https://creativecommons.org/licenses/by/3.0/):
- ["Escalate"](https://opengameart.org/content/escalate)

Ogg decoder: [stb_vorbis](https://github.com/nothings/stb) by Sean Barrett, public domain. It is in `third-party/stb_vorbis/`.

## License

GPL-3.0. See [LICENSE](LICENSE).
