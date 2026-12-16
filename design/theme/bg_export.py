"""Save the picked background art, one picture per thing, at game size with transparent backgrounds.

Run: python3 design/theme/bg_export.py   (needs Pillow). Writes design/theme/bg_assets/.
The picks are in DESK_GUIDE.md.
"""
import os
from PIL import Image
from bg_common import HERE, scale_for_screen
import bg_props as P
import bg_outside as O
import bg_wall as Wl

OUT_DIR = os.path.join(HERE, "bg_assets")
PICKS = {"lamp": "A", "globe": "A", "books": "A", "clock": "A", "comics": "A", "dino": "A",
         "cars": "A", "bag": "A", "mitt": "B", "homework": "A", "cassette": "A"}


def save(im, name):
    scale_for_screen(im).save(os.path.join(OUT_DIR, name + ".png"))


def window(plant):
    """The glass is see-through, for the outside layers."""
    im = Image.new("RGBA", (200, 240))
    glass = Image.new("RGBA", (Wl.WIN_W, Wl.WIN_H))
    Wl.window(im, 30, "C", outside=glass, plant=plant)
    l, t, r, b = im.getbbox()
    return im.crop((l, t, r, b)), (30 - l, Wl.WIN_TOP - t), t


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    for name, kind in PICKS.items():
        save(P.faded(name, kind), name)
    save(Wl.poster("A"), "poster_space")
    for plant, name in ((True, "window_plant"), (False, "window")):
        im, glass, top = window(plant)
        save(im, name)
    save(O.near("B"), "near")
    save(O.far("B"), "sky")
    print("glass at", (glass[0] * 2, glass[1] * 2), "inside the window picture, size",
          (Wl.WIN_W * 2, Wl.WIN_H * 2), "; window top on screen", top * 2)


if __name__ == "__main__":
    main()
