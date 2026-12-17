# SPDX-License-Identifier: GPL-3.0-or-later
#
# This file holds the lightmeat mark, as its shapes. The licence above is for
# the file. The name "lightmeat" and the mark are not licensed: they may be used
# to say where this work came from, and not as the name or the mark of anything
# else (README.md, "Licence").

"""The project's look, for the tools that draw its pictures. docs/brand.md says
what each colour and the mark are for.

The colours are written once, in the :root block of web/index.html, and read
from there, so the page and the pictures cannot drift apart.

  python3 tools/brand.py              writes docs/mark.svg
  python3 tools/brand.py --check      fails if a colour pair is too faint to read,
                                      the page uses a colour that is not in :root,
                                      or docs/brand.md gives a colour another value
  python3 tools/brand.py --colour bone   prints one colour, for a shell script
  python3 tools/brand.py --tone 0.3      prints the case's black, lightened that
                                         far towards the hairline colour
"""
import pathlib
import re
import sys

from licences import notice

ROOT = pathlib.Path(__file__).resolve().parent.parent
PAGE = ROOT / "web/index.html"

SANS = "system-ui, -apple-system, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif"
MONO = "ui-monospace, SFMono-Regular, Menlo, Consolas, 'Liberation Mono', monospace"


def root_block():
    page = PAGE.read_text()
    start = page.index(":root {")
    return page[start:page.index("}", start)]


def palette():
    """The page's named colours: {"bone": "#f3efe7", ...}."""
    return dict(re.findall(r"--([a-z-]+):\s*(#[0-9a-fA-F]{6})", root_block()))


def luminance(colour):
    def channel(value):
        value /= 255
        return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
    red, green, blue = (channel(int(colour[i:i + 2], 16)) for i in (1, 3, 5))
    return 0.2126 * red + 0.7152 * green + 0.0722 * blue


def ratio(one, other):
    """The contrast between two colours, as WCAG works it out: 1 to 21."""
    light, dark = sorted((luminance(one), luminance(other)), reverse=True)
    return (light + 0.05) / (dark + 0.05)


def blend(one, other, share):
    """A colour between two: `share` of the way from the first to the second."""
    mix = (round(int(one[i:i + 2], 16) * (1 - share) + int(other[i:i + 2], 16) * share) for i in (1, 3, 5))
    return "#%02x%02x%02x" % tuple(mix)


# What a drawn file that holds the mark says of it, under the line that states its licence. It is
# what the top of this file says, and the README's "Licence".
KEPT_BACK = ('This file holds the lightmeat mark. The licence above is for the file. The name "lightmeat" '
             "and the mark are not licensed: they may be used to say where this work came from, and not as "
             "the name or the mark of anything else.")

# The mark: a cut of meat with one straight cut along the top, a round bone
# where the meter has its tube, and a line of fat. In a box 96 by 96.
SLAB = "M12 30C14 20 24 15 36 16L66 20C80 22 90 32 90 46C90 66 72 82 48 82C26 82 8 62 12 30Z"
FAT = "M24 34C22 50 30 64 44 70"
FAT_WIDTH = 3
# The bone: its centre, and the radius of its outside and of its hole. At the
# size of a tab's icon it is drawn larger.
BONE = (64, 46, 12, 6)
BONE_SMALL = (62, 48, 15.5, 7)


def ring(x, y, radius):
    return "M%g %ga%g %g 0 1 0 %g 0a%g %g 0 1 0 %g 0Z" % (x - radius, y, radius, radius, 2 * radius,
                                                      radius, radius, -2 * radius)


def mark(slab, bone, small=False):
    """The mark's shapes, to go inside an <svg viewBox="0 0 96 96">. At the size
    of a tab's icon (`small`) the bone is drawn larger and the fat is left out."""
    x, y, outer, inner = BONE_SMALL if small else BONE
    shapes = '<path fill="%s" d="%s"/><path fill-rule="evenodd" fill="%s" d="%s%s"/>' % (
        slab, SLAB, bone, ring(x, y, outer), ring(x, y, inner))
    if not small:
        shapes += '<path d="%s" fill="none" stroke="%s" stroke-width="%g" stroke-linecap="round"/>' % (
            FAT, bone, FAT_WIDTH)
    return shapes


def card(screen_png):
    """The picture a shared link shows, 1280 by 640, as a page to take a picture
    of. `screen_png` is a picture of the meter's screen, as a data: address."""
    p = palette()
    return (
        '<body style="margin:0"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1280 640" width="1280" '
        'height="640" font-family="%s">' % SANS
        + '<rect width="1280" height="640" fill="%s"/>' % p["case"]
        + '<g transform="translate(92 92) scale(1.4)">%s</g>' % mark(p["pink"], p["bone"])
        + '<text x="96" y="374" font-size="104" font-weight="600" letter-spacing="-2" fill="%s">lightmeat</text>' % p["bone"]
        + '<text x="96" y="448" font-size="40" fill="%s">An open-source light meter</text>' % p["edge"]
        + '<text x="96" y="500" font-size="40" fill="%s">for film photographers.</text>' % p["edge"]
        # The screen alone, each of its dots 4 by 4: the controls are the case's to settle.
        + '<image href="%s" x="672" y="192" width="512" height="256" style="image-rendering:pixelated"/>' % screen_png
        + "</svg></body>")


def check():
    p = palette()
    # Text needs 4.5 to 1 against its ground (WCAG AA); a shape, 3 to 1.
    pairs = [
        ("case", "bone", 4.5, "body text"),
        ("soft", "bone", 4.5, "captions and notes"),
        ("pink", "bone", 4.5, "links"),
        ("white", "pink", 4.5, "the word on the reading button"),
        ("edge", "case", 4.5, "text that sits on the case"),
        ("case", "edge", 4.5, "the word on the settings button"),
        ("bone", "case", 4.5, "the name on the shared-link picture"),
        ("pink", "case", 3.0, "the reading button against the case"),
        ("lit", "glass", 4.5, "the screen"),
    ]
    faults = ["%s on %s is %.1f to 1, and %s needs %.1f" % (text, ground, ratio(p[text], p[ground]), use, needs)
              for text, ground, needs, use in pairs if ratio(p[text], p[ground]) < needs]
    # A colour written anywhere else on the page has to be one of the named ones.
    page = PAGE.read_text().replace(root_block(), "")
    for colour in sorted(set(re.findall(r"(?:#|%23)([0-9a-fA-F]{6})\b", page))):
        if "#" + colour.lower() not in p.values():
            faults.append("web/index.html uses #%s, which is not one of the colours in :root" % colour)
    # And docs/brand.md has to give each named colour the value it has here.
    guide = (ROOT / "docs/brand.md").read_text().lower()
    for name, value in p.items():
        if "| %s | `%s` |" % (name, value.lower()) not in guide and "%s, `%s`" % (name, value.lower()) not in guide:
            faults.append("docs/brand.md does not give %s as %s" % (name, value))
    for fault in faults:
        print("brand: " + fault)
    return 1 if faults else 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        sys.exit(check())
    p = palette()
    if sys.argv[1:2] == ["--colour"]:
        sys.exit(print(p[sys.argv[2]]))
    if sys.argv[1:2] == ["--tone"]:
        sys.exit(print(blend(p["case"], p["edge"], float(sys.argv[2]))))
    (ROOT / "docs/mark.svg").write_text(
        "<!-- %s\n\n%s -->\n" % (notice("docs/mark.svg"), KEPT_BACK) +
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96" width="96" height="96" role="img" '
        'aria-label="lightmeat">%s</svg>\n' % mark(p["pink"], p["bone"]))
    print("wrote docs/mark.svg")
