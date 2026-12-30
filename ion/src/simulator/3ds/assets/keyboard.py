#!/usr/bin/env python3
"""Generates the touch keyboard shown on the bottom screen of the 3DS.

The layout below is the single source for both the picture and the touch areas:
  - keyboard_layout.h: the area of each key, used by keyboard.cpp
  - keyboard_image.h: the picture, used by display.cpp
  - assets/keyboard.png: the same picture, for reference only

This is not run by the build. After changing the layout, run:
  python3 ion/src/simulator/3ds/assets/keyboard.py
It needs Pillow and the DejaVu fonts (fonts-dejavu-core and fonts-dejavu-extra).
"""

import os
from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 320, 240
CELL = 40
GAP = 1  # Around the picture of each key. The touch areas have no gaps.
SCALE = 8  # Icons are drawn larger, then reduced

FONT_DIR = os.environ.get("DEJAVU_DIR", "/usr/share/fonts/truetype/dejavu")

SMALL_FONT = "DejaVuSansCondensed-Bold.ttf"

BACKGROUND = (128, 128, 128)
SHIFT = (190, 0, 20)
ALPHA = (84, 84, 84)
BLACK = (0, 0, 0)

# Kind of key: (background, text). The backgrounds go from white to a medium
# gray, light enough for the gray alpha labels.
NUMBER = ((255, 255, 255), BLACK)
FUNCTION = ((228, 228, 228), BLACK)
OPERATOR = ((206, 206, 206), BLACK)
NAVIGATION = ((180, 180, 180), BLACK)
SHIFT_KEY = ((228, 228, 228), SHIFT)
ALPHA_KEY = ((228, 228, 228), ALPHA)
POWER_KEY = ((156, 156, 156), BLACK)

# Ion key, kind, label, shift label, alpha label, width in cells.
# A label starting with "@" is an icon.
ROWS = [
  [("OnOff", POWER_KEY, "@power"), ("Home", NAVIGATION, "@home"),
   ("LeftParenthesis", OPERATOR, "(", "", "P"), ("RightParenthesis", OPERATOR, ")", "", "Q"),
   ("Back", NAVIGATION, "@back"), ("Up", NAVIGATION, "@up"), ("OK", NAVIGATION, "OK"),
   ("Backspace", FUNCTION, "@backspace", "clear", "%")],
  [("Seven", NUMBER, "7", "", "M"), ("Eight", NUMBER, "8", "", "N"), ("Nine", NUMBER, "9", "", "O"),
   ("Division", OPERATOR, "÷", "", "V"),
   ("Left", NAVIGATION, "@left"), ("Down", NAVIGATION, "@down"), ("Right", NAVIGATION, "@right"),
   ("Toolbox", FUNCTION, "@toolbox", "paste", '"')],
  [("Four", NUMBER, "4", "", "R"), ("Five", NUMBER, "5", "", "S"), ("Six", NUMBER, "6", "", "T"),
   ("Multiplication", OPERATOR, "×", "", "U"),
   ("Shift", SHIFT_KEY, "shift"), ("Alpha", ALPHA_KEY, "alpha", "LOCK"),
   ("XNT", FUNCTION, "x,n,t", "cut", ":"), ("Var", FUNCTION, "var", "copy", ";")],
  [("One", NUMBER, "1", "", "W"), ("Two", NUMBER, "2", "", "X"), ("Three", NUMBER, "3", "", "Y"),
   ("Minus", OPERATOR, "−", "", "@space"),
   ("Sqrt", FUNCTION, "@sqrt", "<", "K"), ("Square", FUNCTION, "x^2", ">", "L"),
   ("Comma", FUNCTION, ",", "_", "E"), ("Power", FUNCTION, "x^y", "sto→", "F")],
  [("Zero", NUMBER, "0", "", "?"), ("Dot", NUMBER, ".", "", "!"), ("EE", NUMBER, "×10^x", "", "\\"),
   ("Plus", OPERATOR, "+", "", "Z"),
   ("Exp", FUNCTION, "e^x", "[", "A"), ("Ln", FUNCTION, "ln", "]", "B"),
   ("Log", FUNCTION, "log", "{", "C"), ("Imaginary", FUNCTION, "i", "}", "D")],
  [("Ans", OPERATOR, "Ans", "", "@at", 2), ("EXE", NAVIGATION, "EXE", "", "", 2),
   ("Sine", FUNCTION, "sin", "asin", "G"), ("Cosine", FUNCTION, "cos", "acos", "H"),
   ("Tangent", FUNCTION, "tan", "atan", "I"), ("Pi", FUNCTION, "π", "=", "J")],
]


