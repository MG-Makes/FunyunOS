# FunyunOS

FunyunOS is a game launcher for the Miyoo Mini family of handhelds. You pick a game by running and jumping through a 2D platformer instead of scrolling through a menu.

It is an app that runs on top of [Onion OS](https://github.com/OnionUI/Onion) and [RedOnion](https://github.com/Amiga500/Onion). Onion still runs your games, keeps your saves and handles everything else, FunyunOS only changes how you get to a game.

You can [try it in your browser](https://mg-makes.github.io/FunyunOS/) with made-up games. On a computer, use the arrow keys to move and X or Space to jump. On a phone, use the on-screen buttons.

![The desk you start on, in the RETRO room on the left and the MODERN room on the right](screenshots/1-desk.png)

![A game and its details](screenshots/4-game.png)

![A folder and what's in it](screenshots/6-folder.png)


## Status

This is an early version. It runs on stock Onion 4.3.1 and RedOnion 4.6.0. I haven't tried it on the Mini Flip. You can download it from the [releases page](https://github.com/MG-Makes/FunyunOS/releases).

## What's in it

- You start in My Room, a desk with your recent games, your favourites and a cartridge for each console.
- Each console has its own world, with its games shown as SD cards with box art. Longer lists are split by letter, and USB plugs jump you between the sections.
- Subfolders are folders you walk into.
- Search drops you in front of the game you typed.
- A die picks a random game.
- A timer shows how long it took you to choose.
- You can [put your name on the desk](#putting-your-name-on-the-desk).
- Each console has a chest with just that console's favourites.
- You can [change the colours of your character](#changing-your-characters-colours).
- You can [choose between two rooms](#choosing-your-room): a kid's in the 1990s or a 30-year-old's in 2026. Both have a clock on the wall that tells the time.
- Setup and search come in [three styles](#choosing-how-the-computer-looks): MODERN, MSDOS and WIN95.
- The top right corner shows [the battery and Wi-Fi](#battery-and-wi-fi), and you can turn Wi-Fi on and off in Setup.
- FunyunOS can [update itself over Wi-Fi](#updating).
- Start on boot is optional. If you turn it on, the Miyoo starts in FunyunOS and returns to it after games.
- Ten songs play in the background. Y changes the song or turns music off, and you can [add your own](#adding-your-own-music).
- A cassette player on the desk has previous, next, quieter and louder buttons. Jump onto one to press it.
- You can change the order of the consoles on your desk. Choose Console order in Setup, pick up a console with A, move it with the D-pad and put it down with A. Y saves and B cancels.
- If you only have one console, its games are on the desk itself, so there's no separate world to go into.

The character and scenery are original. The repo includes no sprites or logos from other games or consoles.

## Installing

Download the zip from the [releases page](https://github.com/MG-Makes/FunyunOS/releases) and unzip it. Back up your SD card first.

1. Drag the `FunyunOS` folder into the `App` folder on your SD card.
2. Eject the card, start the Miyoo and open FunyunOS from Apps.

The first time, FunyunOS welcomes you and asks four things: which room you like, from a picture of each, whose room it is (your name, which you can skip), which menu style you like, and if you want it to start when you turn the Miyoo on and to return to it after games. You can change your answer later: jump into the Setup button beside the search button and choose Start on boot.

If you say yes, FunyunOS adds two small files to `.tmp_update` on your card: a startup script and an entry under Tweaks > Advanced > Diagnostics that turns it off. It doesn't change any of Onion's files or settings. To return after a game, it temporarily takes the place of AdvanceMENU's launch script until you turn the Miyoo off. AdvanceMENU still opens from Apps.

To remove FunyunOS, turn Start on boot off, delete the folder and restart.

To update, connect Wi-Fi and choose Updates in Setup. See [Updating](#updating).

Versions 0.3.1 and older can't update themselves, so update those by hand. Download the new zip and unzip it, open the new `FunyunOS` folder, select everything in it and drag it into `App/FunyunOS` on your card, replacing what's there. Don't replace the whole folder, or you'll lose your name and settings. If you're updating from 0.1.0 and had set Tweaks > System > Startup > Application to AdvanceMENU for FunyunOS, set it back to MainUI. Keep a copy of any songs you added, because the `music` folder is replaced.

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
| A | X or Space | Jump, and jump again in the air |
| Up | Up | Play a game or go into something |
| X | S | At a game, add it to favourites or take it out. At a door, go in |
| Down | Down | Go through a plug, or drop off a ledge |
| B | Z | Go back |
| L1 and R1 | Q and W | Previous and next letter section |
| L2 and R2 | 1 and 2 | Previous and next console |
| Y | A | Next song, then music off |
| Select | D | Search |
| Menu | | Quit to Onion's menu |

You can also jump into the die for a random game, or into the round search button. Search has an on-screen keyboard you move around with the D-pad. In the browser you can type.

## Adding your own music

Copy your songs into `App/FunyunOS/music/` on the SD card. FunyunOS reads that folder every time it starts, so you don't need to rebuild anything.

- It plays `.ogg` (Ogg Vorbis) and `.xm` (tracker) files. Mono or stereo and any normal sample rate work. The file name must end in lowercase `.ogg` or `.xm` and be shorter than 64 characters.
- The name shown when you press Y comes from the file name: `my_cool_song.ogg` shows as "My Cool Song".
- The included songs play in a set order (Napping on a Cloud, Baby Bear, Magic Crystal, Sippy Pop, Strap Yourselves In, Escalate, Two Left Socks, Along the Way, Heckin' Crows, Headscratcher). Your own songs come after them in alphabetical order. Y goes to the next song, then to music off after the last one.
- The limit is 32 songs.
- MP3 and WAV files are ignored. Convert them to Ogg first, for example with ffmpeg: `ffmpeg -i song.mp3 -ac 1 -ar 22050 -c:a libvorbis -q:a 1 song.ogg`. Mono at 22 kHz keeps the file small.
- Loudness is not adjusted. The included songs were set to the same level by hand, so a loud file will play louder than they do.
- An XM file that uses effects the player doesn't support (it handles the common ones) may sound wrong.
- This works on the Miyoo only. The browser version has the ten included songs built in.

I have not tried adding a file on the Miyoo yet.

## Battery and Wi-Fi

The top right corner shows the battery and how strong the Wi-Fi is. The battery shows a bolt while charging. The plain Miyoo Mini has no Wi-Fi, so only the battery shows. In the browser version the battery always shows full.

To turn Wi-Fi on or off, open Setup, choose Wi-Fi and press A. It's the same setting as in Onion's own menu. To join a new network, use Onion's Settings.

## Updating

If Wi-Fi is already connected, FunyunOS asks GitHub for the newest version once each time you turn the Miyoo on. When there's a newer one, the computer on the desk says so. FunyunOS never turns Wi-Fi on by itself, and it sends nothing about you or your games.

To install it, open Updates in Setup, read what's new and press A. Nothing downloads until you do, and B cancels the download. When the download is done, FunyunOS checks it, closes, installs it and opens again by itself. Your name, settings and added songs are kept.

Each release is signed. FunyunOS checks the signature and every file before it changes anything. The old version stays as a backup until the new one has run for a few seconds. If the new one doesn't open, the old one comes back by itself.

FunyunOS also helps keep the Miyoo's clock right. If "Set automatically via internet" is on in Tweaks, it asks Onion to try again when the time couldn't be set at startup, and saves the synced time to the Miyoo's clock.

If it says "Check the date", the Miyoo's clock is wrong. Set it in Onion, under Apps, Tweaks, System, Date and time. Versions 0.3.1 and older can't update themselves, so [install the latest version by hand](#installing) once.

To try versions before they're released, put an empty file called `testing.txt` in `App/FunyunOS` on your card. FunyunOS then looks in the [test repo](https://github.com/MG-Makes/FunyunOS-update-test/releases) instead, and Setup says "test versions" next to the version. They may not work. Delete the file to go back to the released ones. You'll be offered the next one with a higher number than the version you have.

## Changing your character's colours

Jump into the Setup button on the monitor and choose Customize your MM. Pick one of 24 colours for the handheld and one for its cap. You see your current look next to the new one. Move with the D-pad and press A to try a colour. Y saves and exits, and B cancels.

The colours are saved in `App/FunyunOS/colours.txt`. The FunyunOS icon in Onion's Apps list changes to match them.

## Choosing your room

In Setup, choose Room style and press A to switch between RETRO, a kid's room in the 1990s, and MODERN, a 30-year-old's in 2026. The same things are in the same places in both. In MODERN the phone on the desk shows the time and your battery, and the calendar shows the date. Jump onto the kitchen timer to count down a minute. It starts as RETRO. The choice is saved in `App/FunyunOS/room.txt`.

## Choosing how the computer looks

Setup and search open on the desk's computer. In Setup, choose Menu style and press A to switch between MODERN (the same dark panels as the rest of the game), MSDOS (blue) and WIN95 (grey). It starts as MODERN. The choice is saved in `App/FunyunOS/computer.txt`.

## Putting your name on the desk

In My Room, jump into the Setup button, the one with a gear on it on the monitor. Choose Your name, type it (up to 8 letters) and choose OK. Until you set a name, the button sparkles.

Your name shows in two places in My Room:

- on the backpack (a tote bag in the MODERN room), in capital letters
- on the note on the monitor, as "YOUR NAME'S CHORES GAMES", with "CHORES" crossed out ("TO DOs" in the MODERN room)

The name is saved in `App/FunyunOS/name.txt`. You can also edit that file on a computer. Anything longer than 15 characters is cut off. On the backpack, a long name is drawn smaller, and the end is cut off if it still doesn't fit. The note gets wider to fit it.

If the file still says `YOURNAME`, is empty or is missing, the backpack stays plain and the note says "CHORES GAMES".

## Feedback and discussion

The first posts about FunyunOS are on Reddit:

- [r/RedOnionOfficial](https://www.reddit.com/r/RedOnionOfficial/comments/1ynlzk4/funyunos_launcher_navigate_your_mm_favourites/)
- [r/MiyooMini](https://www.reddit.com/r/MiyooMini/comments/1ynm3os/funyunos_launcher_navigate_your_mm_favourites/)
- [r/SBCGaming](https://www.reddit.com/r/SBCGaming/comments/1ynwiuz/funyunos_launcher_navigate_your_mm_favourites/)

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

Certificate list: `cacert.pem` is [curl's copy](https://curl.se/docs/caextract.html) of Mozilla's list of certificate authorities, under the [Mozilla Public License 2.0](https://mozilla.org/MPL/2.0/).

## License

GPL-3.0. See [LICENSE](LICENSE).
