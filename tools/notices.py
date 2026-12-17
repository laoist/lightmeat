# SPDX-License-Identifier: GPL-3.0-or-later

"""Fails if THIRD-PARTY-NOTICES.md is no longer about what the firmware and the
simulator are built from. That file lists every part of the two that is not
the project's own, with the notice each asks to go with a built copy, and it
was written by reading each part at one version. It fails if:

- a version pinned in platformio.ini, or the Emscripten version pinned in the
  Simulator workflow, is not written in the notices as it is pinned. A raised
  version brings other code, and maybe other terms: the list is looked at
  again (CONTRIBUTING.md, "Raising a version");
- lib/ or src/ names a font of the screen library's that the notices do not,
  or the notices name one that nothing uses. Each font has terms of its own;
- the commit of the Arduino core whose source the Release workflow attaches
  to a release, or the hash it checks that file against, is not the one the
  notices name. The core's licence asks for its source to be offered with the
  firmware, and it has to be the source of the core that is in it;
- with `built`: the firmware links a library the notices do not name, or the
  notices name one it does not link; or, of a library the notices name piece
  by piece, as `libxt_hal.a(windowspill_asm.o)`, it links other pieces than
  those. This reads the linker's own list of what it placed, so it stays true
  whatever a later change brings in. And it fails if the core PlatformIO
  compiled is not at the commit whose source a release attaches. Run it after
  `pio run`, as tools/radio.py is.

  python3 tools/notices.py        checks the versions, the fonts and the core's source.
                                  tools/check.sh runs this.
  python3 tools/notices.py built  checks the built firmware too. tools/check.sh --all and
                                  the Firmware workflow run this, after the board build.
  python3 tools/notices.py test   the self-test, which tools/check.sh runs too.

It cannot tell that a notice is the right one: that is read, by a person, from
the part's own files (docs/research/third-party.md says how).
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
NOTICES = "THIRD-PARTY-NOTICES.md"
MAP = ".pio/build/xiao/firmware.map"
RELEASE = ".github/workflows/release.yml"
# The core as PlatformIO installed it says which commit it was made from.
STAMP = "~/.platformio/packages/framework-arduinoespressif32/cores/esp32/core_version.h"
LIBRARY = r"lib[A-Za-z0-9_+]+\.a"
FONT = r"u8g2_font_\w+"


def pins(platformio, simulator):
    """Each version the build pins, written as its file has it."""
    settings = "\n".join(line for line in platformio.splitlines() if not line.lstrip().startswith((";", "#")))
    found = set(re.findall(r"[\w/-]+@\d[\w.+-]*", settings))
    emscripten = re.search(r"setup-emsdk@.*?\n\s*with:\s*\n\s*(version: \S+)", simulator)
    if emscripten:
        found.add(emscripten[1])
    return found


def offered(release):
    """The commit of the Arduino core whose source a release attaches, and the
    hash that file is checked against, as the Release workflow has them. None
    for one that is not there as a whole commit or a whole hash."""
    wanted = (("CORE_COMMIT", 40), ("CORE_SHA256", 64))
    found = [re.search(r"^\s*%s: ([0-9a-f]{%d})\s*$" % each, release, re.M) for each in wanted]
    return tuple(each and each[1] for each in found)


def linked(linker_map, own):
    """The libraries the linker placed something from, less the project's own,
    each with the pieces of it that were placed. A line of the map that gives
    an address and a size and then a member of a library is something placed.
    What was dropped, and what is only for a debugger, is at address nought."""
    found = {}
    placed = r"0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+\S*?(%s)\(([^)\s]+)\)" % LIBRARY
    for address, size, library, member in re.findall(placed, linker_map):
        if int(address, 16) and int(size, 16) and library not in own:
            found.setdefault(library, set()).add(member)
    return found


def problems(notices, pinned, fonts, core, libraries=None, compiled=None):
    """What is wrong. `libraries` is what linked() found, and `compiled` the
    commit the installed core says it is; both are None where the built
    firmware is not being judged."""
    found = []
    for pin in sorted(pinned):
        if "`%s`" % pin not in notices:
            found.append("the build pins %s, and %s is not written for that: read the part again at "
                         'that version and bring the notices up to date (CONTRIBUTING.md, "Raising a '
                         'version")' % (pin, NOTICES))
    named = set(re.findall(FONT, notices))
    for font in sorted(fonts - named):
        found.append("the meter uses the font %s, and %s does not give its terms. Each of the screen "
                     "library's fonts has its own" % (font, NOTICES))
    for font in sorted(named - fonts):
        found.append("%s gives the terms of the font %s, which nothing in lib/ or src/ uses" % (NOTICES, font))
    commit, sha256 = core
    if not (commit and sha256):
        found.append("%s does not give CORE_COMMIT as 40 and CORE_SHA256 as 64 hex digits, each alone on its line: "
                     "a release attaches the Arduino core's source at that commit, checked against that hash" % RELEASE)
    else:
        for what, value in (("the Arduino core's source at the commit", commit), ("a file whose SHA-256 is", sha256)):
            if "`%s`" % value not in notices:
                found.append("a release attaches %s %s, which is not what %s names" % (what, value, NOTICES))
        if compiled and not commit.startswith(compiled):
            found.append("the Arduino core that was compiled says it is commit %s, and a release attaches the "
                         "source of %s: offer the source of the core that is in the firmware" % (compiled, commit))
    if libraries is not None:
        named = set(re.findall(LIBRARY, notices))
        for library in sorted(set(libraries) - named):
            found.append("the firmware links %s, and %s does not name it: find what brought it in, read its "
                         "licence, and add it" % (library, NOTICES))
        for library in sorted(named - set(libraries)):
            found.append("%s names %s, which the firmware does not link" % (NOTICES, library))
        pieces = {}
        for library, member in re.findall(r"(%s)\(([^)\s`]+)\)" % LIBRARY, notices):
            pieces.setdefault(library, set()).add(member)
        for library in sorted(set(pieces) & set(libraries)):
            for member in sorted(libraries[library] ^ pieces[library]):
                found.append("of %s the firmware links %s, and %s names %s: %s is not in both. The notices tie "
                             "each piece of that library to its source" % (
                                 library, ", ".join(sorted(libraries[library])), NOTICES,
                                 ", ".join(sorted(pieces[library])), member))
    return found


def test():
    """The pins are read as they are written, the map as the linker writes it, and each fault is found."""
    platformio = ("; a comment with an@1.0 in it\n[env]\nlib_deps = olikraus/U8g2@2.36.18\n"
                  "platform = espressif32@9.0.0\nplatform_packages =\n  platformio/tool-esptool@2.50400.0\n")
    simulator = ("      - uses: mymindstorm/setup-emsdk@4528d102  # v16\n        with:\n"
                 "          version: 7.0.5  # exact\n      - uses: actions/setup-python@6d4fd22b  # v7.1.0\n"
                 "        with:\n          python-version: '3.14'\n")
    pinned = pins(platformio, simulator)
    assert pinned == {"olikraus/U8g2@2.36.18", "espressif32@9.0.0", "platformio/tool-esptool@2.50400.0",
                      "version: 7.0.5"}, pinned

    linker_map = ("Archive member included to satisfy reference by file (symbol)\n\n"
                  "/p/lib/libnever.a(a.o)\n                              /p/lib/libc.a(b.o) (never)\n"
                  "Discarded input sections\n\n"
                  " .text.gone     0x00000000       0x1c /p/lib/libdropped.a(gone.c.obj)\n"
                  "Linker script and memory map\n\n"
                  " .text.kept     0x42001000       0x1c /p/lib/libfreertos.a(tasks.c.obj)\n"
                  " .text.a_long_name_that_wraps\n"
                  "                0x42001020       0x08 /t/esp32s3/no-rtti/libstdc++.a(eh.o)\n"
                  " .rodata.own    0x3c000000       0x10 .pio/build/xiao/libe98/libmeter.a(meter.cpp.o)\n"
                  " .text.empty    0x42001030        0x0 /p/lib/libempty.a(none.c.obj)\n"
                  " .debug_info    0x00000000      0x9a0 /p/lib/libdebug.a(only.c.obj)\n")
    libraries = linked(linker_map, {"libmeter.a"})
    assert libraries == {"libfreertos.a": {"tasks.c.obj"}, "libstdc++.a": {"eh.o"}}, libraries

    commit, sha256 = "c0ffee" + "0" * 34, "5a" * 32
    core = (commit, sha256)
    assert offered("    env:\n      CORE_COMMIT: %s\n      CORE_SHA256: %s\n" % core) == core
    # Only a whole commit and a whole hash, each alone on its line: a branch or a tag can move.
    assert offered("      CORE_COMMIT: main\n      CORE_SHA256: %s  # of the file\n" % sha256) == (None, None)

    notices = ("| `platformio.ini` | `olikraus/U8g2@2.36.18` |\n| `platformio.ini` | `espressif32@9.0.0` |\n"
               "| `platformio.ini` | `platformio/tool-esptool@2.50400.0` |\n| the workflow | `version: 7.0.5` |\n"
               "The large font, `u8g2_font_helvB18_tf`.\n`libfreertos.a(tasks.c.obj)`, `libstdc++.a`\n"
               "The core at `%s`, in a file whose SHA-256 is `%s`.\n" % core)
    fonts = {"u8g2_font_helvB18_tf"}
    assert problems(notices, pinned, fonts, core, libraries, "c0ffee") == []
    # Asked without `built`, the libraries and the compiled core are not judged.
    assert problems(notices, pinned, fonts, core) == []
    more = dict(libraries, **{"libnet80211.a": {"x.o"}})
    pieces = dict(libraries, **{"libfreertos.a": {"tasks.c.obj", "queue.c.obj"}})
    faults = [
        (pinned - {"espressif32@9.0.0"} | {"espressif32@9.1.0"}, fonts, core, libraries, "c0ffee", "pins espressif32@9.1.0"),
        (pinned - {"version: 7.0.5"} | {"version: 7.0.6"}, fonts, core, libraries, "c0ffee", "pins version: 7.0.6"),
        (pinned, fonts | {"u8g2_font_unifont_t_symbols"}, core, libraries, "c0ffee", "uses the font u8g2_font_unifont_t_symbols"),
        (pinned, set(), core, libraries, "c0ffee", "the font u8g2_font_helvB18_tf, which nothing"),
        (pinned, fonts, ("d" * 40, sha256), libraries, None, "at the commit " + "d" * 40),
        (pinned, fonts, (commit, "6b" * 32), libraries, None, "a file whose SHA-256 is " + "6b" * 32),
        (pinned, fonts, (None, sha256), libraries, None, "does not give CORE_COMMIT"),
        (pinned, fonts, core, libraries, "decaf000", "says it is commit decaf000"),
        (pinned, fonts, core, more, "c0ffee", "links libnet80211.a"),
        (pinned, fonts, core, {"libfreertos.a": {"tasks.c.obj"}}, "c0ffee", "names libstdc++.a, which the firmware does not link"),
        (pinned, fonts, core, pieces, "c0ffee", "queue.c.obj is not in both"),
    ]
    for pinned_now, fonts_now, core_now, libraries_now, compiled_now, why in faults:
        found = problems(notices, pinned_now, fonts_now, core_now, libraries_now, compiled_now)
        assert len(found) == 1 and why in found[0], "expected %r, got %r" % (why, found)


if __name__ == "__main__":
    if sys.argv[1:] == ["test"]:
        sys.exit(test())
    pinned = pins((ROOT / "platformio.ini").read_text(), (ROOT / ".github/workflows/simulator.yml").read_text())
    if not any(pin.startswith("version: ") for pin in pinned):
        sys.exit("notices: the Emscripten version was not found in the Simulator workflow, so the pins cannot be trusted")
    sources = [path for folder in ("lib", "src") for path in (ROOT / folder).rglob("*") if path.suffix in (".cpp", ".h")]
    fonts = {font for path in sources for font in re.findall(FONT, path.read_text())}
    core = offered((ROOT / RELEASE).read_text())
    libraries = compiled = None
    if sys.argv[1:] == ["built"]:
        stamp = pathlib.Path(STAMP).expanduser()
        if not (ROOT / MAP).is_file() or not stamp.is_file():
            sys.exit("notices: build the firmware first, with `pio run -e xiao`")
        compiled = re.search(r"ARDUINO_ESP32_GIT_VER 0x([0-9a-f]+)", stamp.read_text())
        if not compiled:
            sys.exit("notices: %s does not say which commit the installed core is" % STAMP)
        compiled = compiled[1]
        own = {"lib%s.a" % folder.name for folder in (ROOT / "lib").iterdir() if folder.is_dir()}
        libraries = linked((ROOT / MAP).read_text(errors="replace"), own)
        if "libfreertos.a" not in libraries:
            sys.exit("notices: libfreertos.a is not among what %s says was linked, so the list cannot be trusted" % MAP)
    found = problems((ROOT / NOTICES).read_text(), pinned, fonts, core, libraries, compiled)
    for fault in found:
        print("notices: " + fault)
    if not found:
        print("notices: %s is for the versions pinned, the fonts used and the core's source a release attaches%s"
              % (NOTICES, ", and names each of the %d libraries the firmware links" % len(libraries)
                 if libraries is not None else ""))
    sys.exit(1 if found else 0)
