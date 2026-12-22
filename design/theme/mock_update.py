"""Puts the "Update available" mock-ups side by side: mock_update.png.

The four pictures come from the game itself (a scratch copy, saved at 640x480).
Usage: python3 design/theme/mock_update.py <folder with desk1..4.png>
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

src, here = Path(sys.argv[1]), Path(__file__).parent
names = ["A: badge on the Setup button", "B: taped note", "C: message on the monitor", "D: badge and message"]
W, H, TOP, GAP = 640, 480, 44, 16
sheet = Image.new("RGB", (2 * W + 3 * GAP, 2 * (H + TOP) + GAP), (28, 24, 40))
d = ImageDraw.Draw(sheet)
try:
    font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 26)
except OSError:
    font = ImageFont.load_default()
for i, name in enumerate(names):
    x, y = GAP + i % 2 * (W + GAP), i // 2 * (H + TOP)
    d.text((x, y + 8), name, font=font, fill=(255, 244, 224))
    sheet.paste(Image.open(src / f"desk{i + 1}.png").convert("RGB"), (x, y + TOP))
sheet.save(here / "mock_update.png")
