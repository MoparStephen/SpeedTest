"""Make the VMBalls sprite set: 8 sprites, 16x16, RGBA raw for rgb2ycrcb -a2.

The alpha byte follows VMBalls: 0x00 = drawn, anything else = transparent
(plot_object only draws pixels whose low byte is 0).

  0 the original VMBalls smiley (vball.raw)
  1 the bgfun03 ball, scaled down
  2-4 red, green and blue shaded balls
  5 yellow star, 6 cyan diamond, 7 magenta ring

usage: python mksprites.py <vball.raw> <bgfun03.gif> <out.raw> [preview.png]
"""
import math
import sys

from PIL import Image, ImageDraw

S = 16


def from_vball(path):
    d = open(path, "rb").read()
    im = Image.new("RGBA", (S, S))
    for i in range(S * S):
        r, g, b, a = d[i * 4:i * 4 + 4]
        im.putpixel((i % S, i // S), (r, g, b, 255 if a == 0 else 0))
    return im


def from_gif(path):
    im = Image.open(path).convert("RGBA").resize((S, S), Image.LANCZOS)
    # Hard edge: VMBalls has no blending
    alpha = Image.eval(im.getchannel("A"), lambda a: 255 if a >= 128 else 0)
    return Image.merge("RGBA", im.split()[:3] + (alpha,))


def shaded_ball(rgb):
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    c = (S - 1) / 2.0
    for y in range(S):
        for x in range(S):
            dx, dy = x - c, y - c
            if dx * dx + dy * dy > (S / 2.0 - 0.3) ** 2:
                continue
            # Light from the top left
            hx, hy = x - (c - 3), y - (c - 3)
            k = max(0.25, 1.0 - math.sqrt(hx * hx + hy * hy) / 13.0)
            spec = max(0.0, 1.0 - math.sqrt(hx * hx + hy * hy) / 3.0)
            col = tuple(min(255, int(v * k + 255 * spec * 0.8)) for v in rgb)
            im.putpixel((x, y), col + (255,))
    return im


def polygon_sprite(points, rgb, outline=None):
    big = Image.new("RGBA", (S * 4, S * 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.polygon([(x * 4, y * 4) for x, y in points], fill=rgb + (255,), outline=(outline or rgb) + (255,))
    im = big.resize((S, S), Image.LANCZOS)
    return Image.merge("RGBA", im.split()[:3] + (Image.eval(im.getchannel("A"), lambda a: 255 if a >= 128 else 0),))


def star():
    pts = []
    for i in range(10):
        r = 7.8 if i % 2 == 0 else 3.4
        a = -math.pi / 2 + i * math.pi / 5
        pts.append((8 + r * math.cos(a), 8 + r * math.sin(a)))
    return polygon_sprite(pts, (255, 230, 0))


def diamond():
    return polygon_sprite([(8, 0.5), (15.5, 8), (8, 15.5), (0.5, 8)], (0, 220, 255))


def ring():
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    c = (S - 1) / 2.0
    for y in range(S):
        for x in range(S):
            r = math.hypot(x - c, y - c)
            if 4.2 <= r <= 7.7:
                im.putpixel((x, y), (255, 0, 255, 255))
    return im


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    sprites = [
        from_vball(sys.argv[1]),
        from_gif(sys.argv[2]),
        shaded_ball((255, 40, 40)),
        shaded_ball((40, 255, 40)),
        shaded_ball((60, 90, 255)),
        star(),
        diamond(),
        ring(),
    ]
    out = bytearray()
    for im in sprites:
        for y in range(S):
            for x in range(S):
                r, g, b, a = im.getpixel((x, y))
                if a < 128:
                    out += bytes((0, 0, 0, 0xff))
                else:
                    out += bytes((r, g, b, 0))
    open(sys.argv[3], "wb").write(out)
    print(f"{len(sprites)} sprites, {len(out)} bytes")

    if len(sys.argv) > 4:
        sheet = Image.new("RGB", (S * len(sprites) * 4 + 4 * len(sprites), S * 4), (40, 40, 40))
        for i, im in enumerate(sprites):
            bg = Image.new("RGBA", (S, S), (40, 40, 40, 255))
            bg.alpha_composite(im)
            sheet.paste(bg.convert("RGB").resize((S * 4, S * 4), Image.NEAREST), (i * (S * 4 + 4), 0))
        sheet.save(sys.argv[4])
        print("preview", sys.argv[4])


if __name__ == "__main__":
    main()
