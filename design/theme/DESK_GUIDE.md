# Desk overworld guide

The agreed redesign of the overworld hub as a bright desk in front of windows. State as of Dec 15, 2026. **Built** (`src/desk.c`). Only the hub changes. Each console world keeps its own look.

Old mock-ups: `desk_layout.py` (where things go) and `desk_bg_mock.py` (background layers), low-fi boxes. Don't run `desk_bg_mock.py`: it would overwrite `web/desk/`. `shelf.png` was the first inspiration and `desk.png` an early colour try. Neither is the current design.

## Look

- Bright, light and fun. Warm cream wall, warm wood, small bright accents.
- Inspiration: the I Spy picture books (wooden blocks, toy cubbies, small toys). Generic shapes only, nothing copied from them.
- Outlines and strong colour only for things you can touch. Background layers are soft, with no outlines.

## Layers, front to back (scroll speed)

1. Play plane and desk top (1.0)
2. Desk props behind you (0.13): the desk of a 9-year-old in the early 90s, in three piles. (a) lamp, globe, books, alarm clock. (b) comics, a plastic T. rex, toy cars. (c) backpack, mitt and ball, homework, cassette player with headphones. Sized like the CRT (about 90% of true proportion)
3. Wall (0.06 to 0.12): two windows, both the same size, one poster
4. Outside, near (0.03): trees and rooftops, seen through the windows
5. Outside, far (0.01): sky, clouds, a kite and a plane

Nothing repeats. The two windows are placed by the hub's length, one at the start and one at the end (scroll speed 0.06 to 0.12). The desk things always move at 0.13, and a longer hub adds them one at a time, in this order: backpack, mitt and ball, homework, cassette player, T. rex, toy cars, comics, globe, lamp, books, alarm clock.

## The end of the desk (built, browser and device code)

The desk stops 170 px past the last cartridge holder. With few consoles the desk is short, and background things that would stick out past its end (the cassette player and headphones first) are left out. Running into the edge stops you, teetering. Jumping off, or holding right for 0.8 s, drops you off and you land back at the start. He wobbles first, and after 0.3 s of holding right it turns into a panic. The fall still uses the jump drawing.

The sky follows the clock, as it does now. Layers may need to be baked into repeating strips instead of drawn as rectangles (speed on the device).

Most pictures in `web/desk/` are now made by `polish.py` (see "Dec 22 redraw" below). They go to both builds. `src/desk.c` places them and draws the cartridge holders, 6 consoles each. Daytime only.

Not built yet: the chest and cartridge animations squeezing him as he drops in (he just sinks in).

## Changes after playing it (Dec 15)

- The search screen grows out of the CRT's screen (in a world, out of the floating button).
- The can is solid: no squish when you land.
- More room between the CRT, can, chest and pile, and between cartridges and holders.
- The truck is mirrored (cab left) so its deck is as close to the cube as the other steps are.
- The alphabet blocks and the note's two blocks can be stood on.
- No toys between the holders (taken out Dec 16). The cartridges and the monitor can be stood on; the camera looks up as you go up.
- The way back from a console world or favorites is the same cartridge or chest, with a small CRT on top.
- Games are floating SD cards with the box art as the label, in every level.
- A world's search button is the CRT's button with the same glow and twinkle.

## Changes after playing it on the Miyoo (Dec 16)

- The chest is always there. With no favorites the room opens and its sign says "No favorites yet". The chest twinkles like the search button.
- The books under the CRT and the die block can be stood on.
- Falling off the desk closes in a star, which opens again where he drops in.
- Subfolders are the standard computer folder turned a quarter turn: spine on the left, tab at the top of the right side, the front swinging open like a regular door. Rejected: a flap that tips down, the folder kept upright (wider than tall), and a tall box with a small tab halfway down (looked like a handle). Names over folders and the way back are plain outlined text, like the games' names.
- A cave also has a folder named after its console, back to its console's world. No arrow on it.
- The backpack's strap is behind the bag.
- **SD cards (picked):** navy card with a deep cut corner, three gold contacts and thin sides; the box art fills it and has its own top right corner cut to match ("2, bigger clip" in `design/sd_clip_options.png`). Rejected: art as the card, card behind the art, chunky toy card, outline only (`design/sd_options.png`).
- A recent game's shadow is a darker shade of the pile thing under it.

## Changes after playing it (Dec 17)

