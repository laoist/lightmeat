# Third-party research: what the built firmware and the simulator hold, and what each part asks

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

<!-- REUSE-IgnoreStart -->

Gathered on 2026-12-17 for the issue on what the released firmware and the simulator are built from. It answers three questions: what is in a built `firmware.bin` and in the simulator's page that is not the project's own, what each part's licence asks of someone who gives out a built copy, and whether each fits with the firmware's own licence, GPL-3.0-or-later. What it found is put to use in [`THIRD-PARTY-NOTICES.md`](../../THIRD-PARTY-NOTICES.md), which a release and the page carry.

**The firmware was built and looked into. So was the simulator**, once Emscripten was at hand: what it adds was first read from its source, and then from a build's own list of what was linked (section 7). **Nothing was run on a board**: no meter exists yet.

**This is a reading of licences, not legal advice.** Where a fit rests on my reading and not on a published statement, it says "my reading".

How it was checked:

- **What is in the firmware.** The firmware was built with `pio run -e xiao -v`, and the linker's map, `.pio/build/xiao/firmware.map`, was read for every piece the linker placed in a part of the image that is loaded: 410 object files, from 69 libraries and the firmware's own `main.cpp`, 367,334 bytes. What the build downloads and does not link is not in the list [1].
- **Each part's licence** was read from the part's own files: the copies on this machine, and the part's own repository at the commit or tag the build uses. For Espressif's ready-built libraries, the source file behind each of the 265 linked object files was found, 253 of them in ESP-IDF at v6.1.1, and its licence line read by a script; the same was done for the Arduino core, for newlib and for the 35 source files of the bootloader. No licence was taken from a package's metadata.
- **Whether a licence fits** was taken from the Free Software Foundation's list of licences [13] and its questions and answers on the GPL [14], and from the licences' own words [15].
- **Who read what.** A helper read Emscripten's source for section 7. I checked its quotations of `LICENSE`, `tools/js_manipulation.py`, `src/settings.js`, libc++'s `LICENSE.TXT`, musl's `COPYRIGHT` and `dlmalloc.c` against the files. **(h)** marks what only the helper read. Everything else I read.

## Headline

**Every part of the firmware is built from source that is published, and no licence read is at odds with GPL-3.0-or-later.** Two things stood in the way of the first, and both are dealt with:

1. **Two small libraries of Espressif's came without source** (section 4). The radio coexistence library, which has none, is kept out of the firmware: the build takes out the one link flag that brought it in, and the linker's map shows none of it left. The processor's hardware abstraction layer, which ESP-IDF holds ready built, has its source published elsewhere: built from that source, the four pieces of it the firmware links come out byte for byte as Espressif's.
2. **The Arduino core's licence asks for its source to be offered from the place the firmware is** (section 5). Each release attaches it, at the commit that is in the firmware, checked against a hash.

**One thing is not settled, and it does not wait on a decision.** Some old notices are not on the FSF's list (section 3): the older Berkeley notices and three short ones in newlib, and the notice on the large font. Each asks only that its notice is kept, and one for an acknowledgement, and the notices file gives both. That they fit with the GPL is my reading.

**The built simulator has been looked into** (section 7), on 2026-12-17, once Emscripten was at hand. A build with Emscripten 7.0.5's own source holds the meter's two fonts and no other, parts of musl, dlmalloc, libc++, libc++abi and compiler-rt, and neither Ryu nor the path code from Node.js.

**One thing cannot be tried without a board**: the firmware starts without the coexistence library's start-up step (section 4).

## 1. What the firmware holds

Bytes are what the linker placed of each part, of 367,334 [1]. Text that the linker pools, such as every part's messages, is counted with the project's own.

