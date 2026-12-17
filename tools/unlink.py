# SPDX-License-Identifier: GPL-3.0-or-later

"""Takes out of the board's link what the firmware is not to hold.

The Arduino core's ready-made link flags name, with `-u`, a symbol in each part
of Espressif's framework that is to start itself when the chip starts, whether
the program uses the part or not. One of them, esp_coex_init_include_func, is
for the part that shares the one radio between Wi-Fi and Bluetooth. It brings
in libcoexist.a, a library Espressif gives out ready built and without its
source. The meter starts no radio (tools/radio.py), so nothing else in the
firmware asks for that part: with the flag gone, the linker leaves all of it
out, and the firmware holds one thing fewer whose source cannot be given
(docs/research/third-party.md, section 4).

  pio run                       platformio.ini has PlatformIO run this file
                                after the core's own build script, which is
                                what puts the flags there.
  python3 tools/unlink.py test  the self-test, which tools/check.sh runs.

tools/notices.py is what shows it worked: after a board build it fails if the
firmware links libcoexist.a, as it fails for any library the notices do not
name.
"""
import sys

# Each is named to the linker as two flags, -u and then the symbol.
UNWANTED = ["esp_coex_init_include_func"]


def flat(flags):
    """A list of flags with any lists inside it opened out, as the core's script leaves some."""
    out = []
    for flag in flags:
        out.extend(flat(flag) if isinstance(flag, (list, tuple)) else [flag])
    return out


def without(flags, symbols):
    """The flags less each `-u symbol` pair for the symbols given. Fails if one is not there:
    the core no longer asks for it, and this file and its reason want looking at again."""
    flags = flat(flags)
    for symbol in symbols:
        places = [i for i in range(len(flags) - 1) if str(flags[i]) == "-u" and str(flags[i + 1]) == symbol]
        if len(places) != 1:
            raise ValueError("the link flags name -u %s %d times, not once" % (symbol, len(places)))
        del flags[places[0]:places[0] + 2]
    return flags


def test():
    flags = ["-Wl,--wrap=a", ["-u", "keep_me", "-u", "esp_coex_init_include_func", "-u", "and_me"], "-Wl,-EL"]
    assert without(flags, UNWANTED) == ["-Wl,--wrap=a", "-u", "keep_me", "-u", "and_me", "-Wl,-EL"]
    # Only the pair goes: a symbol with the same name elsewhere, or another -u, stays.
    assert without(["-u", "x", "esp_coex_init_include_func", "-u", "esp_coex_init_include_func"], UNWANTED) == \
        ["-u", "x", "esp_coex_init_include_func"]
    for gone in (["-u", "keep_me"], ["-u", "esp_coex_init_include_func"] * 2):
        try:
            without(gone, UNWANTED)
        except ValueError:
            continue
        raise AssertionError("%r was let through" % gone)
    print("unlink: the self-test passed")


try:
    Import("env")  # only PlatformIO's build has this: it hands over what it builds with
except NameError:
    if sys.argv[1:] == ["test"]:
        test()
    else:
        sys.exit("unlink: PlatformIO runs this as it builds for the board. The self-test: python3 tools/unlink.py test")
else:
    env.Replace(LINKFLAGS=without(env["LINKFLAGS"], UNWANTED))