- The chest is 1.5x bigger (176 px wide closed). `chest.py` takes a scale `k` and `export_game.py` uses 1.5; the mouth you drop into is now `GROUND_Y - 96`.
- A note on the same lined paper as the "My Consoles" note (blue lines, red margin line, pencil, one piece of tape, sheet turned 1.5 degrees) says "Faves" on the chest (between the iron corners, over the left edge of the lock) and "Recents" taped half way down the left side of the wooden cube with the hole, mostly on the cube with its left end over the back of the truck; one line tall, trimmed on the right. Pictures `faves.png` and `recents.png`, made by `small_note` in `collection.py`. Rejected: a wooden sign on a post beside the chest, a wooden plate on the truck, and a plain yellow sticky note.
- More room: about 80 px from the can to the chest and from the chest to the truck. Everything to the right moved 92 px (pile, note and the cartridge holders); the stands and the note are now written relative to `DESK_PILE_X`.

## Things on the desk, left to right

- **CRT monitor** starts off the left edge, about 2/3 visible. A paper note is taped to its top right with one piece of tape in the middle. It says CHORES, crossed out, then the numbers the old sign showed. It replaces the sign.
- **Search** is the CRT's power button, low on the bezel. Jump into it. The search screen opens as if the CRT were booting.
- **PC Cola can** right next to the CRT, with the die block floating above it. It squishes a little when you land.
- **Favorites** is a treasure chest with a star, square like a trunk: a flat rectangular lid (also when open, never domed), boards running level and metal straps up both sides. It opens and you hop in the same way as a cartridge.
- **Recent games** is one pile with five standing places, 32 px apart in height: a pickup truck (stand in the bed), a wooden cube with a round hole, a jar of marbles with a metal lid, a slightly crooked stack of books and a cassette, and a robot (stand on its head). Three alphabet blocks behind the right end: C and A on the desk with B resting across them.
- **"My Consoles / No touching!" note** taped to two blocks (was the "Consoles" sign).
- **Console doors are cartridges.** Width, height, shell colour, label colour and notch vary by console. The console name is on the label and the console sits on top. The whole front face swings open.
- **Cartridge holders:** open slotted-wood shelves with a back panel and no front. Dividers come up about 1/3. Three or more holders, at most 6 consoles each.
- **USB pipes** stay as they are.
- Subfolder doors inside console worlds stay as they are.

## Foreground art (signed off)