| Part | Version | Bytes | Licence | Read from | What it asks of someone giving out a built copy |
|---|---|---:|---|---|---|
| The project's own code | This repo | 65,025 | GPL-3.0-or-later | `LICENSE` | Section 6 of the licence: the source, by one of its ways |
| U8g2, the screen library, less its fonts | 2.36.18 | 6,065 | BSD-2-Clause | Its `LICENSE` as fetched, and the header of each of its 20 linked files: 17 carry the notice, and the two generated files and the file of fonts carry none [2] | The notice, conditions and disclaimer, in "the documentation and/or other materials provided with the distribution" |
| `u8g2_font_helvB18_tf`, the large font | In U8g2 2.36.18 | 4,949 | A permission notice of Adobe's and Digital Equipment's | U8g2's `LICENSE`, its font page, and the font's source file `helvB18.bdf` [2] | That "both those copyright notices and this permission notice appear in supporting documentation", and that the two names are not used to advertise |
| `u8g2_font_7x13B_tf`, the small font | In U8g2 2.36.18 | 2,253 | Public domain | The font's source file `7x13B.bdf`, U8g2's comment above the font, and its font page [2] | Nothing |
| The Arduino core for ESP32 | 4.0.0, commit `e65315d3d9628ae942fd632d81e74c7c6174f38f` | 29,302 | LGPL-2.1-or-later for 6 linked files, Apache-2.0 for 13 of Espressif's, and 3 with no notice of their own | Each linked file's header in the installed package, and `LICENSE.md` at that commit [3] | Section 5 below |
| ESP-IDF, Espressif's own code | v6.1.1, commit `051e4c4eb20` | About 172,000 | Apache-2.0. Three files are "Apache-2.0 OR MIT" | `LICENSE`, `docs/en/COPYRIGHT.rst` and each linked file's header [5]; the versions from `versions.txt` in the libraries' package [4] | "You must give any other recipients of the Work or Derivative Works a copy of this License". There is no NOTICE file |
| The FreeRTOS kernel, in ESP-IDF | V10.5.1, changed by Espressif | 20,656, with Espressif's own files beside it | MIT | The header of each linked file, and `components/freertos/FreeRTOS-Kernel/LICENSE.md` [5] | "The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software" |
| The Xtensa porting layer, in ESP-IDF | As ESP-IDF | 3,694 | MIT, Cadence Design Systems | The header of each of its 4 linked files [5] | The same |
| The Xtensa hardware abstraction layer | As ready built in ESP-IDF v6.1.1; its source at commit `b014610edd00` [18] | 437 | MIT, Tensilica and Cadence | The source's `LICENSE` and the headers of the three files the linked pieces are built from [18], and `docs/en/COPYRIGHT.rst` [5] | The same |
| TLSF, the allocator, in ESP-IDF | Commit `2867f6883a12` | 5,175 | BSD-3-Clause | `tlsf.c` at that commit, which ESP-IDF pins [6]. The copy has no licence file | The notice, conditions and disclaimer |
| The undefined-behaviour runtime, in ESP-IDF | As ESP-IDF | 5 | BSD-2-Clause | The header of `components/esp_system/ubsan.c` [5] | The notice, conditions and disclaimer |
| TF-PSA-Crypto | 1.1.1, in Espressif's Mbed TLS 4.1.1, commit `ce3f3485a121` | 1,463 | Apache-2.0 OR GPL-2.0-or-later | `LICENSE`, `tf-psa-crypto/LICENSE`, `sbom.yml` and the 5 linked files' headers at that commit [7] | Under either: a copy of the licence |
| esp_diagnostics | 1.3.4 | 1,900 | Apache-2.0 | Both linked files' headers and the component's `LICENSE` [9] | A copy of the licence |
| newlib, the C library | 4.5.0, `esp-4.5.0_20251204` | 42,959 | Several short notices: section 2 | The header of the source behind each of its 56 linked files, and `COPYING.NEWLIB` as the compiler ships it [10] | Each notice kept; for two files an acknowledgement |
| libgcc and libstdc++ | GCC 15.2.0, `esp-15.2.0_20251204` | 11,636 | GPL-3.0-or-later WITH GCC-exception-3.1 | The headers of 6 of the 33 linked files at that tag, all 4 of libgcc's and 2 of libstdc++'s, and `COPYING.RUNTIME` as the compiler ships it [10] | Nothing beyond the firmware's own licence |

- **Only two fonts are in the firmware.** The built file's own list of names has `u8g2_font_7x13B_tf`, 2,253 bytes, and `u8g2_font_helvB18_tf`, 4,949 bytes, and no other font. They are the two `lib/display/display.cpp` names.
- **PlatformIO's copy of U8g2 is the tag's.** Its `LICENSE` differs from the repository's at the tag `2.36.18` in two lines, both the project's address.
- **The Arduino core as installed is not the commit the libraries were built beside.** The package's `core_version.h` gives `e65315d3d`; `versions.txt` in the libraries' package gives `8f2cdd5bd`. Section 5 says which is in the firmware. `LICENSE.md` is the same at both commits [3] [4].
- **The compiler and Espressif's libraries are exact without being in `platformio.ini`.** The platform at 9.0.0 asks for `toolchain-xtensa-esp-elf` at exactly `15.2.0+20251204` and for the libraries' package at exactly `4.0.0` [17].
- **The chip's ROM is not in the file.** Much of the C library the firmware calls is in the chip as made, and none of it is given out.
- **The radio.** The Arduino core's ready-made link flags name `esp_coex_init_include_func` to the linker, which brings in Espressif's coexistence start-up code whether a radio is used or not. The build takes that flag out (section 4), and `tools/radio.py` finds nothing that could start a radio, as before.
- **Unity, the tests' framework** (2.6.1, MIT), is in neither built thing. Nor are PlatformIO, esptool or the compilers. The notices name them as build tools and give no notice for them.

## 2. newlib's notices, and the fonts', in their own words

newlib is "a collection of software from several sources. Each file may have its own copyright/license that is embedded in the source file" [10]. The 56 linked files carry these:

| Notice | Files | What it asks |
|---|---|---|
| Berkeley, 1990, an older form. It is close to the notice SPDX calls BSD-4.3TAHOE, without that one's words "advertising materials" [16] | 18 of its standard input and output | "the above copyright notice and this paragraph are duplicated in all such forms and that any documentation, and/or other materials related to such distribution and use acknowledge that the software was developed by the University of California, Berkeley" |
| Berkeley, 1987, an older form with an acknowledgement. No SPDX notice matches it word for word | `getenv.c`, `getenv_r.c` | "distributions including binaries display the following acknowledgement: ``This product includes software developed by the University of California, Berkeley and its contributors'' in the documentation or other materials provided with the distribution" |
| BSD-3-Clause: Berkeley, Red Hat, the FreeBSD Project, Arm | `vfprintf.c` and the two built from it, `ctype_.c`, `locale.c`, `environ.c`, `math_errf.c` | The notice, conditions and disclaimer |
| SunPro | 10 of its mathematics | "provided that this notice is preserved" |
| dtoa: David M. Gay, AT&T | `dtoa.c`, `mprec.c` | "this entire notice is included in all copies of any software which is or includes a copy or modification of this software and in all copies of the supporting documentation" |
| CodeSourcery, 2004. No SPDX name was found for it | `init.c` | "the above copyright notice and this notice appears in all copies" |
| None of its own | 18 files | "Unless otherwise noted in the body of the source file(s), the following copyright notices will apply": the first is Red Hat's, "subject to the terms and conditions of the BSD License" |

