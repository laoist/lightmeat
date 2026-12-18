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
  `pio run`, as tools/radio.py is;
- with `simulator`: the simulator links a library the notices do not name
  under "What the simulator's page holds", or they name one there that it
  does not link. This reads the list web/build.sh has the linker write,
  .pio/build/web/sim.map, which is not published with the page. It compares
  the libraries' names and nothing else: not which files of a library are
  linked, nor how large they are. The names are Emscripten's, and another
  version of it can keep the same code in other libraries. So a library that
  is named and not linked is a fault only in a build made with the Emscripten
  the notices are for, the one GitHub pins; in a build made with another,
  this says so. A library that is linked and not named is a fault whichever
  Emscripten made the build. On GitHub a build made with any other Emscripten
  than the one pinned fails, so that the Simulator workflow never judges only
  half. Run it after web/build.sh.

  python3 tools/notices.py            checks the versions, the fonts and the core's source.
                                      tools/check.sh runs this.
  python3 tools/notices.py built      checks the built firmware too. tools/check.sh --all and
                                      the Firmware workflow run this, after the board build.
  python3 tools/notices.py simulator  checks the built simulator too. tools/check.sh --all and
                                      the Simulator workflow run this, after web/build.sh.
  python3 tools/notices.py test       the self-test, which tools/check.sh runs too.

It cannot tell that a notice is the right one: that is read, by a person, from
the part's own files (docs/research/third-party.md says how).
"""
import os
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
NOTICES = "THIRD-PARTY-NOTICES.md"
MAP = ".pio/build/xiao/firmware.map"
RELEASE = ".github/workflows/release.yml"
# The core as PlatformIO installed it says which commit it was made from, here in PlatformIO's folder.
STAMP = "packages/framework-arduinoespressif32/cores/esp32/core_version.h"
# What a message says of that folder, where something was not found in it. tools/radio.py says it too.
LOOKED_IN = "The folder looked in is the one PLATFORMIO_CORE_DIR names, or ~/.platformio where that is not set"
LIBRARY = r"lib[A-Za-z0-9_+]+\.a"
# The simulator: the heading its part of the notices is under, the linker's list of what it
# placed, and the version of the Emscripten that made it, both as web/build.sh leaves them.
SIMULATOR = "What the simulator's page holds"
SIMULATOR_MAP = ".pio/build/web/sim.map"
SIMULATOR_EMSCRIPTEN = ".pio/build/web/emscripten-version.txt"
FONT = r"u8g2_font_\w+"


def platformio_folder(environment):
    """The folder PlatformIO keeps what it installs in: the one PLATFORMIO_CORE_DIR
    names, and ~/.platformio where that is not set, or is set to nothing.
    tools/radio.py looks for the toolchain in it too."""
    return pathlib.Path(environment.get("PLATFORMIO_CORE_DIR") or "~/.platformio").expanduser()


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


def simulator_linked(linker_map):
    """The libraries the simulator's linker placed something from. Its list has
    only what it placed, each piece as the library's file, the member of it in
    brackets, a colon and what the piece is. Any file that ends in .a is a
    library, whatever its name begins with. The project's own code and the
    screen library are handed to the linker as object files, and are in none."""
    return set(re.findall(r"([^/\s(]+\.a)\([^)\s]+\):", linker_map))


def sections(notices):
    """The notices' section on the simulator, and the rest. A library's name
    does not say whose it is: the firmware's libc.a is newlib and the
    simulator's is musl. So each build is held to the names in its own."""
    before, _, after = notices.partition("## %s\n" % SIMULATOR)
    simulator, heading, rest = after.partition("\n## ")
    return simulator, before + heading + rest


def made_by_pinned(pinned, emscripten):
    """Whether the simulator was made by the Emscripten that is pinned. One
    built from Emscripten's own source gives its version with -git after it."""
    return "version: " + emscripten.split("-")[0] in pinned


