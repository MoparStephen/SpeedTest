"""Make the colour test card for VMBalls: 360x240 RGBA raw (for rgb2ycrcb -a2) plus
a JSON list of patches with their expected RGB (for ycc2png.py --card) and a PNG to
compare the TV picture against.

Layout (the top 56 lines stay black: the debug panel sits there):
  y  60-115  75% colour bars: white yellow cyan green magenta red blue
  y 120-199  red, green, blue and grey ramps, 16 steps 0..255
  y 204-227  full red green blue cyan magenta yellow white black

usage: python mktestcard.py <out.raw> <out.json> [preview.png]
"""
import json
import sys

W, H = 360, 240
X0 = 24


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    img = [[(0, 0, 0)] * W for _ in range(H)]
    patches = []

    def patch(name, rgb, x0, y0, x1, y1):
        for y in range(y0, y1):
            for x in range(x0, x1):
                img[y][x] = rgb
        patches.append({"name": name, "rgb": list(rgb), "rect": [x0, y0, x1, y1]})

    v = 191
    bars = [("white75", (v, v, v)), ("yellow75", (v, v, 0)), ("cyan75", (0, v, v)), ("green75", (0, v, 0)),
            ("magenta75", (v, 0, v)), ("red75", (v, 0, 0)), ("blue75", (0, 0, v))]
    for i, (n, c) in enumerate(bars):
        patch(n, c, X0 + i * 44, 60, X0 + i * 44 + 44, 116)

    for row, (n, m) in enumerate([("r", (1, 0, 0)), ("g", (0, 1, 0)), ("b", (0, 0, 1)), ("grey", (1, 1, 1))]):
        for s in range(16):
            lv = s * 17
            patch(f"{n}{lv}", tuple(lv * k for k in m), X0 + s * 19, 120 + row * 20, X0 + s * 19 + 19, 140 + row * 20)

    full = [("red", (255, 0, 0)), ("green", (0, 255, 0)), ("blue", (0, 0, 255)), ("cyan", (0, 255, 255)),
            ("magenta", (255, 0, 255)), ("yellow", (255, 255, 0)), ("white", (255, 255, 255)), ("black", (0, 0, 0))]
    for i, (n, c) in enumerate(full):
        patch(n, c, X0 + i * 39, 204, X0 + i * 39 + 39, 228)

    out = bytearray()
    for y in range(H):
        for x in range(W):
            out += bytes(img[y][x]) + b"\0"
    open(sys.argv[1], "wb").write(out)
    json.dump(patches, open(sys.argv[2], "w"), indent=1)
    print(f"{len(patches)} patches")

    if len(sys.argv) > 3:
        from PIL import Image
        Image.frombytes("RGBA", (W, H), bytes(out)).convert("RGB").resize((W * 2, H * 2), Image.NEAREST).save(sys.argv[3])
        print("preview", sys.argv[3])


if __name__ == "__main__":
    main()