- **Neither Berkeley form has the advertising clause.** The acknowledgement goes in documentation, not in advertisements. The notices file gives the acknowledgement as a line of its own, and each notice.
- **The large font** is Adobe Helvetica Bold from the X Window System's fonts. U8g2's `LICENSE` names `HELVB18.BDF` among the files its X11 notice covers, and the notice is word for word the one in the font's source file [2]. U8g2's comment above the font in `u8g2_fonts.c` gives other years, "1984, 1987" and "1988, 1991", cut short; the notices file gives U8g2's `LICENSE`, whole. The notice is of the kind SPDX calls HPND, the variant that also allows selling, and is not word for word SPDX's template [16].
- **The small font** is Misc Fixed from the same fonts. Its source file says `COPYRIGHT "Public domain font.  Share and enjoy."`, and U8g2's comment above the font and its font page say the same [2].

## 3. Does each fit with GPL-3.0-or-later

| Licence | Parts | The FSF's list [13] | Fits |
|---|---|---|---|
| Apache-2.0 | ESP-IDF, the bootloader, Espressif's files in the Arduino core, esp_diagnostics, TF-PSA-Crypto by one choice | "This is a free software license, compatible with version 3 of the GNU GPL." It is not compatible with version 2 | Yes. The firmware is under version 3 or later |
| LGPL-2.1 | The Arduino core | "It is compatible with GPLv2 and GPLv3." | Yes |
| GPL-2.0-or-later | TF-PSA-Crypto by the other choice | "if code is released under GPL 'version 2 or later,' that is compatible with GPLv3 because GPLv3 is one of the options it permits" [14] | Yes |
| GPL-3.0-or-later WITH GCC-exception-3.1 | libgcc, libstdc++ | The exception "is meant to allow people to distribute programs compiled with GCC under terms of their choice" [14] | Yes: the same licence, with a permission added |
| MIT (the FSF's "Expat License") | FreeRTOS, both Xtensa parts, Emscripten, musl, the Node.js part | "a lax, permissive non-copyleft free software license, compatible with the GNU GPL" | Yes |
| BSD-2-Clause (the FSF's "FreeBSD license") | U8g2, the undefined-behaviour runtime | "compatible with the GNU GPL" | Yes |
| BSD-3-Clause (the FSF's "Modified BSD license") | TLSF, parts of newlib | "compatible with the GNU GPL" | Yes |
| NCSA | Emscripten by its other choice, older work in LLVM's libraries | "compatible with the GNU GPL" | Yes |
| Apache-2.0 WITH LLVM-exception | libc++, libc++abi, compiler-rt | Apache-2.0 as above. The exception only adds permissions | Yes |
| BSL-1.0 | Ryu | "compatible with the GNU GPL" | Yes |
| CC0-1.0 and public domain | dlmalloc, the small font | "Both public domain works and the lax license provided by CC0 are compatible with the GNU GPL." | Yes |
| The older Berkeley notices, SunPro, dtoa, CodeSourcery's | newlib | **Not on the list.** The list has the "Original BSD license" as incompatible for its advertising clause, which these do not have, and an "Informal license" entry for short permissions | My reading: yes. Each asks only for its notice to be kept, and two for an acknowledgement, which GPL version 3 lets a part ask: "Requiring preservation of specified reasonable legal notices or author attributions in that material" (section 7b) [15] |
| Adobe's and Digital Equipment's notice | The large font | **Not on the list** word for word. The list has the "Historical Permission Notice and Disclaimer" as "compatible with the GPL" | My reading: yes, for the same reason. Its line on Adobe's trademark is not a condition on copying |

No licence read is at odds with GPL-3.0-or-later by its own terms. What was at odds came from the GPL's side, and is in section 4.

## 4. The two ready-built libraries

**What they are.** Espressif's package of libraries holds two that are not built from ESP-IDF's own tree. `libcoexist.a` is in ESP-IDF as a submodule, `components/esp_coex/lib`, whose repository holds libraries and no source: "This repository contains binary libraries supporting the ESP32 series Wi-Fi/Bluetooth/802.15.4 coexistence subsystems", "provided under the same license as the parent esp-idf project - the Apache License 2.0", which "refers to this as 'Object' form" [8]. `libxt_hal.a` is a file in ESP-IDF, `components/xtensa/esp32s3/libxt_hal.a`, and the tree does not say where its source is [5]. A build with neither dealt with linked five object files of the first, 1,615 bytes, and four of the second, 437 bytes.

**Why it mattered.** Both licences allow giving the libraries out as they are. The GPL is what asks for more: "The 'Corresponding Source' for a work in object code form means all the source code needed to generate, install, and (for an executable work) run the object code and to modify the work", and it "does not include the work's System Libraries" [15]. The firmware is one linked work. The FSF's answer for a library that is not a system library: "you need to provide permission to do that", and "Only the copyright holders for the program can legally release their software under these terms" [14]. Whether these two are system libraries I could not tell. So the surer way was taken for each: have its source, or not have the library.

### The coexistence library is out of the firmware

**How.** `platformio.ini` has PlatformIO run `tools/unlink.py` after the platform's own build script. PlatformIO's documentation gives that as what such a script is for: it "executes after the PRE and the main script of Development Platforms", when "The building environment is fully constructed at this stage with all build flags", and is "Useful to assign Pre & Post Actions, modify default build flags set by the development platform" [19]. The script takes one pair out of the link flags, `-u esp_coex_init_include_func`, which the Arduino core's package gives in `flags/ld_flags` [4], and fails the build if the pair is not there exactly once. It edits nothing under `~/.platformio`, patches nothing of the core, and puts nothing in a library's place.

**What that flag does.** In ESP-IDF's `components/esp_coex/src/coexist.c` the symbol is an empty function, "Hook to force the linker to include this file", beside one start-up step, `init_coexist`, whose whole body is `esp_coex_adapter_register(&g_coex_adapter_funcs); coex_pre_init(); return ESP_OK;` [5]. With the file included, that step is in the firmware and pulls the library in behind it.

**The map's proof**, from two builds of the same source, with and without the script [1]:

| | Without | With |
|---|---:|---:|
| Object files placed | 420 | 410 |
| Libraries placed, besides the project's own | 64 | 62 |
| `libcoexist.a` | 5 object files, 1,615 bytes | none |
| `libesp_coex.a`, ESP-IDF's own code around it | 3 object files, 505 bytes | none |
| Names with "coex" in them that are in the firmware and not in the chip's ROM | 34 | 0 |
| Start-up steps (`__esp_sys_init_fn_` names) | 27 | 26: all but `init_coexist` |
| Names the firmware asks for and nothing gives | The same 5 | The same 5 |
| `firmware.bin` | 364,256 bytes | 360,496 bytes |

- **Nothing came in, and ten object files went**: the eight above, `ets_timer_legacy.c.obj` of ESP-IDF's timer, which only the coexistence code used, and newlib's `puts.o`. ESP-IDF's timer lost 855 bytes of functions nothing else calls, and the pooled text lost 552 bytes.
- **Nothing left in the firmware can call the library.** The linker still reads members of `libcoexist.a`, because functions in ESP-IDF's Bluetooth file `bt.c` name them. Nothing calls those functions, so the linker drops them and with them every byte of the library: no piece of it is placed, and no name of it is left outside the ROM's. Had anything kept in the firmware called it, the linker would have kept it.
- **`tools/radio.py` passes** as before, and `tools/notices.py built` fails if a firmware ever links the library again, since the notices do not name it.

**What cannot be tried without a board.** The firmware starts with one start-up step fewer than Espressif's flags give it. What that step does inside the library cannot be read, since the library has no source. What can be shown is that nothing kept in the firmware asks for anything of the library's, and that every other start-up step is there as before. **It has not been run**: no meter exists, and this firmware has not started a chip, slept it or woken it. If a chip did not start, taking `post:tools/unlink.py` out of `platformio.ini` puts the step back.

### The hardware abstraction layer has its source

**Where.** The Xtensa HAL is published at https://github.com/foss-xtensa/xtensa-hal, under the MIT licence: its `LICENSE` is "Copyright (c) 1999-2014 Cadence Design Systems, Inc." and "Copyright (c) 2014-2015 Tommie Gannert (build scaffolding)" with the MIT permission notice, and each source file carries the same notice under Tensilica's name [18]. Its one branch of work, `RF`, ends at commit `b014610edd0096a0fbba4adbbbe124aa0d4a9158` of 2017. The organisation that holds it gives linux-xtensa.org as its site. It is not Espressif's, and whether it is Cadence's own I could not tell; the licence in it is Cadence's. ESP-IDF's own list gives the library the same licence: "Xtensa libhal, Copyright (C) Tensilica Inc and licensed under the MIT License" [5].

**What ties Espressif's library to it.**

- **The same pieces.** The library's 199 members are named as that source's own makefile names them: a source file's name, or a source file's name, two dashes and a part's name, as `state_asm--save_extra_nw.o`.
- **The same code, byte for byte, for every piece the firmware links.** The firmware links four members and no other: `windowspill_asm.o`, `state_asm--restore_extra_nw.o`, `state_asm--save_extra_nw.o` and `interrupts--intlevel.o`, 311, 47, 47 and 32 bytes, which is the whole 437. Each was built here from that source at that commit, as its makefile builds it (`-O2 -g -mlongcalls`, and `-D__SPLIT__` with the part's name), with the source's own headers and ESP-IDF's description of this chip, `components/xtensa/esp32s3/include/xtensa/config/`, which is MIT as well [5]. Each came out with the same bytes in every section that is loaded, the same names and the same disassembly as Espressif's member.

**What is not shown.** The other 195 members were not compared: none is in the firmware. The source's version header calls it release RF-2015.2 and ESP-IDF's headers call theirs RG-2018.9, so Espressif's library is of a later release; one of the three files does not compile against ESP-IDF's own copy of the HAL's headers, and does against the source's. For the four pieces linked the code is the same all the same. `tools/notices.py built` fails if a firmware links any other piece of the library, so a piece that has not been tied to its source cannot come in unseen.

## 5. The Arduino core and the LGPL

**What is linked.** 22 object files. Six carry the LGPL's notice with "either version 2.1 of the License, or (at your option) any later version": `Esp.cpp`, `Stream.cpp`, `WMath.cpp`, `WString.cpp`, `SPI.cpp` and `Wire.cpp`. Thirteen are Espressif's, under Apache-2.0. Three have no notice: `main.cpp`, `FunctionalInterrupt.cpp` and `chip-debug-report.cpp`; the repository's one licence file is the LGPL, version 2.1 [3].

**What the licence asks** (section 6) [15]:

- "You must give prominent notice with each copy of the work that the Library is used in it and that the Library and its use are covered by this License. You must supply a copy of this License."
- The terms of the whole must "permit modification of the work for the customer's own use and reverse engineering for debugging such modifications". The GPL does.
- One of five ways of giving the source. The first: "Accompany the work with the complete corresponding machine-readable source code for the Library", and with the rest of the work "as object code and/or source code, so that the user can modify the Library and then relink". The fourth: "If distribution of the work is made by offering access to copy from a designated place, offer equivalent access to copy the above specified materials from the same place."

**Which source is the right one.** Two commits of the core are near the firmware, and only one is in it.

- **`e65315d3d9628ae942fd632d81e74c7c6174f38f` is what is compiled.** PlatformIO compiles the core from its own copy of it, the package pinned in `platformio.ini`, and that copy's `core_version.h` names this commit. The copy was compared with the core's repository at the commit, file by file: every file of `cores/` and `variants/` is the same, and every file of `libraries/` but seven files and folders of the examples' data, which the copy leaves out [3].
- **One compiled file is not in the repository.** `cores/esp32/core_version.h` is written when PlatformIO's copy is made: four lines that name the commit and the release. The notices give them whole.
- **PlatformIO's copy also has PlatformIO's own build script**, `tools/platformio-build.py`, Apache-2.0, in place of the repository's. It is not the core's, and comes with the copy that `pio run` fetches. It is the script that says how the core's parts are compiled and linked, so a release attaches it beside the core's source (below). Its `platform.txt` and `package.json` differ too, and neither is compiled.
- **`8f2cdd5bd` is in nothing that is linked.** It is the commit of the core that Espressif's libraries were built beside [4]. The one library in that package that is made from the core's code, `libarduino_tinyusb.a`, is not linked, and no other of the 62 is the core's.

**What a release does.** The Release workflow fetches the core's repository as it is at that commit from `codeload.github.com`, and attaches it beside `firmware.bin` as `arduino-esp32-e65315d3d9628ae942fd632d81e74c7c6174f38f.tar.gz`, 85,340,609 bytes. So the source is offered from the same place as the firmware. The notices say the core is used and is under the LGPL, give the licence's text whole, and name the file. The project's own source is at the release's tag, and every other part is at an exact version, so `pio run` links the firmware again with a changed core.

**The build script goes with it.** The job that builds a release's firmware copies `tools/platformio-build.py` out of the core it has just compiled, `~/.platformio/packages/framework-arduinoespressif32`, and keeps it beside `firmware.bin`; the job that attaches takes it from there, as it takes `firmware.bin`. So it is the copy that build used, nothing more is fetched, and no version or hash of it is written anywhere to be kept in step. That folder is where PlatformIO's platform itself looks for the script (`builder/frameworks/arduino.py` in the platform asks for the package's folder and reads `tools/platformio-build.py` in it), and its `.piopm` gives the package as `framework-arduinoespressif32` at 4.40000.0, the version `platformio.ini` pins. Before the copy, `tools/notices.py built` has read `cores/esp32/core_version.h` in the same folder and failed unless it names the commit whose source is attached. The script is 18,087 bytes, carries PlatformIO's copyright notice and the Apache licence's notice at its head, and the package holds no `NOTICE` file; the notices file has the licence's text. The copying step fails if the script is not there, and then nothing is attached.

**What keeps it the right file.**

- **A whole commit, not a tag or a branch**, so what is asked for cannot move.
- **A hash.** The file fetched must have the SHA-256 written in the workflow, `12ff5a252ba838089b3ae432345e077c781256f9099bd49b40ea8679ee14c69a`, or the job fails and nothing is attached. It was fetched three times on 2026-12-17 and had that hash each time. The step's own lines were run here, and fail with a wrong hash.
- **No token.** The job that fetches has no permissions at all, and the job that attaches fetches nothing from outside and checks nothing out.
- **`tools/notices.py`** fails if the commit or the hash in the workflow is not the one the notices name, and, after a board build, if the core that was compiled says it is at another commit.

## 6. The bootloader, the partition table, and what a release attaches

- **`bootloader.bin`** is not compiled by the build. The build takes `bin/bootloader_qio_80m.elf` from Espressif's libraries' package and esptool puts it in the image format [1] [4]. The file names its 35 source files, all in ESP-IDF's `components/`, and every one of its 150 functions is placed in one of them; it says it is "v6.1.1-dirty". All 35 state Apache-2.0 at v6.1.1 [5]. **It fits, and asks for a copy of the licence.**
- **`partitions.bin`** is made by the Arduino core's `tools/gen_esp32part.py` from `tools/partitions/default_8MB.csv`: six rows of names, offsets and sizes. It holds no code.
- **`pio run -t upload` also writes `boot_app0.bin`**, 8 KB, from the Arduino core's `tools/partitions/`. The project builds and gives out no copy of it. Not read.
- **A release attaches `firmware.bin`**, with `LICENSE`, `THIRD-PARTY-NOTICES.md`, the Arduino core's source and `platformio-build.py`, the script PlatformIO built the core with (section 5), beside it. GitHub adds the project's own source at the release's tag by itself.
- **Every build keeps `lightmeat-firmware` with its run**: the three `.bin` files, with `LICENSE`, the notices and `platformio-build.py`. The core's source is fetched for a release only: it is 81 MB.

## 7. The simulator

`web/build.sh` compiles every C file of U8g2 and the project's own code with Emscripten, pinned at 7.0.5 in the Simulator workflow, and links them into `sim.js` and `sim.wasm` [1].

| Part | Version | Licence | Read from [11] | What it asks | In the built files |
|---|---|---|---|---|---|
| Emscripten's own runtime, in JavaScript and C | 7.0.5 | MIT OR NCSA | `LICENSE`, lines 1 to 68 | MIT: "The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software." NCSA: "Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimers in the documentation and/or other materials provided with the distribution." | Yes: `sim.js` is it, and 99 bytes of its C code are in `sim.wasm` (`libemcc.a`, `libnoexit.a`) |
| musl | 1.2.6, changed by Emscripten | MIT, with parts under BSD-2-Clause and other permissive notices | `system/lib/libc/musl/COPYRIGHT` | The MIT sentence. The notice may be left out only for its public headers and start-up files | Yes: 39 objects of `libc.a`, 13,500 bytes |
| libc++, libc++abi, compiler-rt | LLVM 23.1.3, changed by Emscripten | Apache-2.0 WITH LLVM-exception; older work NCSA OR MIT | `system/lib/libcxx/LICENSE.TXT`, and the two beside it, which differ in the library's name and one year | "if, as a result of your compiling your source code, portions of this Software are embedded into an Object form of such source code, you may redistribute such embedded portions in such Object form without complying with the conditions of Sections 4(a), 4(b) and 4(d) of the License" | Yes: `libc++-noexcept.a` 4 objects, 3,164 bytes; `libc++abi-noexcept.a` 9 objects, 4,116 bytes; `libclang_rt.builtins.a` 3 objects, 723 bytes |
| Ryu, in libc++ | As libc++ | Apache-2.0 WITH LLVM-exception and BSL-1.0 | `system/lib/libcxx/src/ryu/d2s.cpp`, lines 9 to 37 | Nothing for copies "solely in the form of machine-executable object code generated by a source language processor" | No: no object of it is linked |
| dlmalloc, the default allocator | 2.8.6 | CC0-1.0 | `system/lib/dlmalloc.c`, lines 51 to 54 | Nothing: "released to the public domain" | Yes: 8,035 bytes |
| Path handling from Node.js | As Emscripten | MIT | `LICENSE`, lines 72 to 94 | The MIT sentence | No: `sim.js` has no code for paths or files |

- **Emscripten says nothing of the licence of what it builds.** Its page on its licence only gives `LICENSE` again (h). So its runtime in `sim.js` is under MIT or NCSA like the rest, and the notice is owed.
- **By default the built `sim.js` carries no notice.** `tools/js_manipulation.py` takes every licence comment out and puts one back only "if settings.EMIT_EMSCRIPTEN_LICENSE", and `src/settings.js` has `var EMIT_EMSCRIPTEN_LICENSE = false;`. What that setting would add is three lines and not the permission notice. So the page links the notices file, which holds Emscripten's `LICENSE` whole.
- **LLVM's libraries need no notice in a built program, by LLVM's own policy**: "if an LLVM runtime library like compiler_rt or libc++ was automatically included into your application by the compiler, you do not need to attribute it" (h) [12]. The notices give their older notices and the Apache-2.0 text all the same, which costs nothing and leaves no question.
- **Which libraries the linker is offered** is decided by `tools/system_libs.py` and the defaults in `src/settings.js`: among them musl, dlmalloc, compiler-rt, libc++ and libc++abi, as archives, so only what is used goes in. Not offered for this build: libunwind, mimalloc, emmalloc and anything in `third_party/`, of which `LICENSE` says "None of it is used by default" (h).
- **The fonts.** U8g2 has 2,039 fonts, 14 MB of them, under many terms, and `web/build.sh` compiles them all. LLVM's WebAssembly target places every function and every piece of data in a section of its own ("this->Options.DataSections = true"), and its linker drops unused sections unless told not to [12]. So only the two fonts the meter names should be in `sim.wasm`. That was read from LLVM's source as it is today, not at the version Emscripten 7.0.5 uses. The build looked into bears it out: its linker's list names `u8g2_font_7x13B_tf` and `u8g2_font_helvB18_tf` and no other font, and the published `sim.wasm` is 74 KB. `web/build.sh` now fails if `sim.wasm` is over 2 MB.

### The build that was looked into

On 2026-12-17 the simulator was built on a Mac from commit `e0e3188`, as `web/build.sh` builds it, with one thing added: `-Wl,--Map`, which has the linker write down every piece it placed and where it came from.

- **Emscripten** was 7.0.5's own source, from its release archive (`emscripten-version.txt` says `7.0.5-git`), with its JavaScript packages fetched as its `package-lock.json` names them and its bundle built from them. Its system libraries were compiled from that source.
- **The compiler** was LLVM 24, which is what 7.0.5 expects, as Homebrew packages it with Emscripten 6.0.13, and binaryen 133, where 7.0.5 expects 134 and says so in a warning. GitHub's build has the compiler and binaryen that Emscripten's own installer gives for 7.0.5.

What the linker's list holds, by where each piece came from:

| From | Objects | Bytes |
|---|---:|---:|
| The project's own code | 11 | 38,056 |
| U8g2, with the two fonts | 5 | 16,016 |
| `libc.a`: musl, and Emscripten's own copying and filling of memory | 39 | 13,500 |
| `libdlmalloc.a` | 2 | 8,035 |
| `libc++abi-noexcept.a` | 9 | 4,116 |
| `libc++-noexcept.a` | 4 | 3,164 |
| `libclang_rt.builtins.a` | 3 | 723 |
| `libemcc.a` and `libnoexit.a`: Emscripten's own | 3 | 99 |

- **Against the published files.** That build's `sim.js` is 11,747 bytes, as the published one is, and the two differ in one number: an address, 15353 against 15369. Its `sim.wasm` is 73,514 bytes against the published 74,309. So the runtime GitHub's Emscripten puts in `sim.js` is the one 7.0.5's source makes.
- **`sim.js` holds no notice**, as section 7 says of the default, and no code for paths or for files.
- **What this cannot show.** The published `sim.wasm` was not itself taken apart: it carries no names to say which library a piece came from. That it holds the same libraries rests on its being built from the same source with the same command, on its size, and on its `sim.js`.

### The check on each simulator GitHub builds

The list is no longer read once. Every time it builds, `web/build.sh` has the linker write its list, with `-Wl,--Map`, to `.pio/build/web/sim.map`, and the version of the Emscripten that made it beside it; neither is in the folder the page is served from, and `sim.js` and `sim.wasm` come out the same, byte for byte, as without the list. `tools/notices.py simulator` reads the two in the Simulator workflow, before the page is published, and in `tools/check.sh --all`. A bare `web/build.sh` only writes them.

- **It compares the names of the libraries** the list holds a piece of with the names the notices give under "What the simulator's page holds". Not which files of a library, and no size or address: those change with the meter's own code and with the compiler.
- **A library that is linked and not named fails**, whichever Emscripten made the build.
- **A library that is named and not linked fails only in a build made with the pinned Emscripten**, 7.0.5, or with 7.0.5 built from its own source, which gives its version as `7.0.5-git`. The names are Emscripten's, and they move between versions. A build here with Homebrew's 6.0.13 links the same 60 files by name as the 7.0.5 build above, in six libraries and not seven: it has no `libemcc.a`, and the two files 7.0.5 keeps there, `emscripten_exception_builtins.o` and `stack_ops.o`, are in its `libclang_rt.builtins.a`. Held to 7.0.5's names in both directions, that build would fail for a reason that is no fault. So in a build made with another version the check prints which Emscripten it was and that this half was not looked for. On GitHub, where the version is pinned, a build made with another fails instead, so that a run there never passes on half.
- **The firmware and the simulator are each held to their own part of the notices.** A library's name does not say whose it is: the firmware's `libc.a` is newlib and the simulator's is musl.
- **Seen to fail.** On the list of the 7.0.5 build above, on a build of today's code made through `web/build.sh` with the same 7.0.5 source, and on a build with 6.0.13: with `libdlmalloc.a` taken out of the notices, the check fails and names it; with the simulator built to link another of Emscripten's allocators (`EMCC_CFLAGS=-sMALLOC=emmalloc web/build.sh`), it fails and names `libemmalloc.a`. In a 7.0.5 build, with a library added to the notices that nothing links, it fails and names that; in the 6.0.13 build it does not, and says why.

## 8. What was put where

- **[`THIRD-PARTY-NOTICES.md`](../../THIRD-PARTY-NOTICES.md)**, at the root: every part above with its version, source and licence, each notice word for word from the part's own file, and the texts of Apache-2.0, LGPL-2.1 and the GCC exception. One file, so that a release and the page carry everything by carrying it. Its own words are under CC-BY-SA-4.0 as a document of the project; what it quotes stays its holders'.
- **The third-party licences are not in `LICENSES/`.** That folder is for the licences the repo's own files are under, and the REUSE tool counts a licence there that no file states as a fault.
- **A release** attaches `LICENSE`, the notices, the Arduino core's source and the script PlatformIO built the core with beside `firmware.bin`. The job that builds puts the first two and the script in what it keeps, a job with no token fetches the core's source, and the job that attaches checks nothing out.
- **`tools/unlink.py`**, which PlatformIO runs as it builds for the board, keeps the coexistence library out of the firmware.
- **The page** has `licence.txt` and `third-party-notices.txt` beside it, and its closing words link both and the source.
- **`tools/notices.py`** fails when a pinned version, a font the code names, a library the built firmware links, a piece of the hardware abstraction layer, a library the built simulator links, or the core's source that a release attaches is not the one the notices are for. `tools/check.sh` runs it, the Firmware workflow runs it on every built firmware, a release's included, and the Simulator workflow on every built simulator.

## Not checked

- **The published `sim.wasm` was not taken apart.** A build made here with Emscripten 7.0.5's source was (section 7). The two were made by different builds of the compiler and of binaryen.
- **Which files of each library the simulator links, and its fonts by name, are not checked on each run.** The libraries' names are (section 7). A new file of a library the notices name passes, and for the fonts the standing check is still that `sim.wasm` is under 2 MB.
- **The simulator's check has not run on GitHub.** It was run here on a list made with 7.0.5's own source and on a build with 6.0.13. That GitHub's Emscripten gives its version as `7.0.5`, and names the libraries as 7.0.5's source does, is expected and not seen. If it gave another version, the check would fail there and say which.
- **Nothing was run on a board.** That a chip starts, sleeps and wakes without the coexistence library's start-up step is read from the source and the map, and not seen.
- **A real release.** The workflows pass `tools/workflows.py`, and the step that fetches and checks the core's source was run here by hand. No release has been made with them, so it has not been seen that the job runs on GitHub's machine, that its file reaches the job that attaches, or that the five files are attached. The step that copies the core's build script was run here by hand against this machine's copy of the core, and not on GitHub's.
- **Whether GitHub will always make that archive the same.** The hash is of the file GitHub makes for the commit. If GitHub changes how it makes such files, the hash will no longer match and a release will stop there, with nothing wrong attached.
- **The 195 members of `libxt_hal.a` that the firmware does not link** were not compared with the source.
- **esp_diagnostics** was read on its repository's main branch, where its version is 1.3.4, not at a tag.
- **27 of the 29 linked files of libstdc++** were not opened one by one. The two read, and libgcc's four, carry the same notice, and `COPYING.RUNTIME` is the compiler's own.
- **musl's files were not read one by one**: its `COPYRIGHT` was taken as its own account of them (h).
- **Header files.** Code that a header puts into another file's object, such as a template of libstdc++'s or an inline function of ESP-IDF's, was taken to be under its library's licence and not read file by file.
- **`boot_app0.bin`**, and the terms of the chip's ROM, which is not given out.
- **Patents and trademarks**, beyond what the licences read say of them.
- **The law.** Whether a licence's words mean what I read them to mean is for a lawyer.

## Sources

Every source was read on 2026-12-17.

This repo and the build

1. This repo: `platformio.ini`, `.github/workflows/`, `web/build.sh`, `lib/display/display.cpp`, `tools/radio.py`. A build with `pio run -e xiao -v` on this machine, PlatformIO Core 6.2.0: its log, `.pio/build/xiao/firmware.map` and `firmware.elf`, read with the compiler's own `nm`, `readelf` and `addr2line`.

The parts of the firmware

2. U8g2 2.36.18 as PlatformIO fetched it: `LICENSE`, `src/clib/u8g2_fonts.c`, and the header of each linked file. At the tag: https://github.com/olikraus/u8g2/blob/2.36.18/LICENSE, https://github.com/olikraus/u8g2/blob/2.36.18/tools/font/bdf/helvB18.bdf and https://github.com/olikraus/u8g2/blob/2.36.18/tools/font/bdf/7x13B.bdf. Its font pages: https://github.com/olikraus/u8g2/wiki/fntgrpadobex11 and https://github.com/olikraus/u8g2/wiki/fntgrpx11
3. The Arduino core for ESP32: the package `framework-arduinoespressif32` 4.40000.0 as installed, and the core's repository at the commit it names, fetched whole: https://github.com/espressif/arduino-esp32/tree/e65315d3d9628ae942fd632d81e74c7c6174f38f
4. The package `framework-arduinoespressif32-esp32s3-libs` 4.0.0 as installed: `versions.txt`, `sdkconfig`, `bin/bootloader_qio_80m.elf`. Built by https://github.com/espressif/esp32-arduino-lib-builder at commit `1088015`, whose `README.md` was read.
5. ESP-IDF at v6.1.1: https://github.com/espressif/esp-idf/tree/v6.1.1. `LICENSE`, `docs/en/COPYRIGHT.rst`, `.gitmodules`, `components/xtensa/CMakeLists.txt`, and the header of the source of each linked file.
6. TLSF: https://github.com/espressif/tlsf/tree/2867f6883a12920b1969ff9624c0ab0e4185c2ce
7. Espressif's Mbed TLS: https://github.com/espressif/mbedtls/tree/ce3f3485a121c100f58f36d700cb35b060f6e866
8. Espressif's coexistence libraries: https://github.com/espressif/esp-coex-lib/tree/c758e7b56e0fa22177a0539796e1df59978dc322
9. esp_diagnostics: https://github.com/espressif/esp-insights/tree/main/components/esp_diagnostics
10. The compiler, `toolchain-xtensa-esp-elf` 15.2.0+20251204 as installed: `share/licenses/newlib/COPYING.NEWLIB`, `share/licenses/gcc/COPYING.RUNTIME`, and the versions in `share/xtensa-esp-elf-ct-ng.config.bz2`. newlib's source: https://github.com/espressif/newlib-esp32/tree/esp-4.5.0_20251204. GCC's: https://github.com/espressif/gcc/tree/esp-15.2.0_20251204

The simulator

11. Emscripten at the tag 7.0.5: https://github.com/emscripten-core/emscripten/tree/7.0.5. `LICENSE`, `tools/system_libs.py`, `tools/link.py`, `tools/js_manipulation.py`, `src/settings.js`, and under `system/lib/`: `libc/musl/COPYRIGHT`, `libcxx/LICENSE.TXT`, `libcxxabi/LICENSE.TXT`, `compiler-rt/LICENSE.TXT`, `libcxx/src/ryu/d2s.cpp`, `dlmalloc.c`.
12. LLVM, on its main branch: https://github.com/llvm/llvm-project/blob/main/llvm/lib/Target/WebAssembly/WebAssemblyTargetMachine.cpp and https://github.com/llvm/llvm-project/blob/main/lld/wasm/Driver.cpp. Its developer policy (h): https://llvm.org/docs/DeveloperPolicy.html

The licences, and what fits

13. Free Software Foundation, "Various Licenses and Comments about Them": https://www.gnu.org/licenses/license-list.html
14. Free Software Foundation, "Frequently Asked Questions about the GNU Licenses", the answers named FSWithNFLibs, SystemLibraryException, GPLIncompatibleLibs, SourceAndBinaryOnDifferentSites, LibGCCException and v2v3Compatibility: https://www.gnu.org/licenses/gpl-faq.html
15. The licences' texts: https://www.gnu.org/licenses/gpl-3.0.txt, https://www.gnu.org/licenses/old-licenses/lgpl-2.1.txt, https://www.apache.org/licenses/LICENSE-2.0.txt and https://www.gnu.org/licenses/gcc-exception-3.1.html
16. SPDX's templates for BSD-3-Clause, BSD-4.3TAHOE, BSD-4.3RENO, SunPro, dtoa, HPND and HPND-sell-variant: https://github.com/spdx/license-list-data/tree/main/template
17. PlatformIO's platform `espressif32` 9.0.0 as installed: `platform.json`.
18. The Xtensa HAL's source: https://github.com/foss-xtensa/xtensa-hal/tree/b014610edd0096a0fbba4adbbbe124aa0d4a9158. `LICENSE`, `src/hal/Makefile.src`, `src/hal/windowspill_asm.S`, `src/hal/state_asm.S`, `src/hal/interrupts.c`, `include/xtensa/xtensa-versions.h`, and its headers as used to build the three.
19. PlatformIO's documentation, "Launch types": https://docs.platformio.org/en/latest/scripting/launch_types.html

<!-- REUSE-IgnoreEnd -->