def problems(notices, pinned, fonts, core, libraries=None, compiled=None, simulator=None, emscripten=""):
    """What is wrong. `libraries` is what linked() found, and `compiled` the
    commit the installed core says it is; both are None where the built
    firmware is not being judged. `simulator` is what simulator_linked() found,
    and `emscripten` the version that made the simulator; the first is None
    where the built simulator is not being judged."""
    found = []
    for_simulator, rest = sections(notices)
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
        named = set(re.findall(LIBRARY, rest))
        for library in sorted(set(libraries) - named):
            found.append("the firmware links %s, and %s does not name it: find what brought it in, read its "
                         "licence, and add it" % (library, NOTICES))
        for library in sorted(named - set(libraries)):
            found.append("%s names %s, which the firmware does not link" % (NOTICES, library))
        pieces = {}
        for library, member in re.findall(r"(%s)\(([^)\s`]+)\)" % LIBRARY, rest):
            pieces.setdefault(library, set()).add(member)
        for library in sorted(set(pieces) & set(libraries)):
            for member in sorted(libraries[library] ^ pieces[library]):
                found.append("of %s the firmware links %s, and %s names %s: %s is not in both. The notices tie "
                             "each piece of that library to its source" % (
                                 library, ", ".join(sorted(libraries[library])), NOTICES,
                                 ", ".join(sorted(pieces[library])), member))
    if simulator is not None:
        # A library is named there by its file's name, whole and in backticks.
        named = set(re.findall(r"`([^`\s]+\.a)`", for_simulator))
        for library in sorted(simulator - named):
            found.append("the simulator links %s, and %s does not name it under \"%s\": find what brought it in, "
                         "read its licence, and add it" % (library, NOTICES, SIMULATOR))
        if made_by_pinned(pinned, emscripten):
            for library in sorted(named - simulator):
                found.append("%s names %s under \"%s\", and the simulator does not link it" % (NOTICES, library, SIMULATOR))
    return found


