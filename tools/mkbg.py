"""Make the VMBalls background with a black surround.

The original art (VMBalls3 vmlogo.raw, 360x240 RGBA) is the neon picture on a
magenta -> white gradient with a soft drop shadow.  Every surround pixel is the
gradient colour of its row, (255, g(y), 255), darkened by the shadow by some
factor.  So outside the picture rectangle a pixel with R ~= B and G ~= R * g(y) / 255
is surround, and becomes black.  The blue "Background by Stephen Anderson"
caption does not match and is kept.

usage: python mkbg.py <vmlogo.raw> <out.raw> [preview.png]
"""
import sys

W, H = 360, 240


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    d = bytearray(open(sys.argv[1], "rb").read())
    assert len(d) == W * H * 4, len(d)

    def px(x, y):
        i = (y * W + x) * 4
        return d[i], d[i + 1], d[i + 2]

    grad = [px(0, y)[1] for y in range(H)]          # Column 0 is surround on every row

    def is_surround(x, y):
        r, g, b = px(x, y)
        if abs(r - b) > 3 or r == 0:
            return False
        return abs(g - r * grad[y] / 255.0) <= 6

    # The picture rectangle: the bounding box of non-surround pixels in the rows
    # above the shadow (the shadow and caption start under the picture)
    top = next(y for y in range(H) if any(not is_surround(x, y) for x in range(W)))
    xs = [x for x in range(W) if not is_surround(x, top + 10)]
    left, right = min(xs), max(xs)
    bottom = top
    while bottom + 1 < H and not is_surround(left + 2, bottom + 1):
        bottom += 1
    print(f"picture x {left}..{right}, y {top}..{bottom}")

    changed = 0
    for y in range(H):
        for x in range(W):
            if left <= x <= right and top <= y <= bottom:
                continue
            if is_surround(x, y):
                i = (y * W + x) * 4
                d[i:i + 3] = b"\0\0\0"
                changed += 1
    print(f"{changed} surround pixels made black")
    open(sys.argv[2], "wb").write(d)

    if len(sys.argv) > 3:
        from PIL import Image
        Image.frombytes("RGBA", (W, H), bytes(d)).convert("RGB").resize((W * 2, H * 2)).save(sys.argv[3])
        print("preview", sys.argv[3])


if __name__ == "__main__":
    main()
