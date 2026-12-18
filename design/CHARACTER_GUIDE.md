# Character and animation guide

Notes for continuing the animation work in a new session. State as of Dec 14, 2026.

## The character (approved)

- A small white handheld with a squat, slightly rounded body. The screen is large compared with the body.
- Dark screen, white eyes with dark pupils, big pink cheeks.
- A red baseball cap on the top left corner, tipped 45 degrees, long brim pointing up, a three-pixel white badge. It covers a corner of the screen and never an eye.
- Thin black arms and legs, the same thickness.
- Hands are plain balls, shaded on the lower right.
- White clown shoes with a red lace rectangle.
- No buttons, bowtie or anything at the neck.

References I like: Cool Spot (limbs, gloves, shoes), Sonic (fast run crescents, stop arms), Owlboy's slightly-from-above depth.

## Animations

Done and in the game: stand, blink, wave, walk, run, fast run, skid, straighten up, jump (takeoff, rise, top, fall), land. Happy and heart faces on most of them. I called the walk, run, fast run and stop "perfect" as preview animations. In the game, I find the size cute (about half a door) and called the current feel "good for now". The wave has ^^ eyes. Speed climbs in one straight line after the walk (`src/tuning.h`), the crescents start in the last stretch and spin faster toward top speed, and the leg pace never drops when the drawing changes.

The eight moves from `anim4.py` (double jump flip, door in and out, pipe, picking a game, dropping in, die block punch, dropping through a ledge, cap tip) are in the game too. Not yet checked in the browser: the pipe, the cheer, the die punch, the drop through a ledge and stepping out of a door. Door in and the flip were checked.

Possible next moves: a better jump arc for the flip, a look at the door and pipe timing against the 'never slower than the menu' rule.

You can change the colours of the shell and the cap in Profile > Customize your MM (24 colours each). The shoes' laces and the fast-run crescent follow the cap. Draw any new pose with the shell in `a.SHELL` and `a.SHELL_SH`, not `W` and `SH`, or it won't change colour.

## What worked

- Move feet and body so the soles touch the floor line in every frame.
- Keep body height nearly level between walk, run and fast run (about one pixel of bounce).
- In walk and run, turn the body a little (a shaded side strip), 13 px front and 3 px side.
- Roll the feet: heel first, flat, push off from the toe. Bend the knees.
- Fast run: no feet at all, a white and red crescent spinning under him.
- Stop: lean back, both feet out ahead, both arms straight back.
- Jump stretches him, landing squashes him, the cap lifts on the way down.
- Show several numbered options side by side when the shape is undecided.
- Make tiny changes exactly as asked ("one pixel", "add one line") and change nothing else.
- Show GIFs of motion, not only still frames.

## What didn't work

- An orange body and orange limbs.
- D-pad and buttons on the body. Too small and detailed.
- Bowtie, mustache, bandana, scarf, necktie, pendant.
- Mitten hands with a thumb, and open hands with fingers.
- Arms of uneven thickness (PIL draws diagonal lines wider; use a fixed square brush).
- Feet that float above the floor.
- A fast run drawn as a wheel of extra shoes.
- Run with several pixels of bounce.
- A cap perched above the head, or a pointed, triangle-like cap.
- Calculating a new cap shape each round. When close, edit pixels in the version I picked.

## How to work with the art

The art is Python (Pillow) in `design/character/`. Sizes are in half-size pixels: one drawn pixel is 2x2 on the Miyoo.

- `anim3.py`: walk, run, fast run, stop and hands.
- `anim2.py`: feet, knees and body helpers, walk and run step timing.
- `anim.py`: standing, jump and land, the front face.
- `rig_acc.py`, `cap_final2.py`, `cap.py`: body, shoes and cap, loaded by `anim.py`.
- The other scripts are leftovers from trying shapes.

To preview, run `cd design/character && python3 make3.py`. It writes `moves3.gif`, `moves3_close.gif` and `sheet3.png`.

To put changes in the game, run `python3 tools/make_character.py`, which writes `src/sprites.c` and `src/sprites.h`. A new move needs an entry in `ANIMS` there and a case in `choose_frame` in `src/player.c`. Then `make test`, `make web`, and publish as `CLAUDE.md` describes.

To check poses in the browser build, call `funyun_test_frames` and copy the canvas in the same script, because he stops moving once the call ends.

## Teeter (end of the desk)

Drawn in `design/character/teeter.py` and in the game as `WOBBLE` and `PANIC`. Approved: the front foot stays in the same spot in both, the panic leans forward with the knee bent and weight over the edge, the face is only eyes and blush (no mouth or brows), and sweat drops are fine.

## Theme (not decided)

The goal is cute, explorer and inviting, not high detail. Liked: warm tones, the mock of a shelf with cartridges, a gaming glove, cola and spilled candy (`design/theme/shelf.png`), and Cool Spot's tiny character among huge things. Not liked: inside-the-electronics. Also tried: sky village, attic. No level art has been changed. Real brands (Nintendo, Power Glove, RC Cola) stay out of the repo.
