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

# folder, label, file extension, number of games, box-art colour
CONSOLES = [
    ("GB", "GB", "gb", 110, (139, 172, 15)),
    ("GBC", "GBC", "gbc", 95, (120, 60, 160)),
    ("GBA", "GBA", "gba", 160, (70, 60, 140)),
    ("FC", "NES", "nes", 150, (180, 30, 40)),
    ("SFC", "SNES", "sfc", 170, (110, 110, 120)),
    ("MD", "Genesis", "md", 130, (30, 30, 30)),
    ("PS", "PSX", "chd", 90, (60, 60, 70)),
    ("ARCADE", "Arcade", "zip", 95, (200, 140, 20)),
]

EXTLISTS = {
    "GB": "bin|dmg|gb|gbc|zip|7z",
    "GBC": "bin|dmg|gb|gbc|zip|7z",
    "GBA": "bin|gba|zip|7z",
    "FC": "fds|nes|unif|unf|zip|7z",
    "SFC": "sfc|smc|fig|bs|st|zip|7z",
    "MD": "gen|smd|md|32x|bin|iso|sms|68k|chd|zip|7z",
    "PS": "iso|cue|img|mdf|pbp|toc|cbn|m3u|ccd|chd",
    "ARCADE": "zip",
}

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
FOLDERS = ["TinyBest", "Hacks", "Translations"]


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

    for folder, label, ext, count, colour in CONSOLES:
        emu = out / "Emu" / folder
        emu.mkdir(parents=True)
        (emu / "config.json").write_text(json.dumps({
            "label": label,
            "icon": f"../../Icons/Default/{folder.lower()}.png",
            "launch": "launch.sh",
            "rompath": f"../../Roms/{folder}",
            "imgpath": f"../../Roms/{folder}/Imgs",
            "gamelist": f"../../Roms/{folder}/miyoogamelist.xml",
            "useswap": 1,
            "shortname": 1 if folder == "ARCADE" else 0,
            "hidebios": 1,
            "extlist": EXTLISTS[folder],
        }, indent=1) + "\n")
        (emu / "launch.sh").write_text('#!/bin/sh\necho "fake launch: $1"\n')
        launch = f"{DEVICE_ROOT}/Emu/{folder}/launch.sh"

        roms = out / "Roms" / folder
        (roms / "Imgs").mkdir(parents=True)
        titles = make_titles(rng, count)
        gamelist = []

        for i, title in enumerate(titles):
            # About 15% of games sit in a subfolder in 3 of the consoles.
            sub = ""
            if folder in ("GBA", "SFC", "FC") and rng.random() < 0.15:
                sub = rng.choice(FOLDERS) + "/"
            if folder == "ARCADE":
                base = "".join(c for c in title.lower() if c.isalpha())[:5] + f"{i:02d}"  # short names, like real arcade sets
                gamelist.append((base + ".zip", title))
            else:
                base = f"{file_name(title)} {rng.choice(REGIONS)}"

            rom_dir = roms / sub if sub else roms
            rom_dir.mkdir(exist_ok=True)

            if folder == "PS" and rng.random() < 0.1:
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
                img = roms / "Imgs" / f"{base}.png"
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
    for label, rom, img, launch in rng.sample(all_games, 12):
        entry = {"label": label, "rompath": rom}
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
            db.execute("INSERT INTO play_activity(rom_id, play_time) VALUES(?, ?)", (i + 1, minutes * 60 + rng.randint(0, 59)))
    db.commit()
    db.close()

    print(f"Fake SD card at {out}: {len(CONSOLES)} consoles, {total} games")


if __name__ == "__main__":
    root = Path(__file__).resolve().parent.parent
    build(Path(sys.argv[1]) if len(sys.argv) > 1 else root / "test" / "sdcard")
