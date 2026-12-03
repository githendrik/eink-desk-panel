#!/usr/bin/env python3
"""Convert simulator framebuffers (.pgm) to 2x-scaled PNG previews.

Usage: render.py out.png in1.pgm [in2.pgm ...]
Several inputs are stacked vertically with a grey gap, for comparing states.
"""

import sys
from PIL import Image

SCALE = 2
GAP = 8


def main():
    out, inputs = sys.argv[1], sys.argv[2:]
    frames = [Image.open(p).convert("L") for p in inputs]
    w = max(f.width for f in frames)
    h = sum(f.height for f in frames) + GAP * (len(frames) - 1)
    sheet = Image.new("L", (w, h), 160)
    y = 0
    for f in frames:
        sheet.paste(f, (0, y))
        y += f.height + GAP
    sheet = sheet.resize((w * SCALE, h * SCALE), Image.NEAREST)
    sheet.save(out)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
