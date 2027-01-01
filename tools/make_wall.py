#!/usr/bin/env python3
"""Draws the "dusk" wallpaper (our own, made from shapes and noise): python3 tools/make_wall.py ui/walls"""
import math, random, sys
from PIL import Image, ImageDraw, ImageFilter

W, H = 1920, 1200
random.seed(7)


def mix(a, b, t):
    return tuple(int(x + (y - x) * t) for x, y in zip(a, b))


def gradient(stops):
    img = Image.new("RGB", (1, H))
    for y in range(H):
        t = y / (H - 1)
        for (p, a), (q, b) in zip(stops, stops[1:]):
            if p <= t <= q:
                img.putpixel((0, y), mix(a, b, (t - p) / (q - p)))
    return img.resize((W, H))


def ridge(base, rough, seed):
    r = random.Random(seed)
    pts = [base + r.uniform(-rough, rough), base + r.uniform(-rough, rough)]
    size = rough
    while len(pts) < 500:
        size *= 0.56
        out = []
        for a, b in zip(pts, pts[1:]):
            out += [a, (a + b) / 2 + r.uniform(-size, size)]
        pts = out + [pts[-1]]
    return [(i * W / (len(pts) - 1), y) for i, y in enumerate(pts)]


sky = gradient([(0, (17, 14, 58)), (0.28, (52, 40, 118)), (0.45, (118, 86, 168)), (0.57, (226, 140, 150)), (0.63, (250, 188, 140)), (1, (60, 40, 110))])
# soft clouds
cloud = Image.new("L", (W, H), 0)
d = ImageDraw.Draw(cloud)
for _ in range(90):
    x, y = random.uniform(-200, W), random.uniform(80, 560)
    w, h = random.uniform(160, 620), random.uniform(10, 46)
    d.ellipse([x, y, x + w, y + h], fill=random.randint(30, 110))
cloud = cloud.filter(ImageFilter.GaussianBlur(26))
sky.paste(Image.new("RGB", (W, H), (190, 150, 210)), (0, 0), cloud.point(lambda v: v // 2))
glow = Image.new("L", (W, H), 0)
ImageDraw.Draw(glow).ellipse([W * 0.55, H * 0.55, W * 0.83, H * 0.68], fill=230)
sky.paste(Image.new("RGB", (W, H), (255, 214, 160)), (0, 0), glow.filter(ImageFilter.GaussianBlur(70)))

for base, rough, colour, blur, seed in [(690, 110, (92, 68, 148), 3, 3), (735, 80, (60, 45, 118), 2, 11), (775, 55, (36, 28, 86), 1, 23)]:
    layer = Image.new("L", (W, H), 0)
    ImageDraw.Draw(layer).polygon(ridge(base, rough, seed) + [(W, 800), (0, 800)], fill=255)
    sky.paste(Image.new("RGB", (W, H), colour), (0, 0), layer.filter(ImageFilter.GaussianBlur(blur)))

# water: the sky turned over, darker and broken into ripples
top = sky.crop((0, 400, W, 800)).transpose(Image.FLIP_TOP_BOTTOM).resize((W, 400))
water = Image.new("RGB", (W, 400))
for y in range(400):
    shift = int(math.sin(y * 0.55) * (1 + y / 60) + math.sin(y * 0.17) * (y / 45))
    row = top.crop((0, y, W, y + 1))
    water.paste(row, (shift, y))
    water.paste(row.crop((0, 0, max(0, shift), 1)), (0, y))
water = water.filter(ImageFilter.GaussianBlur(1.6))
# the darkening starts at nothing and grows downwards, so no line shows where the water begins
depth = Image.new("L", (1, 400))
for y in range(400):
    depth.putpixel((0, y), int(255 * 0.40 * min(1.0, y / 170) ** 1.2))
water = Image.composite(Image.new("RGB", (W, 400), (20, 14, 56)), water, depth.resize((W, 400)))
sky.paste(water, (0, 800))
# and the seam itself is melted over a few pixels
seam = sky.crop((0, 776, W, 824)).filter(ImageFilter.GaussianBlur(5))
ramp = Image.new("L", (1, 48))
for y in range(48):
    ramp.putpixel((0, y), int(255 * max(0.0, 1 - abs(y - 24) / 24)))
sky.paste(seam, (0, 776), ramp.resize((W, 48)))

rocks = Image.new("L", (W, H), 0)
d = ImageDraw.Draw(rocks)
for x0, x1, base, rough, seed in [(-60, 800, 1010, 120, 5), (1180, 1990, 960, 140, 9)]:
    # the far end of each shore slopes into the water instead of stopping like a wall
    line = []
    for px, y in ridge(base, rough, seed):
        u = px / W
        near = u if x0 > 0 else 1 - u
        line.append((x0 + (x1 - x0) * u, y + max(0.0, 0.45 - near) / 0.45 * (H - base) * 1.15))
    d.polygon(line + [(x1, H), (x0, H)], fill=255)
sky.paste(Image.new("RGB", (W, H), (16, 11, 40)), (0, 0), rocks.filter(ImageFilter.GaussianBlur(1)))
grain = Image.effect_noise((W, H), 7).convert("RGB")
out = Image.blend(sky, Image.composite(sky, grain, Image.new("L", (W, H), 235)), 1.0)
where = sys.argv[1]
out.save(where + "/dusk.jpg", quality=90)
out.resize((320, 200), Image.LANCZOS).save(where + "/dusk-th.jpg", quality=88)
