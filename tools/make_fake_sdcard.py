#!/usr/bin/env python3
"""Build a fake Onion OS SD card for testing Funyun without the real card.

The layout copies what Onion's source expects (checked against OnionUI/Onion
and Amiga500/Onion, Dec 2026):

  .tmp_update/onionVersion/version.txt   Onion version
  .tmp_update/config/.showRecents        recents shown in the menu
  Emu/<SYS>/config.json                  label, launch, rompath, imgpath, extlist
  Emu/<SYS>/launch.sh                    stub launch script
  Roms/<SYS>/<game>.<ext>                empty ROM files
  Roms/<SYS>/Imgs/<game>.png             box art, same base name as the ROM,
                                         flat even for games in subfolders
  Roms/<SYS>/<Folder>/...                subfolders, like TinyBest sets
  Roms/ARCADE/miyoogamelist.xml          display names for short arcade file names
  Roms/recentlist.json                   one JSON object per line, newest first
  Roms/favourite.json                    favorites, same format
  Saves/CurrentProfile/play_activity/play_activity_db.sqlite   play time per game

Game titles are made up, so the repo holds no real game names.

Usage: python3 tools/make_fake_sdcard.py [output folder]
Default output: test/sdcard (deleted and rebuilt each run).
"""

import time
import json
import sqlite3
import random
import shutil
import struct
import sys
import zlib
from pathlib import Path

ONION_VERSION = "4.3.1"
DEVICE_ROOT = "/mnt/SDCARD"  # where the card is mounted on the Miyoo