def test():
    """The pins are read as they are written, the map as the linker writes it, PlatformIO's folder is
    taken from where PlatformIO takes it, and each fault is found."""
    platformio = ("; a comment with an@1.0 in it\n[env]\nlib_deps = olikraus/U8g2@2.36.18\n"
                  "platform = espressif32@9.0.0\nplatform_packages =\n  platformio/tool-esptool@2.50400.0\n")
    workflow = ("      - uses: mymindstorm/setup-emsdk@4528d102  # v16\n        with:\n"
                 "          version: 7.0.5  # exact\n      - uses: actions/setup-python@6d4fd22b  # v7.1.0\n"
                 "        with:\n          python-version: '3.14'\n")
    pinned = pins(platformio, workflow)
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

    wasm_map = ("    Addr      Off     Size Out     In      Symbol\n"
                "       -      464    10b7a CODE\n"
                "       -      46c      424         /tmp/emscripten_temp_ej5/display.o:(_Z10drawScreenv)\n"
                "       -      46c      424                 drawScreen()\n"
                "       -     8c58       1b         /w/.pio/build/web/u8g2_font.o:(u8g2_font_get_word)\n"
                "       -     a796        5         /e/libexec/cache/sysroot/lib/wasm32-emscripten/libnoexit.a(atexit_dummy.o):(__cxa_atexit)\n"
                "       -     a79b       14         /e/libexec/cache/sysroot/lib/wasm32-emscripten/libc.a(__math_xflowf.o):(fp_barrierf)\n"
                "    3960    14546       c8         /e/lib/libc++-noexcept.a(string.o):(.rodata._ZNSt3__26__itoa16__digits_base_10E)\n"
                "    3a28    1460e        c         /e/lib/libclang_rt.builtins.a(multi3.o):(__multi3)\n")
    simulator = simulator_linked(wasm_map)
    assert simulator == {"libnoexit.a", "libc.a", "libc++-noexcept.a", "libclang_rt.builtins.a"}, simulator
    # A library whose name does not begin with lib is one all the same.
    assert simulator_linked("       -     b000       20         /e/ports/sdl2.a(SDL.o):(SDL_Init)\n") == {"sdl2.a"}

    # PlatformIO's folder is the one its variable names, and ~/.platformio where the variable is not
    # set: PlatformIO's documentation, of core_dir and of PLATFORMIO_CORE_DIR. One set to nothing is
    # taken as not set, and a ~ at its head as the home folder: PlatformIO 6.2.0's own code, getraw in
    # project/config.py and validate_dir in project/options.py.
    home = pathlib.Path.home()
    assert platformio_folder({}) == home / ".platformio"
    assert platformio_folder({"PLATFORMIO_CORE_DIR": ""}) == home / ".platformio"
    assert platformio_folder({"PLATFORMIO_CORE_DIR": "/elsewhere/pio"}) == pathlib.Path("/elsewhere/pio")
    assert platformio_folder({"PLATFORMIO_CORE_DIR": "~/pio"}) == home / "pio"

    commit, sha256 = "c0ffee" + "0" * 34, "5a" * 32
    core = (commit, sha256)
    assert offered("    env:\n      CORE_COMMIT: %s\n      CORE_SHA256: %s\n" % core) == core
    # Only a whole commit and a whole hash, each alone on its line: a branch or a tag can move.
    assert offered("      CORE_COMMIT: main\n      CORE_SHA256: %s  # of the file\n" % sha256) == (None, None)

    notices = ("| `platformio.ini` | `olikraus/U8g2@2.36.18` |\n| `platformio.ini` | `espressif32@9.0.0` |\n"
               "| `platformio.ini` | `platformio/tool-esptool@2.50400.0` |\n| the workflow | `version: 7.0.5` |\n"
               "The large font, `u8g2_font_helvB18_tf`.\n`libfreertos.a(tasks.c.obj)`, `libstdc++.a`\n"
               "The core at `%s`, in a file whose SHA-256 is `%s`.\n"
               "## What the simulator's page holds\n\nmusl: `libc.a`. Emscripten's own: `libnoexit.a`.\n"
               "LLVM's: `libc++-noexcept.a` and `libclang_rt.builtins.a`.\n\n## Build tools\n\nNone is in either.\n" % core)
    fonts = {"u8g2_font_helvB18_tf"}
    # The firmware is not held to the simulator's libraries, which the notices name too.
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

    # The simulator, made by the Emscripten that is pinned, by that one built from its own source, and by another.
    fewer = simulator - {"libnoexit.a"}
    simulator_faults = [
        (simulator,                     "7.0.5",      None),
        (simulator,                     "7.0.5-git",  None),
        (simulator,                     "6.0.13-git", None),
        (simulator | {"libmimalloc.a"}, "7.0.5",      "the simulator links libmimalloc.a"),
        (simulator | {"libmimalloc.a"}, "6.0.13-git", "the simulator links libmimalloc.a"),
        # A library that only the rest of the notices names is not named for the simulator.
        (simulator | {"libfreertos.a"}, "7.0.5",      "the simulator links libfreertos.a"),
        # Nor is one whose name is only the end of a longer name there, or the start of one.
        (simulator | {"rt.builtins.a"}, "7.0.5",      "the simulator links rt.builtins.a"),
        (simulator | {"libnoexit.a.a"}, "7.0.5",      "the simulator links libnoexit.a.a"),
        (fewer,                         "7.0.5",      "names libnoexit.a under"),
        (fewer,                         "7.0.5-git",  "names libnoexit.a under"),
        # Another Emscripten can keep the same code in other libraries: that one is not judged.
        (fewer,                         "6.0.13-git", None),
    ]
    for simulator_now, emscripten, why in simulator_faults:
        found = problems(notices, pinned, fonts, core, simulator=simulator_now, emscripten=emscripten)
        assert [why in fault for fault in found] == ([True] if why else []), "expected %r, got %r" % (why, found)
    # With no section on the simulator in the notices, nothing is named for it.
    assert len(problems(notices.replace(SIMULATOR, "Another"), pinned, fonts, core, simulator=simulator)) == 4