def font(size, name="DejaVuSans-Bold.ttf"):
  return ImageFont.truetype(os.path.join(FONT_DIR, name), size)


def ink(text, f):
  return f.getbbox(text, anchor="ls")


def icon(name, size, color):
  """Returns a picture of size x size pixels."""
  s = size * SCALE
  image = Image.new("RGBA", (s, s), color + (0,))
  d = ImageDraw.Draw(image)
  u = s / 20  # Icons are described in a 20 x 20 square
  w = round(2.4 * u)
  p = lambda *points: [(x * u, y * u) for x, y in points]
  line = lambda *points: d.line(p(*points), fill=color, width=w, joint="curve")
  if name in ("up", "down", "left", "right"):
    d.polygon(p((10, 3), (18, 16), (2, 16)), fill=color)
    image = image.rotate({"up": 0, "left": 90, "down": 180, "right": 270}[name])
  elif name == "power":
    d.arc(p((2.5, 3.5), (17.5, 18.5)), -55, 235, fill=color, width=w)
    line((10, 1), (10, 10))
  elif name == "home":
    d.polygon(p((10, 1), (19, 10), (16.5, 10), (16.5, 18.5), (3.5, 18.5), (3.5, 10), (1, 10)), fill=color)
    d.rectangle(p((8, 12), (12, 18.5)), fill=(0, 0, 0, 0))
  elif name == "back":
    line((5, 6), (13, 6))
    d.arc(p((8, 4.8), (18, 16.2)), -90, 90, fill=color, width=w)
    line((13, 15), (4, 15))
    d.polygon(p((1, 6), (8, 0.5), (8, 11.5)), fill=color)
  elif name == "backspace":
    d.polygon(p((0, 10), (6, 3), (20, 3), (20, 17), (6, 17)), fill=color)
    for a, b in (((8.5, 6.5), (15.5, 13.5)), ((15.5, 6.5), (8.5, 13.5))):
      d.line(p(a, b), fill=(0, 0, 0, 0), width=w)
  elif name == "toolbox":
    d.rounded_rectangle(p((6, 2.5), (14, 9)), radius=1.5 * u, outline=color, width=round(2 * u))
    d.rounded_rectangle(p((0.5, 6), (19.5, 18)), radius=2 * u, fill=color)
    d.rectangle(p((0.5, 11), (19.5, 12.4)), fill=(0, 0, 0, 0))
    d.rectangle(p((8, 10), (12, 14)), fill=color)
  elif name == "sqrt":
    line((0.5, 11), (3.5, 10), (7.5, 17.5), (11, 3.5), (20, 3.5))
  elif name == "shift":
    d.polygon(p((10, 1.5), (19, 11), (14, 11), (14, 18.5), (6, 18.5), (6, 11), (1, 11)), fill=color)
  elif name == "enter":
    line((18, 3), (18, 12), (6, 12))
    d.polygon(p((0.5, 12), (8, 6), (8, 18)), fill=color)
  elif name == "space":
    line((1, 8), (1, 14), (19, 14), (19, 8))
  elif name == "calculator":
    d.rounded_rectangle(p((3, 0.5), (17, 19.5)), radius=2 * u, fill=color)
    d.rectangle(p((5.5, 3), (14.5, 7)), fill=(0, 0, 0, 0))
    for x in (5.5, 8.8, 12.1):
      for y in (9.2, 12.4, 15.6):
        d.rectangle(p((x, y), (x + 2.4, y + 2.1)), fill=(0, 0, 0, 0))
  else:
    raise ValueError(name)
  return image.resize((size, size), Image.LANCZOS)


def draw_label(image, d, label, box, color, common_baseline=False):
  """Draws the main label in the middle of box.

  With common_baseline, small letters and symbols are not centered one by one."""
  x0, y0, x1, y1 = box
  cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
  if label.startswith("@") and len(label) > 1:
    size = 20
    picture = icon(label[1:], size, color)
    image.paste(picture, (round(cx - size / 2), round(cy - size / 2)), picture)
    return
  base, _, exponent = label.partition("^") if len(label) > 1 else (label, "", "")
  for size in range(22 if len(label) == 1 else 17, 8, -1):
    f = font(size)
    small = font(max(10, round(size * 0.7)))
    bounds = ink(base, f)
    width = bounds[2] - bounds[0]
    if exponent:
      width += 1 + ink(exponent, small)[2]
    if width <= x1 - x0 - 3:
      break
  # Letters sit on a common baseline, symbols are centered
  reference = ink(base if not common_baseline and len(base) == 1 and base not in "xei,.π" else "0", f)
  baseline = round(cy - (reference[1] + reference[3]) / 2) + (2 if exponent else 0)
  x = round(cx - width / 2)
  d.text((x - bounds[0], baseline), base, font=f, fill=color, anchor="ls")
  if exponent:
    d.text((x - bounds[0] + bounds[2] + 1, baseline - round(size * 0.45)), exponent, font=small, fill=color, anchor="ls")