# Every console Onion and RedOnion ship (Emu/<id>/config.json):
# Emu folder, ROM folder under Roms/, label, file extension used here,
# number of games, box-art colour, extlist. The 8 big ones have most games.
CONSOLES = [
    ("AMIGA", "AMIGA", "Amiga", "adf", 9, (78, 141, 206), "adf|adz|dms|fdi|ipf|hdf|hdz|lha|slave|info|cue|ccd|nrg|mds|iso|chd|uae|m3u|zip|7z|rp9"),
    ("ARCADE", "ARCADE", "Arcade", "zip", 95, (200, 140, 20), "zip"),
    ("ATARI", "ATARI", "Atari 2600", "a26", 4, (58, 177, 64), "a26|bin|zip|7z"),
    ("COLECO", "COLECO", "ColecoVis", "rom", 9, (189, 54, 169), "rom|ri|mx1|mx2|col|dsk|cas|sg|sc|m3u|zip|7z"),
    ("COMMODORE", "COMMODORE", "Commodore", "d64", 7, (49, 62, 151), "d64|zip|7z|t64|crt|prg|nib|tap"),
    ("CPC", "CPC", "Amst CPC", "sna", 10, (57, 101, 63), "sna|dsk|kcr|bin|zip|7z"),
    ("CPS1", "CPS1", "CPS1", "zip", 12, (148, 55, 184), "zip|7z|cue"),
    ("CPS2", "CPS2", "CPS2", "zip", 5, (97, 201, 200), "zip|7z|cue"),
    ("CPS3", "CPS3", "CPS3", "zip", 13, (55, 187, 189), "zip|7z|cue"),
    ("DOS", "DOS", "MS-DOS", "zip", 10, (52, 96, 51), "zip|dosz|exe|com|bat|iso|ins|img|ima|vhd|jrc|tc|m3u|m3u8|conf"),
    ("FAIRCHILD", "FAIRCHILD", "FairChanF", "bin", 12, (74, 114, 147), "bin|rom|chf|zip"),
    ("FC", "FC", "NES", "nes", 150, (180, 30, 40), "fds|nes|unif|unf|zip|7z"),
    ("FDS", "FDS", "FDS", "fds", 6, (178, 70, 186), "fds|nes|unif|unf|zip|7z"),
    ("FIFTYTWOHUNDRED", "FIFTYTWOHUNDRED", "Atari 5200", "a52", 8, (183, 214, 86), "a52|zip|7z|bin"),
    ("GAMETANK", "GAMETANK", "GameTank", "gtr", 5, (188, 186, 203), "gtr|zip|7z"),
    ("GB", "GB", "GB", "gb", 110, (139, 172, 15), "bin|dmg|gb|gbc|zip|7z"),
    ("GBA", "GBA", "GBA", "gba", 160, (70, 60, 140), "bin|gba|zip|7z"),
    ("GBC", "GBC", "GBC", "gbc", 95, (120, 60, 160), "bin|dmg|gb|gbc|zip|7z"),
    ("GG", "GG", "Game Gear", "bin", 7, (135, 64, 180), "bin|gg|zip|7z"),
    ("GW", "GW", "GameWatch", "mgw", 15, (56, 184, 55), "mgw|zip|7z"),
    ("INTELLIVISION", "INTELLIVISION", "IntelliVis", "bin", 13, (92, 167, 214), "bin|int|zip|7z"),
    ("LYNX", "LYNX", "Atari Lynx", "lnx", 12, (149, 120, 159), "lnx|zip|7z"),
    ("MD", "MD", "Genesis", "md", 130, (30, 30, 30), "gen|smd|md|32x|bin|iso|sms|68k|chd|zip|7z"),
    ("MEGADUCK", "MEGADUCK", "Mega Duck", "bin", 13, (156, 132, 116), "bin|zip|7z"),
    ("MS", "MS", "Sega MS", "gen", 7, (86, 218, 102), "gen|smd|md|32x|bin|iso|sms|68k|chd|zip|7z"),
    ("MSX", "MSX", "MSX", "rom", 5, (187, 116, 174), "rom|mx1|mx2|dsk|cas|zip|7z|m3u"),
    ("NDS", "NDS", "NDS", "nds", 11, (127, 154, 113), "nds|zip|7z|rar"),
    ("NEOCD", "NEOCD", "NeoGeo CD", "cue", 13, (58, 70, 171), "cue|chd|m3u"),
    ("NEOGEO", "NEOGEO", "NeoGeo", "zip", 10, (82, 127, 78), "zip|7z"),
    ("NGP", "NGP", "NG Pocket", "ngp", 11, (147, 50, 211), "ngp|ngc|zip|7z"),
    ("ODYSSEY", "ODYSSEY", "Odyssey2", "bin", 5, (182, 186, 120), "bin|zip|7z"),
    ("PCE", "PCE", "TG-16", "pce", 9, (217, 129, 192), "pce|ccd|iso|img|chd|cue|zip|7z"),
    ("PCECD", "PCECD", "TG-CD", "pce", 11, (188, 156, 57), "pce|ccd|iso|img|chd|cue|zip|7z"),
    ("PICO", "PICO", "PICO-8", "p8", 5, (109, 161, 218), "p8|png"),
    ("POKE", "POKE", "Pokemini", "min", 14, (56, 55, 219), "min|zip"),
    ("PORTS", "PORTS/Shortcuts", "Ports", "port", 8, (205, 187, 214), "port|miyoocmd"),
    ("PSX", "PS", "PSX", "chd", 90, (60, 60, 70), "iso|cue|img|mdf|pbp|toc|cbn|m3u|ccd|chd"),
    ("SATELLAVIEW", "SATELLAVIEW", "BS-X", "bs", 11, (112, 138, 211), "bs|sfc|smc|swc|fig|st|zip|7z"),
    ("SATURN", "SATURN", "Saturn", "cue", 9, (45, 158, 130), "cue|chd|iso|mds|ccd|m3u|zip"),
    ("SCUMMVM", "SCUMMVM/Shortcuts", "ScummVM", "scummvm", 6, (196, 69, 166), "scummvm|target|miyoocmd"),
    ("SEGACD", "SEGACD", "Sega CD", "gen", 4, (95, 113, 73), "gen|smd|md|32x|cue|iso|sms|68k|chd|m3u|zip|7z"),
    ("SEGASGONE", "SEGASGONE", "SG-1000", "sms", 15, (103, 141, 140), "sms|gg|sg|mv|bin|rom|zip|7z"),
    ("SEVENTYEIGHTHUNDRED", "SEVENTYEIGHTHUNDRED", "Atari 7800", "a78", 11, (60, 82, 154), "a78|zip"),
    ("SFC", "SFC", "SNES", "sfc", 170, (110, 110, 120), "sfc|smc|fig|bs|st|zip|7z"),
    ("SGB", "SGB", "SGB", "bin", 10, (180, 111, 75), "bin|gb|gbc|gba|zip|7z"),
    ("SGFX", "SGFX", "SuperGfx", "pce", 10, (180, 111, 220), "pce|sgx|cue|ccd|chd|zip|7z"),
    ("SUFAMI", "SUFAMI", "SufamTrbo", "smc", 10, (131, 214, 137), "smc|zip|7z"),
    ("SUPERVISION", "SUPERVISION", "Supervis.", "sv", 7, (78, 61, 85), "sv|bin|zip|7z"),
    ("THIRTYTWOX", "THIRTYTWOX", "Sega 32X", "gen", 6, (99, 208, 99), "gen|smd|md|32x|bin|iso|sms|68k|chd|zip|7z"),
    ("TIC", "TIC", "TIC-80", "tic", 4, (164, 190, 86), "tic|fd|sap|k7|m7|rom|zip|7z"),
    ("VB", "VB", "VirtualBoy", "vb", 8, (112, 41, 77), "vb|vboy|zip|7z"),
    ("VECTREX", "VECTREX", "Vectrex", "vec", 10, (176, 134, 196), "vec|zip|7z"),
    ("VIC20", "VIC20", "VIC-20", "d64", 13, (121, 72, 216), "d64|d6z|d71|d7z|d80|d81|d82|d8z|g64|g6z|g41|g4z|x64|x6z|nib|nbz|d2m|d4m|t64|tap|tcrt|prg|p00|crt|bin|cmd|m3u|vfl|vsf|zip|7z|gz|20|40|60|a0|b0|rom"),
    ("VIDEOPAC", "VIDEOPAC", "VideoPac", "bin", 12, (198, 207, 213), "bin|zip|7z"),
    ("WS", "WS", "WndrSwan", "ws", 15, (53, 156, 214), "ws|wsc|pc2|zip|7z"),
    ("ZXS", "ZXS", "ZXSpect", "tzx", 16, (183, 140, 141), "tzx|tap|z80|rzx|scl|trd|zip|7z"),
]

