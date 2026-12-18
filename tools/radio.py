#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later

"""Fails if the firmware built for the board could start its radio.

The board has a WiFi and Bluetooth radio, and the meter uses neither
(docs/spec-v1.md, "Out of scope for v1"). The radio is not switched off: it is
never started, because the firmware links none of the code that starts it. This
looks at the built firmware's own list of functions, so it stays true whatever
a library or a later change brings in. Run after `pio run`:

    python3 tools/radio.py
"""
import os
import subprocess
import sys

from notices import LOOKED_IN, platformio_folder

FIRMWARE = ".pio/build/xiao/firmware.elf"
# The toolchain's tool that lists a firmware's functions, in PlatformIO's folder.
NM = "packages/toolchain-xtensa-esp*/bin/*esp32s3-elf-nm"
# The functions without which neither radio can come on.
STARTERS = ["esp_wifi_init", "esp_wifi_start", "esp_bt_controller_init", "esp_bt_controller_enable",
            "esp_now_init", "esp_phy_enable"]
# One the meter certainly has, to show that the list being read is the real one.
ALWAYS = "esp_deep_sleep_start"

if not os.path.exists(FIRMWARE):
    sys.exit("radio: build the firmware first, with `pio run -e xiao`")
folder = platformio_folder(os.environ)
# Asked of the folder, so that a [ or a * in the folder's own name is not read as part of the pattern.
tools = sorted(folder.glob(NM))
if not tools:
    sys.exit("radio: the firmware is built, and the toolchain that reads it was not found: there is no %s in %s. %s"
             % (NM, folder, LOOKED_IN))
listed = subprocess.run([tools[0], FIRMWARE], capture_output=True, text=True, check=True).stdout
linked = {line.split()[-1] for line in listed.splitlines() if len(line.split()) == 3}
if ALWAYS not in linked:
    sys.exit("radio: %s is not in the firmware's list of functions, so the list cannot be trusted" % ALWAYS)
found = [name for name in STARTERS if name in linked]
if found:
    sys.exit("radio: the firmware links %s, so it could start the radio. The meter uses no radio: "
             "find what brought it in (an #include of WiFi.h or a BLE library, or a library that has one)."
             % ", ".join(found))
print("radio: the firmware links nothing that starts the radio")