def draw_key(image, d, x, y, width, kind, label, shift="", alpha="", common_baseline=False):
  background, color = kind
  x0, y0, x1, y1 = x + GAP, y + GAP, x + width - GAP - 1, y + CELL - GAP - 1
  d.rounded_rectangle((x0, y0, x1, y1), radius=4, fill=background)
  has_secondary = shift or alpha
  if has_secondary:
    baseline = y0 + 11
    alpha_left = x1
    if alpha == "@space":
      d.line([(x1 - 10, baseline - 4), (x1 - 10, baseline - 1), (x1 - 3, baseline - 1), (x1 - 3, baseline - 4)], fill=ALPHA, width=2)
    elif alpha:
      alpha = "@" if alpha == "@at" else alpha
      f = font(10 if alpha == "%" else 11, SMALL_FONT)
      alpha_left = x1 - 1 - ink(alpha, f)[2]
      d.text((alpha_left, baseline), alpha, font=f, fill=ALPHA, anchor="ls")
    if shift == "LOCK":
      d.text(((x0 + x1 + 1) // 2, baseline), shift, font=font(10, SMALL_FONT), fill=color, anchor="ms")
    elif shift:
      for size in range(10 if len(shift) > 1 else 12, 7, -1):
        f = font(size, SMALL_FONT)
        if x0 + 2 + ink(shift, f)[2] - ink(shift, f)[0] < alpha_left:
          break
      d.text((x0 + 2 - ink(shift, f)[0], baseline), shift, font=f, fill=SHIFT, anchor="ls")
  draw_label(image, d, label, (x0, y0 + (13 if has_secondary else 0), x1 + 1, y1), color, common_baseline)


def main():
  image = Image.new("RGB", (WIDTH, HEIGHT), BACKGROUND)
  d = ImageDraw.Draw(image)
  areas = []
  for row, keys in enumerate(ROWS):
    x = 0
    for key in keys:
      name, kind, label, shift, alpha, cells = key + ("", "", 1)[len(key) - 3:]
      draw_key(image, d, x, row * CELL, cells * CELL, kind, label, shift, alpha)
      areas.append((x, row * CELL, cells * CELL, CELL, name))
      x += cells * CELL
    assert x == WIDTH
  assert len(ROWS) * CELL == HEIGHT
  assert len(areas) == len(set(a[4] for a in areas)) == 46

  assets = os.path.dirname(os.path.abspath(__file__))
  image.save(os.path.join(assets, "keyboard.png"))

  notice = "// Generated by assets/keyboard.py, do not edit\n\n"
  with open(os.path.join(assets, "..", "keyboard_layout.h"), "w") as f:
    f.write(notice)
    f.write("#ifndef ION_SIMULATOR_KEYBOARD_LAYOUT_H\n#define ION_SIMULATOR_KEYBOARD_LAYOUT_H\n\n")
    f.write("#include <ion/keyboard.h>\n#include <stdint.h>\n\n")
    f.write("struct KeyArea {\n  uint16_t x;\n  uint16_t y;\n  uint16_t width;\n  uint16_t height;\n  Ion::Keyboard::Key key;\n};\n\n")
    f.write("constexpr KeyArea k_keyAreas[] = {\n")
    for a in areas:
      f.write("  {%3d, %3d, %2d, %2d, Ion::Keyboard::Key::%s},\n" % a)
    f.write("};\n\n")
    f.write("static_assert(sizeof(k_keyAreas) / sizeof(KeyArea) == Ion::Keyboard::NumberOfValidKeys, \"Some keys are missing\");\n\n#endif\n")

  # The bottom screen is stored column by column, from bottom to top, in BGR
  data = image.transpose(Image.ROTATE_270).tobytes("raw", "BGR")
  with open(os.path.join(assets, "..", "keyboard_image.h"), "w") as f:
    f.write(notice)
    f.write("#ifndef ION_SIMULATOR_KEYBOARD_IMAGE_H\n#define ION_SIMULATOR_KEYBOARD_IMAGE_H\n\n")
    f.write("constexpr unsigned char k_keyboardImage[%d] = {\n" % len(data))
    for i in range(0, len(data), 24):
      f.write(",".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write("};\n\n#endif\n")


if __name__ == "__main__":
  main()
