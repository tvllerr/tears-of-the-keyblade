"""Draw ui/keyblade.ico (the shortcut + window icon of Tears of the Keyblade) from code: a teal glow disc with a ring and a plain
gold key, the same shapes as the emblem in ui/index.html. Nothing is copied from any game. Dev only (needs Pillow):
    python tools/sora/installer/make_icon.py            writes ui/keyblade.ico (16 .. 256 px)
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "ui", "keyblade.ico")


def draw(n=256):
    s = n / 120.0
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    glow = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse([6 * s, 6 * s, 114 * s, 114 * s], fill=(47, 227, 196, 150))
    glow = glow.filter(ImageFilter.GaussianBlur(9 * s))
    im.alpha_composite(glow)
    d = ImageDraw.Draw(im)
    d.ellipse([14 * s, 14 * s, 106 * s, 106 * s], fill=(6, 34, 58, 235), outline=(95, 245, 218, 255), width=max(1, int(3 * s)))
    gold, dark = (242, 201, 92, 255), (107, 74, 18, 255)
    # bow ring
    d.ellipse([47 * s, 20 * s, 73 * s, 46 * s], fill=gold, outline=dark, width=max(1, int(1 * s)))
    d.ellipse([54 * s, 27 * s, 66 * s, 39 * s], fill=(6, 34, 58, 255))
    # shaft + teeth
    d.rounded_rectangle([56.5 * s, 44 * s, 63.5 * s, 98 * s], radius=2 * s, fill=gold, outline=dark)
    d.rounded_rectangle([63 * s, 80 * s, 77 * s, 86 * s], radius=1.5 * s, fill=gold, outline=dark)
    d.rounded_rectangle([63 * s, 89 * s, 72 * s, 95 * s], radius=1.5 * s, fill=gold, outline=dark)
    return im


def main():
    im = draw(256)
    im.save(OUT, format="ICO", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    print("wrote", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main())
