# draws the board sprites (cartoon style to match the engineer and scout)
# into assets/. run from anywhere: python tools/make_tile_sprites.py
# then run tools/embed_sprites.py to rebuild src/sprite_data.h
import math, os, random
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets")
N = 128          # final size
S = 4            # drawn 4x bigger, then shrunk for smooth edges
Z = N * S
INK = (62, 42, 30, 255)   # dark brown outline, like the character art
LW = 3 * S                # outline width

def P(v): return int(v * S)
def box(x0, y0, x1, y1): return [P(x0), P(y0), P(x1), P(y1)]
def pts(*xy): return [(P(xy[i]), P(xy[i + 1])) for i in range(0, len(xy), 2)]

def canvas(): 
    im = Image.new("RGBA", (Z, Z), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)

def shadow(im, x0, y0, x1, y1, a=60):
    sh = Image.new("RGBA", (Z, Z), (0, 0, 0, 0))
    ImageDraw.Draw(sh).ellipse(box(x0, y0, x1, y1), fill=(30, 20, 10, a))
    sh = sh.filter(ImageFilter.GaussianBlur(P(2)))
    im.alpha_composite(sh)

def save(im, name):
    small = im.resize((N, N), Image.LANCZOS)
    small = small.quantize(colors=128, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    small.save(os.path.join(OUT, name + ".png"), optimize=True)

def rr(d, b, r, fill, outline=INK, w=LW):
    d.rounded_rectangle(b, radius=P(r), fill=fill, outline=outline, width=w)

# ---------- floor: sandy stone slab ----------
def floor():
    im, d = canvas()
    rr(d, box(2, 2, 126, 126), 14, (236, 222, 190, 255), (196, 176, 138, 255), P(2))
    d.rounded_rectangle(box(6, 6, 122, 60), radius=P(10), fill=(242, 231, 204, 255))
    rnd = random.Random(7)
    for _ in range(18):  # pebbles
        x, y, r = rnd.uniform(14, 114), rnd.uniform(14, 114), rnd.uniform(1.5, 3.2)
        d.ellipse(box(x - r, y - r, x + r, y + r), fill=(214, 196, 158, 255))
    d.line(pts(20, 96, 34, 88, 40, 94), fill=(200, 180, 142, 255), width=P(1.5))
    d.line(pts(88, 24, 98, 30, 110, 26), fill=(200, 180, 142, 255), width=P(1.5))
    save(im, "floor")

# ---------- wall: stacked stone bricks ----------
def wall():
    im, d = canvas()
    rr(d, box(2, 2, 126, 126), 12, (92, 98, 118, 255), INK, LW)
    rows = [(8, 42), (44, 78), (80, 120)]
    for i, (y0, y1) in enumerate(rows):
        xs = [8, 64, 120] if i % 2 == 0 else [8, 36, 92, 120]
        for x0, x1 in zip(xs, xs[1:]):
            rr(d, box(x0 + 1, y0, x1 - 1, y1), 6, (128, 136, 158, 255), (52, 56, 72, 255), P(2))
            d.rounded_rectangle(box(x0 + 4, y0 + 3, x1 - 4, y0 + 9), radius=P(3), fill=(160, 168, 188, 255))
    save(im, "wall")

# ---------- pressure plate with hazard stripes ----------
def plate():
    im, d = canvas()
    shadow(im, 14, 96, 114, 116)
    rr(d, box(12, 22, 116, 106), 14, (60, 60, 64, 255))
    # hazard stripes on the rim
    stripes = Image.new("RGBA", (Z, Z), (0, 0, 0, 0))
    sd = ImageDraw.Draw(stripes)
    for k in range(-10, 20):
        x = P(k * 14)
        sd.polygon([(x, 0), (x + P(7), 0), (x + P(7) - Z, Z), (x - Z, Z)], fill=(255, 196, 30, 255))
    mask = Image.new("L", (Z, Z), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle(box(15, 25, 113, 103), radius=P(12), fill=255)
    md.rounded_rectangle(box(27, 37, 101, 91), radius=P(8), fill=0)
    im.paste(stripes, (0, 0), Image.composite(stripes.getchannel("A"), mask, mask).point(lambda v: v))
    d = ImageDraw.Draw(im)
    rr(d, box(27, 37, 101, 91), 8, (176, 184, 196, 255))
    d.rounded_rectangle(box(31, 41, 97, 56), radius=P(6), fill=(214, 220, 230, 255))
    for x in (38, 90):
        for y in (48, 82):
            d.ellipse(box(x - 3, y - 3, x + 3, y + 3), fill=(120, 128, 140, 255), outline=INK, width=P(1))
    # down arrow
    d.polygon(pts(56, 58, 72, 58, 72, 66, 80, 66, 64, 82, 48, 66, 56, 66), fill=(255, 196, 30, 255), outline=INK, width=P(1.5))
    save(im, "plate")

# ---------- lever switch ----------
def lever():
    im, d = canvas()
    shadow(im, 22, 98, 106, 116)
    rr(d, box(24, 70, 104, 106), 10, (150, 110, 200, 255))
    d.rounded_rectangle(box(30, 75, 98, 84), radius=P(4), fill=(186, 156, 226, 255))
    d.ellipse(box(54, 66, 74, 86), fill=(90, 60, 140, 255), outline=INK, width=P(2))
    d.line(pts(64, 76, 88, 26), fill=INK, width=P(9))
    d.line(pts(64, 76, 88, 26), fill=(170, 176, 190, 255), width=P(5))
    d.ellipse(box(78, 14, 100, 36), fill=(235, 70, 70, 255), outline=INK, width=LW)
    d.ellipse(box(83, 18, 90, 25), fill=(255, 170, 170, 255))
    for x in (34, 94):
        d.ellipse(box(x - 3, 93, x + 3, 99), fill=(90, 60, 140, 255))
    save(im, "switch")

# ---------- exit: scout camp flag over a hatch ----------
def exit_():
    im, d = canvas()
    shadow(im, 18, 94, 110, 116)
    d.ellipse(box(18, 72, 110, 110), fill=(84, 150, 92, 255), outline=INK, width=LW)
    d.ellipse(box(30, 78, 98, 102), fill=(40, 90, 52, 255))
    d.polygon(pts(64, 82, 76, 92, 70, 92, 70, 99, 58, 99, 58, 92, 52, 92), fill=(220, 255, 220, 255))
    d.line(pts(38, 86, 38, 12), fill=INK, width=P(6))
    d.line(pts(38, 86, 38, 12), fill=(150, 104, 62, 255), width=P(3))
    flag = pts(40, 14, 98, 24, 84, 32, 98, 42, 40, 48)
    d.polygon(flag, fill=(70, 180, 90, 255), outline=INK, width=LW)
    d.polygon(pts(40, 16, 92, 25, 40, 30), fill=(120, 214, 132, 255))
    d.ellipse(box(52, 24, 66, 38), fill=(255, 214, 80, 255), outline=INK, width=P(1.5))
    d.ellipse(box(34, 7, 42, 15), fill=(255, 214, 80, 255), outline=INK, width=P(1.5))
    save(im, "exit")

# ---------- cart parking bay ----------
def park():
    im, d = canvas()
    d.rounded_rectangle(box(14, 14, 114, 114), radius=P(10), outline=(80, 150, 200, 200), width=P(4))
    for x in range(22, 110, 14):
        d.line(pts(x, 108, x + 8, 108), fill=(80, 150, 200, 200), width=P(3))
    d.ellipse(box(40, 30, 88, 78), fill=(80, 150, 200, 235), outline=INK, width=P(2))
    d.text((P(52), P(31)), "P", fill=(255, 255, 255, 255), font_size=P(38), stroke_width=P(1), stroke_fill=INK)
    save(im, "park")

# ---------- gate: construction barrier ----------
def gate(open_):
    im, d = canvas()
    shadow(im, 10, 100, 118, 118)
    for x in (14, 100):  # posts
        rr(d, box(x, 30, x + 14, 110), 4, (150, 104, 62, 255))
        d.rectangle(box(x + 3, 34, x + 6, 106), fill=(186, 140, 92, 255))
        d.ellipse(box(x - 2, 22, x + 16, 38), fill=(235, 70, 70, 255) if not open_ else (80, 200, 100, 255), outline=INK, width=P(2))
    if open_:
        # bar raised to vertical against the left post
        bar = Image.new("RGBA", (P(90), P(16)), (0, 0, 0, 0))
        bd = ImageDraw.Draw(bar)
        bd.rounded_rectangle([0, 0, P(90) - 1, P(16) - 1], radius=P(6), fill=(250, 250, 250, 255), outline=INK, width=LW)
        for k in range(4):
            x = P(10 + k * 20)
            bd.polygon([(x, P(2)), (x + P(9), P(2)), (x + P(3), P(14)), (x - P(6), P(14))], fill=(225, 60, 60, 255))
        bar = bar.rotate(80, expand=True, resample=Image.BICUBIC)
        im.alpha_composite(bar, (P(26), P(4)))
        d = ImageDraw.Draw(im)
        d.ellipse(box(54, 96, 74, 104), fill=(120, 200, 130, 180))
    else:
        for y in (46, 72):
            rr(d, box(20, y, 108, y + 16), 6, (250, 250, 250, 255))
            for k in range(5):
                x = 26 + k * 18
                d.polygon(pts(x, y + 2, x + 8, y + 2, x + 2, y + 14, x - 6, y + 14), fill=(225, 60, 60, 255))
            rr(d, box(20, y, 108, y + 16), 6, None)
    save(im, "gate_open" if open_ else "gate_closed")

# ---------- energy core ----------
def core():
    im, d = canvas()
    glow = Image.new("RGBA", (Z, Z), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse(box(18, 14, 110, 106), fill=(255, 210, 60, 140))
    im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(P(8))))
    d = ImageDraw.Draw(im)
    shadow(im, 34, 98, 94, 112, 70)
    gem = pts(64, 18, 96, 46, 84, 98, 44, 98, 32, 46)
    d.polygon(gem, fill=(255, 190, 30, 255), outline=INK, width=LW)
    d.polygon(pts(64, 22, 92, 46, 64, 52, 36, 46), fill=(255, 226, 110, 255))
    d.polygon(pts(64, 52, 82, 94, 64, 94), fill=(230, 150, 10, 255))
    d.line(pts(36, 46, 64, 52, 92, 46), fill=INK, width=P(1.5))
    d.line(pts(64, 52, 64, 94), fill=INK, width=P(1.5))
    d.polygon(pts(48, 32, 56, 26, 52, 42), fill=(255, 255, 230, 255))
    for (x, y) in ((22, 24), (104, 30), (100, 86)):
        d.polygon(pts(x, y - 6, x + 2, y - 2, x + 6, y, x + 2, y + 2, x, y + 6, x - 2, y + 2, x - 6, y, x - 2, y - 2), fill=(255, 240, 170, 255))
    save(im, "core")

# ---------- mine cart ----------
def cart(frozen):
    im, d = canvas()
    shadow(im, 12, 100, 116, 118)
    d.line(pts(6, 108, 122, 108), fill=(110, 80, 56, 255), width=P(4))
    body, rim, band = ((150, 196, 230, 255), (200, 230, 250, 255), (110, 150, 190, 255)) if frozen else \
                      ((214, 120, 52, 255), (240, 160, 80, 255), (150, 90, 50, 255))
    d.polygon(pts(10, 36, 118, 36, 106, 92, 22, 92), fill=body, outline=INK, width=LW)
    rr(d, box(6, 28, 122, 42), 5, rim)
    for x in (36, 64, 92):
        d.line(pts(x, 44, x - (x - 64) * 0.12, 90), fill=band, width=P(3))
    d.line(pts(16, 64, 112, 64), fill=band, width=P(3))
    # cargo: rocks and a crate
    for (x, y, r) in ((34, 24, 10), (52, 20, 12), (86, 22, 11)):
        d.ellipse(box(x - r, y - r, x + r, y + r), fill=(140, 140, 150, 255), outline=INK, width=P(2))
    rr(d, box(62, 10, 82, 30), 3, (200, 150, 90, 255))
    for x in (34, 94):
        d.ellipse(box(x - 13, 86, x + 13, 112), fill=(70, 70, 80, 255), outline=INK, width=LW)
        d.ellipse(box(x - 5, 94, x + 5, 104), fill=(200, 200, 210, 255))
    if frozen:
        for (x, y) in ((20, 50), (104, 58), (60, 76)):
            d.polygon(pts(x, y - 8, x + 3, y, x, y + 8, x - 3, y), fill=(255, 255, 255, 255))
            d.polygon(pts(x - 8, y, x, y - 3, x + 8, y, x, y + 3), fill=(255, 255, 255, 255))
        for x in (20, 40, 62, 84, 104):  # icicles
            d.polygon(pts(x - 4, 92, x + 4, 92, x, 100), fill=(220, 240, 255, 255), outline=(120, 160, 200, 255))
    save(im, "cart_frozen" if frozen else "cart")

# ---------- runner robot ----------
def runner():
    im, d = canvas()
    shadow(im, 34, 112, 94, 124)
    green, light, dark = (46, 170, 120, 255), (110, 214, 170, 255), (24, 110, 76, 255)
    # legs mid stride
    d.line(pts(56, 92, 44, 116), fill=INK, width=P(10)); d.line(pts(56, 92, 44, 116), fill=dark, width=P(5))
    d.line(pts(72, 92, 86, 112), fill=INK, width=P(10)); d.line(pts(72, 92, 86, 112), fill=dark, width=P(5))
    rr(d, box(34, 112, 52, 122), 4, (60, 60, 70, 255)); rr(d, box(80, 106, 98, 116), 4, (60, 60, 70, 255))
    # arms
    d.line(pts(42, 72, 26, 86), fill=INK, width=P(9)); d.line(pts(42, 72, 26, 86), fill=dark, width=P(4))
    d.line(pts(86, 72, 104, 58), fill=INK, width=P(9)); d.line(pts(86, 72, 104, 58), fill=dark, width=P(4))
    # body
    rr(d, box(40, 60, 88, 98), 12, green)
    d.rounded_rectangle(box(44, 64, 84, 72), radius=P(4), fill=light)
    d.ellipse(box(57, 76, 71, 90), fill=(255, 210, 60, 255), outline=INK, width=P(2))
    # head
    d.line(pts(64, 30, 64, 14), fill=INK, width=P(3))
    d.ellipse(box(58, 6, 70, 18), fill=(235, 70, 70, 255), outline=INK, width=P(2))
    rr(d, box(32, 22, 96, 62), 16, green)
    rr(d, box(40, 30, 88, 54), 10, (30, 40, 56, 255), INK, P(2))
    for x in (54, 74):
        d.ellipse(box(x - 6, 36, x + 6, 48), fill=(120, 240, 255, 255))
        d.ellipse(box(x - 2, 38, x + 1, 41), fill=(255, 255, 255, 255))
    d.rounded_rectangle(box(36, 25, 70, 31), radius=P(3), fill=light)
    # speed lines
    for y in (70, 82, 94):
        d.line(pts(6, y, 22, y), fill=(120, 130, 150, 200), width=P(2.5))
    save(im, "runner")

os.makedirs(OUT, exist_ok=True)
floor(); wall(); plate(); lever(); exit_(); park(); gate(False); gate(True); core(); cart(False); cart(True); runner()
