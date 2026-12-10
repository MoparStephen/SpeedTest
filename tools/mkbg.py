"""Make the VMBalls background (bg_picture.raw) from the 800x600 source picture.

The source is 4:3, the shape of the TV screen, so it fills all 360x240 pixels. It is
scaled in linear light, so fine bright specks keep their brightness, then sharpened a
little. The colours are not changed. The caption is drawn afterwards at the final size:
scaling small text is what garbled it in the original 2001 art (art/vmlogo_orig.raw).

usage: python mkbg.py <source image> <out.raw> [preview.png]
  e.g. python tools/mkbg.py art/BGNEON.bmp bg_picture.raw art/bg_preview.png
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 360, 240
CAPTION = "Background by Stephen Anderson"
FONT, FONT_SIZE = "verdanab.ttf", 11    # A Windows font
BASELINE = 212                          # Inside the TV's safe area (the bottom 10% may be cropped)
TEXT_RGB, OUTLINE_RGB = (255, 255, 255), (0, 0, 0)
SHARPEN = 40                            # Unsharp mask, percent


def scale(img):
    """Resize to W x H in linear light (sRGB curve)."""
    v = np.asarray(img, np.float32) / 255
    v = np.where(v <= 0.04045, v / 12.92, ((v + 0.055) / 1.055) ** 2.4).astype(np.float32)
    v = np.stack([np.asarray(Image.fromarray(v[..., c]).resize((W, H), Image.LANCZOS))
                  for c in range(3)], axis=2).clip(0, 1)
    v = np.where(v <= 0.0031308, v * 12.92, 1.055 * v ** (1 / 2.4) - 0.055)
    return Image.fromarray((v * 255).round().astype(np.uint8))

"""
def caption(img):
    draw = ImageDraw.Draw(img)
    draw.fontmode = "1"                 # No antialiasing: whole pixels stay crisp
    font = ImageFont.truetype(FONT, FONT_SIZE)
    x = (W - round(draw.textlength(CAPTION, font=font))) // 2
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            draw.text((x + dx, BASELINE + dy), CAPTION, OUTLINE_RGB, font, anchor="ls")
    draw.text((x, BASELINE), CAPTION, TEXT_RGB, font, anchor="ls")
"""

def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    img = scale(Image.open(sys.argv[1]).convert("RGB"))
    img = img.filter(ImageFilter.UnsharpMask(radius=1, percent=SHARPEN, threshold=0))
    """ caption(img) """

    rgba = img.copy()
    rgba.putalpha(0)
    open(sys.argv[2], "wb").write(rgba.tobytes())
    print("wrote", sys.argv[2])
    if len(sys.argv) > 3:
        img.resize((W * 2, H * 2), Image.NEAREST).save(sys.argv[3])
        print("preview", sys.argv[3])


if __name__ == "__main__":
    main()