ADJECTIVES = ["Crimson", "Turbo", "Silent", "Galactic", "Iron", "Neon", "Lost",
              "Wild", "Super", "Mega", "Hyper", "Shadow", "Golden", "Frozen",
              "Electric", "Ancient", "Cosmic", "Rapid", "Brave", "Hidden",
              "Lucky", "Thunder", "Pixel", "Quantum", "Velvet", "Jolly",
              "Xeno", "Ultra", "Yonder", "Zany", "Oaken", "Kinetic"]
NOUNS = ["Knight", "Racer", "Quest", "Dungeon", "Rocket", "Ninja", "Island",
         "Tower", "Squad", "Legend", "Garden", "Circuit", "Kingdom", "Voyage",
         "Blaster", "Puzzle", "Golf", "Soccer", "Derby", "Wizard", "Dragon",
         "Robot", "Pirates", "Fortress", "Harbor", "Jungle", "Comet", "Express"]
SUFFIXES = ["", "", "", "", " II", " 2", " 3", " DX", " Deluxe", " Advance",
            " Returns", ": The Lost Era", " Turbo Edition"]
REGIONS = ["(USA)", "(USA)", "(USA)", "(Europe)", "(Japan)", "(USA, Europe)", "(World)"]
# Like real card sets: long names that repeat the console in brackets.
FOLDERS = ["All but the Best ({})", "Hacks ({})", "Translations ({})",
           "All of the Rest of the Best but Not the Rest of All ({})", "Unlicensed Homebrew ({})"]


def png(path, width, height, rgb, band):
    """Write a simple box-art PNG, no libraries needed: a coloured cover with
    a darker border and a title band in a second colour."""
    border = bytes(c // 2 for c in rgb)
    edge_row = b"\x00" + border * width
    body_row = b"\x00" + border * 4 + bytes(rgb) * (width - 8) + border * 4
    band_row = b"\x00" + border * 4 + bytes(band) * (width - 8) + border * 4
    band_top, band_bottom = height // 8, height // 8 + height // 5
    rows = []
    for y in range(height):
        if y < 4 or y >= height - 4:
            rows.append(edge_row)
        elif band_top <= y < band_bottom:
            rows.append(band_row)
        else:
            rows.append(body_row)

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))