- **CRT (Dec 15):** `crt.py`, picture `crt_whole.png`. A rounded beige monitor 1.3x the layout size, standing on two textbooks (red on blue, spines out, no titles), starting off the left edge with about 2/3 visible. The search button is round and yellow with a small magnifying glass (as the Miyoo's search), low on the bezel. It has a thin steady glow, and gold sparkles twinkle around it one at a time (`crt_twinkle.gif`). Left of it is a button of the same size with a head and shoulders, for typing your name; it twinkles only until a name is set. The note is a plain lined rectangle tilted 1.5 degrees, right side up. Only the paper turns; the writing, icons and tape stay straight and step up with it. Its top-left corner is 18 px below the top of the monitor, and the one piece of tape in the middle stays fully on the monitor. It has CHORES crossed out in red, GAMES written in red beside it, then everything the old sign showed with the sign's own icons: games, consoles, played and share, time played, and the most played game with the trophy.
- Rejected for the CRT: a boxy monitor with a deep back, a monitor on a stand, a pulsing glow, a power symbol on the button, a crooked note, turned pixel text.
- **Cartridge holder and going in (Dec 15, "good for now"):** `cart.py` (rack, cartridges) and `pull.py` (animation), pictures `pull.gif` and `pull_frames.png`. The holder is a row of wooden cubbies, like a cartridge rack turned on its side, with no top board: a planked back panel, a floor board, and walls between slots at 60% of the tallest cartridge. Each cartridge is a plain upright rectangle, 3 times as tall as wide, with one top-corner cutout (square, triangle, quarter circle or none), its own colour, and bumps or lines as texture. From top to bottom: texture (at least 8 px), the console icon turned sideways (short side at most 16, 4 px clear each side), then the short label turned to read bottom to top. A cartridge is never narrower than its name needs (19 for 2 letters, 23 for 3, 30 for 6), so short names make smaller cartridges. Going in: Up, he turns his back, jumps, does the double-jump flip above the cartridge (height follows the cartridge), is squeezed feet first into its top, and the wipe closes on the console icon. Glow is flat rings, no blending. About 0.9 s; kept on purpose.
- Rejected for the holder: shells shaped like real cartridges (flat, rounded or stepped tops, big stickers, handles), ornate top notches, the front swinging open like a door, pulling the cartridge out, walls taller than the cartridges, the console standing on top.
- **PC Cola can (Dec 15, signed off):** `can.py`, option B in `can_options.png`. A whole, regular purple can (made-up brand) with a metal lid and base and round shading. A yellow stripe climbs across it at an angle, with "PC" over "COLA" in 2x letters. Letters step up column by column, never turned, and the stripe and letters stay one pixel inside the outline. The pull tab stands up from the lid, leaning up and right, clear of the rim. The die floats above the tab; the gap is still to tune.
- **Recent games pile (Dec 15, signed off):** `pile.py`, picture `pile.png`. Scale is about 5 half-px to a centimetre, set by the CRT and the can. Standing tops 24, 40, 56, 72, 88 half-px (still 32 px apart): a red flatbed truck (flat wooden deck down to the frame, cab with door, handle, light, bumper), a wooden shape-sorter cube with a round hole you can see the wall through, a glass jar of loosely piled, overlapping marbles with a metal lid, three hardcovers lying flat with spines out (VOL 1, VOL 2, DRACULA in gold, covers past the cream pages), and a wind-up tin robot with two claw arms, a key, and its antenna off to the side so the head is flat. Two alphabet blocks (A, B) in three-quarter view sit partly behind the robot.
- Rejected for the pile: a cassette on the books, marbles in neat rows, a hole drawn as a dark spot, a one-armed robot.
- **Battery (Dec 17):** the robot's chest dial is now an upright battery. The game fills five cells (a fifth each, green; one red cell at 20% or less, with a pulsing red glow on the antenna bulb) from `/tmp/percBat`, and shows a yellow bolt while charging (`draw_battery` in `src/desk.c`). A taller body was rejected as imbalanced.
- **Favorites chest (Dec 15, signed off as option C):** `chest.py`, `chest_options.png`. Light wood planks, iron corners and lock, a low domed lid sitting right on the box with a gold star on it. Open: the lid tips back and warm flat glow rings with a few sparkles come out. Going in (`chest_in.py`, `chest_in.gif`): he turns, the lid pops open, he jumps, flips and is pulled in, the lid shuts, and the wipe closes on the star. 41 frames at 40 ms.
- Rejected for favorites: a glass bug box, a bug jar, a display case, a gold cartridge.
- **Consoles note (Dec 15, signed off as option A):** `collection.py`, `collection_options.png`. Two plain wooden blocks side by side (44x40 and 58x46 half-px) with a lined paper note (88x26) across both, one piece of tape at the top middle, turned 1.5 degrees with straight pixels like the CRT note. "My Consoles" in pencil, "No touching!" in red, underlined.
- Rejected for the consoles sign: a paper tent card, a wooden plaque on an easel, a brass plaque, blocks stacked or on legs.
- Rejected for the can spot: a juice box (plain or squeezed and dented), a crushed can, a round logo, anything like RC Cola's look.

## Background art (signed off Dec 15, in the game)

`bg_export.py` saves the picks to `bg_assets/`, one picture each, at game size. The art is in `bg_props.py`, `bg_wall.py` and `bg_outside.py`.

- **Props:** gooseneck lamp (bulb behind the shade), wood and brass globe, a stack of four hardcovers with one leaning against it, red twin-bell clock, one comic stood up on a flat pile, upright T. rex, three toy cars, teal backpack, mitt lying down with the ball in it, loose sheets lying flat with a pencil and eraser, cassette player on its side, its orange headphones leaning on its front with one pad against the face and one on the desk.
- **Wall:** plain cream (no wallpaper picture), window C (with the plant, and without), the "SPACE!?" poster with a satellite.
- **Outside:** near B (mostly trees), sky B (big clouds, jet, purple kite).
- Rejected: a maths sheet propped up, a standing mitt, a standing cassette player, a curled corner on the poster.
- Only some of the props show in a 12-console hub. That is intended; more appear with many more consoles. The foreground covering them is fine.

## Dec 17 additions

- The monitor is named RetroNAV: the name is on the shell strip below the glass, centred between the vent lines and the search button, in the same 5x7 font size as the CHORES note (drawn in `crt_picture` in `export_game.py`).
- The overworld shows no place name at the top left (`draw_top_left` skips the hub).
- The overworld button bar reads A Jump, Y Track, Up In, L2/R2 Console, Select Search. Y changes the song (see `src/music.c` in CLAUDE.md).

## Dec 22 redraw (signed off, in the game)

- `polish.py` (things you can touch), `polish_props.py` (background) and `pixelkit.py` (shared drawing tools and colours) make 24 of the pictures. Run `python3 design/theme/polish.py [names]`, then copy the results from `design/theme/polish/` to `web/desk/`.
- Don't run `export_game.py`, `refresh.py` or `cat_phone.py` on their own any more: they write the older art over `web/desk/`.
- Kept from before, because the redrawn ones were rejected: the baseball mitt, the homework, every lined paper note (Faves, Recents, My Consoles, Comics), and the monitor's gear and search buttons.
- The can has the redrawn shape, with the original star, lettering and stripes: the star sits in line with "Cola". The marbles are piled as in the original, mixed sizes and overlapping, but cut to the inside of the jar.
- No line across the lower part of the monitor: it ran into the buttons.
- The lamp stands left of the backpack (`LAMP_X` in `src/desk.c`), leaning right, toward it. It was redrawn shorter (216 px tall, it was 298) so the cat clock's face stays clear. It no longer comes after the globe on a long desk.
- When you jump, everything on the desk moves down a little, 10 px at the top of a single jump and more the higher you are, and more of the desk's top shows. The amounts are `LOOK_UP*` in `src/tuning.h`. The wall, the view and the things at the back stay still. Moving the background on a jump was rejected (Dec 23), on the desk and in the console worlds.
- The name on the backpack must fit `NAME_ROOM` (160 px). The zip ends above it, so keep half-pixel rows 67 to 85 of the bag clear, and the mitt stands far enough right not to cover the last letter. The letters are block capitals at one size for every name (chosen Dec 22 from `name_letters_options.png`, made by `name_letters.py`). Rejected: letters that grow to fill the bag when the name is short.

## Update available (`draw_update` in `src/desk.c`)

- Picture: `mock_update_picked.png`. Only shown when there's a newer version. Two things together, in half-size pixels:
- On the monitor's glass, "UPDATE" (8, 88) and "AVAILABLE" (8, 98) in pale green 0xC8F4DC, then the version, "V0.5.0" (8, 112), and a cursor block in 0xFFE58A.
- A lined paper note taped over the glass's right edge, top left corner at (64, 94), 26 tall: "New version" in pencil, then a down arrow and "in Setup" in red. The arrow is on the left, straight above the Setup button (x 75).
- The paper is 68 wide, 4 less than in the mock-up, so an 8-letter name on the backpack is clear of it. The Setup button twinkles too.
- To see it in the browser, add `?update=new` to the page's address.
- Not picked (`mock_update.png`): a red badge on the Setup button.

## 2026 room (in the game since Dec 23, not run on the device)

A second set of pictures, chosen in Setup under Room style (RETRO is the 90s room, MODERN this one): a 30-year-old's room in 2026, gender neutral, a bit sophisticated but still fun. Same places, sizes and jobs as the 90s room. Art: `room2026.py`. `python3 design/theme/room2026.py export` writes the game's copies to `web/desk2026/`, without the phone's clock and battery, the date and the words on the pen holder, which `src/desk.c` draws. The mock-up: pictures in `room2026/`, screens in `mock_room2026.png` and `mock_room2026_2.png`, the swaying branch in `room2026_branch.gif`, close-ups in `room2026_closeup.png`.

- **Colours:** pale plaster wall, walnut desk, rust, mustard, forest green, ink blue.
- **Notes:** every note is a coloured sticky note, never lined paper, with no brand. The big one says TO DOs, crossed out, then GAMES.
- **Touchable, drawn:** monitor with a fabric speaker strip on a stand, a mechanical keyboard in front of it, red headphones lying on the router (pads together, the band going behind and lying flat on the router, 88 half-px wide so they suit the size of the can; one dark outline round them) with a thin cable from the left ear going behind the computer, yuzu soda, walnut box with a star latch, a round kitchen timer (jump on it and it counts down a minute), gummy vitamins with a small "One a day" label, teal over cream, the jar not quite full (a big sunrise label with giant letters was too much, and a jar filled to the top looked worse; also a real vitamin brand, so settle the name before it goes in the repo), SOURDOUGH / Art of BONSAI / DIY REPAIRS, a pad of stickies (76 half-px wide, right up against the timer) seen from the side as a stack of sheets, the top ones curling up at the right, with the Recents note stuck just right of its middle, a phone on a magnetic charger showing the time and the battery (to scale, same height as the robot it replaces), a tear-off calendar (one page a day) in place of the alphabet blocks, a modern table radio (plain walnut frame, cream face, round speaker, one big dial with a ring of dots for the volume; it plays the music), a wide pen holder with a "The Collection / Please don't touch" sticky, walnut cartridge holders, a "New version, in Setup" sticky on the monitor, a low bed for the My Room sign.
- **Behind, drawn:** floppy canvas tote (one long thin strap flopped round your name, leeks sticking out), ping-pong bat and three loose balls, a disc to scale (27.3 cm against a 15 cm bat), mail with glasses and a pen, mushroom lamp, a real cat on a shelf over a clock, linen curtains, black window frames, city view, a small bird on a branch from the left of the window in place of the kite, swaying gently in five drawings (not shown at night), and further along a crate of records, the T. rex as a glazed planter with a fern, a coffee set (kettle, dripper, mug).
- **Kept from the 90s room:** the six-sided die, the globe, the SPACE!? poster, the plane.
- **Monitor name:** stays RetroNAV, with no 4K name or sticker.
- **Rejected:** a 20-sided die, a disco ball, a framed print of the poster, a delivery drone, wooden calendar blocks, a gallery placard, label-maker strips, "TAXES", books under the monitor, a keyboard in the recent games row, the vase, the titles DRACULA and BIGFOOT, a skateboard, film camera, camper van or sushi before the timer, a pickleball paddle, a tote that looks like a handbag (stiff, short thick handles), a back strap or baguette on the tote, a net for the balls, a robot, an old-fashioned radio with brass and needle dials, storage boxes under the Collection note, a flying bird as big as the cat, headphones on a stand (they looked tiny beside the can), a sound when the timer is done, Recents written on the pad, slim headphones standing up, headphones made of separately outlined ovals, a pad seen from the front, the cat's tail crossing its shelf.
- **How the code does it:** `desk_room` in `src/desk.c`, with a picture list (`FILES`), colours (`COLORS`) and places to stand (`STANDS`, `desk_extras`) for each room. Only one room's pictures are in memory. Ledges that differ from the 90s room: the pad (36 px up), the timer's narrower button, the phone (174), the calendar (one ledge, 106), the headphones (134), the pen holder (one ledge, 90) and the radio's buttons (170). `test_rooms` checks that you can reach and stand on all of them in both rooms.
- **What the game draws:** the red part of the timer's dial (no number; starts full, each jump onto it starts it over, stops at 0 in silence, `desk_timer_start`), the phone shows the real time and battery (a bolt while charging; the last cell and the screen glow red when it's low), the calendar today's date, the dial and dots the volume, and the green light blinks while music plays. Without a clock to trust the phone says 10:10 and the calendar 1 January. With one console the pen holder's note says "My GB Games", and a long name makes the holder wider. At night the lamp is on and the branch isn't shown.
- **Room previews:** the first run shows `web/desk/preview.png` and `web/desk2026/preview.png`, drawn at their own size, 264x194. They are pictures of the running game at noon with no name set: every second pixel of columns 0 to 526 and rows 24 to 410, with the corner under the timer and battery (x 214 and up, first 11 rows) filled from the row below it. Take them again when the start of a desk changes. Never leave a name in them: the pretend card has a real one in `name.txt`.

## Rules and open points

- Reaching a game must not be slower than the stock menu.
- Door stops are no longer a fixed 192 px apart, so the code has to take each stop from the layout.

## Rejected

Dark plum wall and dark shelves, the robot hand (power glove), floating rock islands for recents, a sticky note for the CHORES note, cardboard box or drawer doors, a gold cartridge for favorites, a ramp off the pile, a bowling pin, ball, toy drum, wagon, spinning top and lamb in the pile, buttons in the jar, a lid or front wall on the cartridge holders, a cubby shelf in the background, birdhouse or pop can behind the desk, string lights.
