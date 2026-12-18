"""Make the pictures the game draws for the desk overworld, in web/desk/.

Run: python3 design/theme/export_game.py   (needs Pillow)

The signed-off foreground art is drawn by the other scripts here; this one saves each
piece on its own, cut to size. It prints where each one goes; those numbers are in
src/desk.c. The background pictures are the ones bg_export.py saved in bg_assets/.
The cartridge holders are not pictures: src/desk.c draws them, one per console.
"""
import glob, os, shutil
from PIL import Image, ImageDraw
import bg_mock as M                      # loads the art scripts and changes folder
import crt, can as C, chest, collection
from bg_common import HERE, ROOT, GROUND

OUT = os.path.join(ROOT, "web", "desk")
W = 1000


def canvas():
    im = Image.new("RGBA", (W, 240))
    return im, ImageDraw.Draw(im)


def save(im, name, shift=0):
    """Cut to what's drawn, double it, and say where its top left goes (game pixels)."""
    l, t, r, b = im.getbbox()
    out = im.crop((l, t, r, b))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(OUT, name + ".png"))
    print("    {%d, %d}, /* %s, %dx%d */" % ((l + shift) * 2, t * 2, name, out.width * 2, out.height * 2))


def crt_picture():
    """The monitor on its books. The game draws the taped note on it (it sizes itself to
    what's written, see draw_note in src/desk.c), and twinkles."""
    im, d = canvas()
    crt.twinkle = lambda *a: None
    two = [((90, 140, 220), 0, 16), ((236, 110, 90), 6, 14)]
    x0, w, margin = -61, int(142 * 1.3) // 2 * 2, 80
    x1, top = crt.crt_b(d, x0 + margin, crt.books(d, x0 - 6 + margin, x0 + w + 4 + margin, two), 1.3)
    # the computer's name, centred on the shell strip below the glass (the note may cover part)
    base = top + 160
    label = "RetroNAV"
    lw = len(label) * 6 - 1
    layer = Image.new("RGBA", (lw, 7))
    crt.text(ImageDraw.Draw(layer), 0, 0, label, (150, 138, 112, 255))
    im.alpha_composite(layer, ((x0 + margin + x1) // 2 - lw // 2, base - 28))
    print("note sheet at half px", x1 - 72 - margin, top + 9, "; button at", x1 - 24 - margin)
    save(im, "crt", -margin)


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in glob.glob(os.path.join(OUT, "*.png")):
        os.remove(f)
    crt_picture()

    im, d = canvas()
    C.can(im, 150, (120, 80, 160), (255, 214, 90), (30, 0), 0, C.rise_band)
    save(im, "can")
    for is_open, name in ((False, "chest"), (True, "chest_open")):
        im, d = canvas()
        chest.chest_c(im, d, 201, is_open, 1.5)  # 1.5x: room for the Faves sign beside it
        save(im, name)

    im, d = canvas()
    P = M.PILE
    # the truck is mirrored: cab on the left, so its deck is next to the cube
    x0 = 290
    part, pd = canvas()
    l, r, edge = P["truck"](part, pd, x0)
    box = part.getbbox()
    im.alpha_composite(part.crop(box).transpose(Image.FLIP_LEFT_RIGHT), box[:2])
    stands, x = [box[0] + box[2] - 1 - (l + r) // 2], edge + 4
    for fn in ("cube", "jar", "books"):
        l, r, edge = P[fn](im, d, x)
        stands.append((l + r) // 2)
        x = edge + 4
    # C and A side by side to the right of the robot, with B resting across both
    P["abc"](im, d, x + 46, GROUND, "C", (110, 180, 100), (74, 130, 72), (255, 246, 220))
    P["abc"](im, d, x + 74, GROUND, "A", (240, 96, 84), (190, 64, 60), (255, 246, 220))
    P["abc"](im, d, x + 60, GROUND - 27, "B", (90, 150, 220), (60, 100, 170), (255, 220, 100))
    print("blocks C at game px", (x + 46) * 2, "- A at", (x + 74) * 2, "- B at", (x + 60) * 2)
    l, r, edge = P["robot"](im, d, x + 2)
    robot_x = x + 2
    stands.append((l + r) // 2)
    print("pile stands at game px", [s * 2 for s in stands])
    print("robot at game px", (robot_x - im.getbbox()[0]) * 2, "from the pile picture, ground", GROUND * 2, "head top", (GROUND - M.pile.TOPS[4]) * 2 if hasattr(M, "pile") else "")
    save(im, "pile")

    note_x = x + 130
    im, d = canvas()
    collection.opt_a(im, d, note_x)
    save(im, "consoles")
    for name, word, w, h, kw in (("faves", "Faves", 38, 22, {}), ("recents", "Recents", 47, 15, {"text_y": 4, "line_y": 12, "tape_top": 2})):
        im, d = canvas()
        collection.small_note(im, 100, 100, w, h, word, **kw)
        save(im, name)  # the sheet's top-left corner is at game px 200, 200

    print("note blocks start at game px", note_x * 2, "; first cartridge at", (note_x + 146) * 2)


    # the search button on its own, for the console worlds (the twinkle is drawn by the game)
    im, d = canvas()
    crt.search_button(d, 100, 100, 0, led=False)
    save(im, "search")

    for f in glob.glob(os.path.join(HERE, "bg_assets", "*.png")):
        if not f.endswith("window_plant.png") and not f.endswith("window.png"):
            shutil.copy(f, OUT)
    for name in ("window", "window_plant"):
        shutil.copy(os.path.join(HERE, "bg_assets", name + ".png"), OUT)


if __name__ == "__main__":
    main()