def vary(rgb, rng):
    """A random shade near the console's colour, so covers look different."""
    return tuple(max(0, min(255, c + rng.randint(-60, 60))) for c in rgb)


def make_titles(rng, count):
    titles = set()
    while len(titles) < count:
        roll = rng.random()
        if roll < 0.08:
            title = f"The {rng.choice(ADJECTIVES)} {rng.choice(NOUNS)}"
        elif roll < 0.12:
            title = f"{rng.randint(2, 9)}-in-1 {rng.choice(NOUNS)} Pack"
        else:
            title = f"{rng.choice(ADJECTIVES)} {rng.choice(NOUNS)}{rng.choice(SUFFIXES)}"
        titles.add(title)
    return sorted(titles)


def file_name(title):
    # Colons are not allowed in FAT file names; No-Intro sets use " - ".
    return title.replace(":", " -")


def build(out):
    rng = random.Random(42)  # same card every run
    if out.exists():
        shutil.rmtree(out)

    (out / ".tmp_update/onionVersion").mkdir(parents=True)
    (out / ".tmp_update/onionVersion/version.txt").write_text(ONION_VERSION + "\n")
    (out / ".tmp_update/config").mkdir(parents=True)
    (out / ".tmp_update/config/.showRecents").touch()

    all_games = []  # (label, rom path on device, img path on device or None, launch)
    total = 0

    for emu_id, folder, label, ext, count, colour, extlist in CONSOLES:
        emu = out / "Emu" / emu_id
        emu.mkdir(parents=True)
        (emu / "config.json").write_text(json.dumps({
            "label": label,
            "icon": f"../../Icons/Default/{emu_id.lower()}.png",
            "launch": "launch.sh",
            "rompath": f"../../Roms/{folder}",
            "imgpath": f"../../Roms/{folder.split('/')[0]}/Imgs",  # Ports keep games in Shortcuts/, art in Imgs/
            "gamelist": f"../../Roms/{folder}/miyoogamelist.xml",
            "useswap": 1,
            "shortname": 1 if folder == "ARCADE" else 0,
            "hidebios": 1,
            "extlist": extlist,
        }, indent=1) + "\n")
        (emu / "launch.sh").write_text('#!/bin/sh\necho "fake launch: $1"\n')
        launch = f"{DEVICE_ROOT}/Emu/{emu_id}/launch.sh"

        roms = out / "Roms" / folder
        imgs = out / "Roms" / folder.split("/")[0] / "Imgs"
        imgs.mkdir(parents=True, exist_ok=True)
        titles = make_titles(rng, count)
        gamelist = []

        for i, title in enumerate(titles):
            # About 15% of games sit in a subfolder in 3 of the consoles.
            sub = ""
            if folder in ("GBA", "SFC", "FC") and rng.random() < 0.15:
                sub = rng.choice(FOLDERS).format(label) + "/"
            if folder == "ARCADE":
                base = "".join(c for c in title.lower() if c.isalpha())[:5] + f"{i:02d}"  # short names, like real arcade sets
                gamelist.append((base + ".zip", title))
            else:
                base = f"{file_name(title)} {rng.choice(REGIONS)}"

            rom_dir = roms / sub if sub else roms
            rom_dir.mkdir(exist_ok=True)

            if emu_id == "PSX" and rng.random() < 0.1:
                # Multi-disc game: an .m3u listing the discs, discs in a hidden folder.
                discs = roms / ".discs"
                discs.mkdir(exist_ok=True)
                lines = []
                for d in (1, 2):
                    disc = f"{base} (Disc {d}).chd"
                    (discs / disc).touch()
                    lines.append(f".discs/{disc}")
                rom = rom_dir / f"{base}.m3u"
                rom.write_text("\n".join(lines) + "\n")
            else:
                rom = rom_dir / f"{base}.{ext}"
                rom.touch()

            img = None
            if rng.random() < 0.75:  # about a quarter of games have no box art
                # Box art is flat, even for games in subfolders: MainUI looks
                # for <imgpath>/<ROM name without extension>.png.
                img = imgs / f"{base}.png"
                # Real box art is roughly 250 px wide; 160 x 224 keeps the card small.
                png(img, 160, 224, vary(colour, rng), vary((230, 230, 230), rng))

            device = lambda p: f"{DEVICE_ROOT}/{p.relative_to(out).as_posix()}"
            all_games.append((title, device(rom), device(img) if img else None, launch))
            total += 1

        if gamelist:
            lines = ['<?xml version="1.0"?>', "<gameList>"]
            for path, name in gamelist:
                lines += ["  <game>", f"    <path>./{path}</path>",
                          f"    <name>{name}</name>",
                          f"    <image>./Imgs/{Path(path).stem}.png</image>", "  </game>"]
            lines.append("</gameList>")
            (roms / "miyoogamelist.xml").write_text("\n".join(lines) + "\n")

    # Recents: same fields random.sh writes (type 5 = game).
    recents = []
    for k, (label, rom, img, launch) in enumerate(rng.sample(all_games, 12)):
        entry = {"label": label, "rompath": rom}
        # Onion itself writes paths in two other forms; the real card has both.
        emu_dir = launch.rsplit("/", 1)[0]
        if k == 1:
            entry["rompath"] = emu_dir + "/../.." + rom[len(DEVICE_ROOT):]
        elif k == 2:
            entry["rompath"] = launch + ":" + rom
        if img:
            entry["imgpath"] = img
        entry["launch"] = launch
        entry["type"] = 5
        recents.append(json.dumps(entry, separators=(",", ":")))
    (out / "Roms/recentlist.json").write_text("\n".join(recents) + "\n")

    # Favorites: same format as recents.
    favorites = []
    for label, rom, img, launch in rng.sample(all_games, 9):
        entry = {"label": label, "launch": launch, "type": 5}
        if img:
            entry["imgpath"] = img
        entry["rompath"] = rom
        favorites.append(json.dumps(entry, separators=(",", ":")))
    (out / "Roms/favourite.json").write_text("\n".join(favorites) + "\n")

    # Play time: Onion's play activity database, same tables. file_path is
    # relative to Roms/. A few games get most of the time, like real life.
    db_dir = out / "Saves/CurrentProfile/play_activity"
    db_dir.mkdir(parents=True, exist_ok=True)
    db_path = db_dir / "play_activity_db.sqlite"
    if db_path.exists():
        db_path.unlink()
    db = sqlite3.connect(db_path)
    db.executescript(
        "CREATE TABLE rom(id INTEGER PRIMARY KEY, type TEXT, name TEXT, file_path TEXT, image_path TEXT,"
        " created_at INTEGER DEFAULT (strftime('%s', 'now')), updated_at INTEGER);"
        "CREATE TABLE play_activity(rom_id INTEGER, play_time INTEGER,"
        " created_at INTEGER DEFAULT (strftime('%s', 'now')), updated_at INTEGER);")
    played = rng.sample(all_games, 240)
    for i, (label, rom, img, launch) in enumerate(played):
        rel = rom[len(f"{DEVICE_ROOT}/Roms/"):]
        db.execute("INSERT INTO rom(id, type, name, file_path) VALUES(?, ?, ?, ?)",
                   (i + 1, rel.split("/")[0], label, rel))
        favourite_weight = 30 if i < 3 else 1
        for _ in range(rng.randint(1, 4) * (4 if i < 3 else 1)):
            minutes = rng.choice([2, 5, 10, 15, 25, 40, 60, 90]) * favourite_weight // (10 if i < 3 else 1)
            when = int(time.time()) - rng.randint(3600, 90 * 86400)
            db.execute("INSERT INTO play_activity(rom_id, play_time, created_at) VALUES(?, ?, ?)",
                       (i + 1, minutes * 60 + rng.randint(0, 59), when))
    db.commit()
    db.close()

    print(f"Fake SD card at {out}: {len(CONSOLES)} consoles, {total} games")


if __name__ == "__main__":
    root = Path(__file__).resolve().parent.parent
    build(Path(sys.argv[1]) if len(sys.argv) > 1 else root / "test" / "sdcard")
