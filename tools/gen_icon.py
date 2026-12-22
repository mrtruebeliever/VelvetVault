#!/usr/bin/env python3
"""Launcher icon: 25x25, four greys (0, 85, 170, 255) and transparent, like the system icons. A safe with a dial."""
import os
from PIL import Image, ImageDraw
K, D, L, O = (0, 0, 0, 255), (85, 85, 85, 255), (170, 170, 170, 255), (255, 255, 255, 255)
im = Image.new('RGBA', (25, 25), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
for x in (4, 16): d.rectangle([x, 21, x + 4, 24], fill=K)
d.rounded_rectangle([1, 1, 23, 22], 3, fill=K); d.rounded_rectangle([3, 3, 21, 20], 2, fill=L); d.line([(4, 3), (20, 3)], fill=O); d.line([(3, 4), (3, 19)], fill=O)
d.rectangle([0, 6, 2, 9], fill=K); d.rectangle([0, 14, 2, 17], fill=K)
d.ellipse([5, 4, 19, 18], fill=K); d.ellipse([7, 6, 17, 16], fill=O); d.ellipse([9, 8, 15, 14], fill=D); d.line([(12, 11), (12, 6)], fill=K, width=2); d.point((12, 11), fill=O)
for x, y in ((8, 11), (16, 11), (12, 15)): d.point((x, y), fill=D)
im.save(os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/resources/images/menu_icon.png')
