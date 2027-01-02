#!/usr/bin/env python3
"""The app's tile icon: a car in white line art, 140x140 RGBA. python3 make_icon.py <out.png>"""
import sys
from PIL import Image, ImageDraw

S = 4
im = Image.new("RGBA", (140 * S, 140 * S), (255, 255, 255, 0))
d = ImageDraw.Draw(im)
W = (255, 255, 255, 255)
p = lambda *a: [(x * S, y * S) for x, y in a]
d.line(p((14, 88), (16, 70), (42, 64), (60, 44), (92, 44), (112, 64), (126, 70), (126, 88)), fill=W, width=5 * S, joint="curve")
d.line(p((14, 88), (30, 88)), fill=W, width=5 * S)
d.line(p((56, 88), (86, 88)), fill=W, width=5 * S)
d.line(p((112, 88), (126, 88)), fill=W, width=5 * S)
for x in (43, 99):
    d.ellipse([(x - 12) * S, 76 * S, (x + 12) * S, 100 * S], outline=W, width=5 * S)
im.resize((140, 140), Image.LANCZOS).save(sys.argv[1])