if __name__ == "__main__":
    if sys.argv[1:] == ["test"]:
        sys.exit(test())
    # Refused, so that a misspelling is not taken for the plain check, and passed.
    if sys.argv[1:] not in ([], ["built"], ["simulator"]):
        sys.exit("notices: %s is not built, simulator or test" % " ".join(sys.argv[1:]))
    pinned = pins((ROOT / "platformio.ini").read_text(), (ROOT / ".github/workflows/simulator.yml").read_text())
    if not any(pin.startswith("version: ") for pin in pinned):
        sys.exit("notices: the Emscripten version was not found in the Simulator workflow, so the pins cannot be trusted")
    sources = [path for folder in ("lib", "src") for path in (ROOT / folder).rglob("*") if path.suffix in (".cpp", ".h")]
    fonts = {font for path in sources for font in re.findall(FONT, path.read_text())}
    core = offered((ROOT / RELEASE).read_text())
    libraries = compiled = None
    if sys.argv[1:] == ["built"]:
        stamp = platformio_folder(os.environ) / STAMP
        if not (ROOT / MAP).is_file():
            sys.exit("notices: build the firmware first, with `pio run -e xiao`")
        if not stamp.is_file():
            sys.exit("notices: the firmware is built, and the Arduino core it was built from was not found: there is "
                     "no %s. %s" % (stamp, LOOKED_IN))
        compiled = re.search(r"ARDUINO_ESP32_GIT_VER 0x([0-9a-f]+)", stamp.read_text())
        if not compiled:
            sys.exit("notices: %s does not say which commit the installed core is" % stamp)
        compiled = compiled[1]
        own = {"lib%s.a" % folder.name for folder in (ROOT / "lib").iterdir() if folder.is_dir()}
        libraries = linked((ROOT / MAP).read_text(errors="replace"), own)
        if "libfreertos.a" not in libraries:
            sys.exit("notices: libfreertos.a is not among what %s says was linked, so the list cannot be trusted" % MAP)
    simulator, emscripten = None, ""
    if sys.argv[1:] == ["simulator"]:
        if not (ROOT / SIMULATOR_MAP).is_file() or not (ROOT / SIMULATOR_EMSCRIPTEN).is_file():
            sys.exit("notices: build the simulator first, with web/build.sh")
        emscripten = (ROOT / SIMULATOR_EMSCRIPTEN).read_text().strip()
        simulator = simulator_linked((ROOT / SIMULATOR_MAP).read_text(errors="replace"))
        if "libc.a" not in simulator:
            sys.exit("notices: libc.a is not among what %s says was linked, so the list cannot be trusted" % SIMULATOR_MAP)
        if not made_by_pinned(pinned, emscripten):
            other = ("the simulator was built with Emscripten %s, and the notices are for the one pinned, %s"
                     % (emscripten or "of no stated version",
                        ", ".join(pin[len("version: "):] for pin in pinned if pin.startswith("version: "))))
            # On GitHub the build is made with the one pinned, or something is wrong that a
            # passing run would hide. An empty answer is no version anywhere.
            if os.environ.get("GITHUB_ACTIONS") or not emscripten:
                sys.exit("notices: %s, so the two cannot be compared" % other)
            print("notices: %s. A library it links that they do not name is still a fault. One they name that it "
                  "does not link is not looked for: that is judged in a build made with the one pinned, as "
                  "GitHub's is" % other)
    found = problems((ROOT / NOTICES).read_text(), pinned, fonts, core, libraries, compiled, simulator, emscripten)
    for fault in found:
        print("notices: " + fault)
    if not found:
        print("notices: %s is for the versions pinned, the fonts used and the core's source a release attaches%s%s"
              % (NOTICES, ", and names each of the %d libraries the firmware links" % len(libraries)
                 if libraries is not None else "",
                 ", and names each of the %d libraries the simulator links" % len(simulator)
                 if simulator is not None else ""))
    sys.exit(1 if found else 0)
