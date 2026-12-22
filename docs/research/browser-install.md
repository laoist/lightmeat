# Browser install research: putting the firmware on the board from a web page

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-17 to answer one question: can a builder install the firmware on the Seeed XIAO ESP32-S3 from a web page, with no PlatformIO and no command line, and what would it take to offer that from this repo's Pages site, safely and correctly. It is research only. Nothing here is built, and nothing here has been tried on a board.

How the claims were checked. Each tool is described from its own repo, read as raw files on the day: its readme, its `package.json`, its licence and the source files named in the sources list [2][6]. Versions and dates are from the npm registry and from GitHub's record of each repo [3][4][7]. What Espressif, Seeed, Mozilla, Google, Microsoft and GitHub say is from their own pages, read as text extracted from the page [9] to [24]. What PlatformIO does for this board is from the pinned packages on this computer, read as source and, for esptool, run [26]. Two things were observed, not read: the headers GitHub sends with a release's file and with a Pages file [25], and a merge of a build made on this computer [26]. Anything marked "my reading" or "my reasoning" is mine. Every address in the sources list was read on 2026-12-17.

## Headline

**Yes, on paper.** The chip's own USB port is a serial port that browsers with Web Serial can open, the flashing tools support it by name, and the tools can put the chip into its bootloader with no button pressed while the meter is awake.

**The tool to use is ESP Web Tools, at an exact version, served from the Pages site itself.** It is a button and a dialog around Espressif's esptool-js. Its files should be fetched in the Pages build, checked against a hash written in the repo, and published beside the simulator. Nothing should load from a CDN when the page is open.

**The page must serve four files, not one merged image, and must set one key in its manifest.** A merged image overwrites the part of the flash where the meter keeps its settings, so every install would lose the calibration. And ESP Web Tools erases the whole flash by default for a firmware like this one, unless the manifest sets `new_install_prompt_erase`.

**A browser cannot fetch a release's file from a Pages page.** GitHub sends a release's file with no cross-origin header. So the files to install have to be published on Pages.

**Do it later, not now.** The firmware has not run on a board, and neither has any of this. Section 8 lists eleven checks that need a board. They can be run from a page on the owner's own computer before anything is published.

## 1. The tools

| | ESP Web Tools | esptool-js | ESP Launchpad |
|---|---|---|---|
| What it is | A web component: a button, an install dialog, and a manifest that says what to write [1][2] | A JavaScript port of esptool: the library that talks to the chip's bootloader [6] | Espressif's hosted flashing page, which can be pointed at someone else's firmware [8] |
| Who maintains it | "ESPHome maintainers"; a project of the Open Home Foundation [2] | Espressif [6] | Espressif [8] |
| Version | 10.5.2 on npm, published 2026-11-12. The repo's `main` says 10.5.3 [2][4] | 0.7.1, published 2026-11-02 [7] | No versions; the page is whatever Espressif last published [8] |
| How alive | Seven releases in 2026; last commit 2026-12-03; not archived [3] | Five releases in 2026; last commit 2026-12-04; not archived [7] | Last push 2026-12-02; not archived [8] |
| Licence | Apache-2.0 [2] | Apache-2.0 [6] | Apache-2.0 [8] |
| How it is meant to be embedded | A `<script type="module">` and an `<esp-web-install-button manifest="...">` element [1] | Import the library and write the page's own connect, write and reset code [6] | A link to Espressif's page with the address of a TOML file [8] |
| What it is made of | 24 files, 609 kB, loaded a piece at a time [5] | One file, `bundle.js`, 316 kB [7] | Not ours to serve |

- **ESP Web Tools is built on esptool-js.** Its `package.json` asks for `esptool-js` `^0.7.0`, and its `flash.ts` calls esptool-js to connect, erase, write and reset [2].
- **ESP Web Tools' own advice is to load it from a CDN at a floating version**: `https://unpkg.com/esp-web-tools@10/dist/web/install-button.js?module`. It also says "If you prefer to locally host the JavaScript, download it here", linking the same folder on the CDN [1]. Section 7 says why the CDN is not the way for this repo.
- **esptool-js checks what it wrote.** "`writeFlash` checks each image's MD5 against the digest read back from the chip" [6]. The released 0.7.1 has that check [7].
- **esptool-js 0.7.1 has a reset that does not reset.** Its `HardReset` lets go of the reset line without first pulling it. A fix landed on `main` on 2026-12-04 and is in no release yet [6][7]. ESP Web Tools pulls the line itself before calling it, so it is not caught by this [2]. A page written on esptool-js 0.7.1 directly would be.
- **ESP Launchpad needs no flashing code on our site.** Its "minimal" page takes `?flashConfigURL=<address of a TOML file>` and writes every part the file lists [8]. The cost is that the code that writes to the builder's board is whatever Espressif's page serves that day. Its TOML format and whether it erases were not read.
- **Espressif also publishes esptool-js's example as a live page**, at `https://espressif.github.io/esptool-js/` [6]. It writes files the visitor picks from their own computer. It is a way to try a board by hand, not a way to offer a firmware.

## 2. This board

### 2.1 Which USB the firmware uses

`platformio.ini` names the board `seeed_xiao_esp32s3` and sets no USB flag of its own. The board's definition in the pinned platform sets `-DARDUINO_USB_MODE=1` and `-DARDUINO_USB_CDC_ON_BOOT=1` [26]. In the pinned Arduino core those two together select "Hardware JTAG CDC": `Serial` is the chip's USB Serial/JTAG controller, not the TinyUSB stack [26].

Espressif says of that controller: it "is a fixed-function USB device that is implemented entirely in hardware", and it gives a serial console, "Flashing using esptool" and JTAG [14]. So it is there whether or not the firmware uses `Serial`, and `src/main.cpp` does not.

Both tools know this port by its USB numbers, vendor `0x303a` and product `0x1001`. esptool-js chooses its "USB JTAG Serial" reset for a port with those numbers [6], and ESP Web Tools counts such a port as native USB [2]. The board definition also lists Seeed's own numbers, `0x2886:0x0056`, and the core's file for the board defines them [26]. My reading is that those apply only to the other USB mode, which this firmware does not build, and that a meter shows up as `303a:1001`. That is check 1 in section 8.

### 2.2 Entering the bootloader

| Case | What happens | Source |
|---|---|---|
| Meter awake, on USB | The tool resets the chip into download mode through the port. No button | "The USB Serial/JTAG Controller is able to put the ESP32-S3 into download mode automatically" [14]; esptool-js `UsbJtagSerialReset` [6] |
| Meter asleep | The port is gone. The builder wakes the meter first | "If the application enters Deep-sleep mode, the USB Serial/JTAG device disappears from the system" [14] |
| Meter switched off | The same: the firmware keeps an off by sleeping | [`docs/build.md`](../build.md) |
| Port missing or upload failing | Hold BOOT, plug the board in while holding, then let go | Seeed, "BootLoader Mode" [18] |
| The same, with the board already powered | Hold BOOT and press Reset once | Seeed, "Reset" [18]; Espressif's Arduino guide [17] |

- **The meter sleeps after 60 seconds**, so the first row holds only for a minute after a press ([`docs/build.md`](../build.md)).
- **With a cell joined, plugging in is not a power-up.** The cell keeps the board powered ([`power-switch.md`](power-switch.md)), so "plug in while holding BOOT" should not work there, and BOOT with Reset is the way. That is my reasoning, not a source's.
- **BOOT is out of reach once the case is closed**, and the build guide speaks of Reset only for a bare board ([`docs/build.md`](../build.md)). A closed meter that cannot be reached through its port has to be opened.
- **A new board carries Seeed's factory program** [18]. Which USB mode that program uses was not found, so whether a new board needs BOOT for its first install is check 2.

### 2.3 The worst case, by hand

1. Open the case if it is closed.
2. Hold BOOT. Press and release Reset, or plug the board in if no cell is joined. Let go of BOOT.
3. Choose the port on the page and install.
4. **Press Reset when it has finished.** This step is easy to miss, and Espressif documents it: after a manual entry, "esptool cannot exit download mode using the default reset behavior", because the port "can only trigger a core reset, which does not re-sample the state of the boot strapping pin". "Triggering a system reset manually is as easy as pressing the EN button on the DevKit or power-cycling it." [11]

Without step 4 the page says it has finished and the meter shows nothing. The install page has to say so in words.

### 2.4 When the port goes away and comes back

A web page does not hold a port's name. It holds the port the builder picked, and a site keeps its leave to use that device: `getPorts()` returns the ports "the user has previously granted the website access to", and `connect` and `disconnect` events tell a page when a device comes or goes [21].

Whether this chip's port drops off the computer when the tool resets it into download mode, or back out of it, is not said in anything read. ESP Web Tools opens the same port again 100 ms after it has written, with nothing in that step for a port that has gone, and it shows "Wrapping up" until that has worked [2] (my reading of `install-dialog.ts`). If the port drops, the write would already be done and checked, but the dialog could stay on "Wrapping up" and never reach "Installation complete!". That is checks 4 and 5.

### 2.5 What the board's maker documents

Seeed documents the BOOT and Reset buttons, the two ways into "BootLoader Mode" above, and a Windows script that flashes its factory firmware with esptool [18]. It documents no web installer for this board on the page read.

## 3. Browsers and systems

| Browser | Web Serial | Source |
|---|---|---|
| Chrome, desktop | Yes, from 89, on "ChromeOS, Linux, macOS, and Windows" | [19][21] |
| Edge, Opera, desktop | Yes, as Chrome | [19] |
| Firefox, desktop | Yes, from 151. The visitor must first "install a synthetically generated site permission add-on" | [19][20] |
| Chrome, Android | From 148. From 138 to 147, Bluetooth serial ports only | [19] |
| Firefox, Android | No | [19] |
| Safari, macOS and iOS; every browser on iOS | No | [1][19] |

- **MDN still marks it "Limited availability"**: "This feature is not Baseline because it does not work in some of the most widely-used browsers." [19]
- **HTTPS is required.** Web Serial is "available only in secure contexts (HTTPS)" [19]. A `github.io` site is "served over HTTPS automatically" [24]. A page on `localhost` counts too, by ESP Web Tools' own words and ESP Launchpad's [2][8], which is how the checks in section 8 can be run before anything is published.
- **The port chooser needs a click.** `requestPort()` "must be called via transient activation" [19]. The builder picks the port from the browser's own list; the page cannot pick for them.
- **What an unsupported browser shows.** ESP Web Tools shows text in place of its button: "Your browser does not support installing things on ESP devices. Use Mozilla Firefox, Google Chrome, Microsoft Edge or Google Chrome on Android." On a page not served over HTTPS it shows "You can only install ESP devices on HTTPS websites or on the localhost." Both can be replaced with the page's own words, through the `unsupported` and `not-allowed` slots [1][2].
- **On Android, ESP Web Tools does not use Web Serial.** It talks to the board over WebUSB with drivers of its own [2]. That is a different path from the desktop one and would need its own check.

Drivers:

| System | What a builder needs | Source |
|---|---|---|
| Windows | Nothing, by Microsoft's rule for this class of device: "If your device belongs to the communications and CDC control device class, Usbser.sys loads automatically." Espressif's page on the chip's port says drivers are needed on Windows for JTAG, and says nothing of the serial half | [23][16] |
| macOS | The port "usually appears ... as /dev/cu* on Mac". No driver is named | [14] |
| Linux | No driver, but the user needs to be allowed to use the port: "adding the user to dialout group" | [16] |

That the chip's port is seen by Windows as that class of device, with no driver, is my reading of the two pages together. It is check 10.

## 4. The file to install

### 4.1 What the board's flash holds

From the pinned platform and core, read as source [26]. PlatformIO's upload for this board writes four files:

| File | Offset | Size, in a build made on the day | Where it comes from |
|---|---|---|---|
| `bootloader.bin` | `0x0` | 20,096 bytes | `.pio/build/xiao/`, made by the build |
| `partitions.bin` | `0x8000` | 3,072 bytes | `.pio/build/xiao/`, made by the build |
| `boot_app0.bin` | `0xe000` | 8,192 bytes | The Arduino core's package: `tools/partitions/boot_app0.bin` |
| `firmware.bin` | `0x10000` | 368,176 bytes | `.pio/build/xiao/`, made by the build |

- **The bootloader is at `0x0` on this chip**, not at `0x1000` as on the first ESP32. The core's table of offsets has `"esp32s3": "0x0"` [26], and Espressif has the bootloader "located at the 0x0 address in flash memory" [15]. ESP Web Tools' own example shows `0x1000`, for the other chip [1].
- **The partition table is `default_8MB.csv`** [26]. It puts `nvs`, where the settings are kept, at `0x9000` for `0x5000` bytes, between the partition table and `boot_app0.bin`.
- **The upload command**, as the platform's builder puts it together, is `esptool --chip esp32s3 --port ... --baud 460800 --before default-reset --after hard-reset write-flash -z --flash-mode dio --flash-freq 80m --flash-size 8MB` followed by the four offsets and files above [26]. The board's flash mode is `qio`, which the builder turns into `dio` for the header. This was read from the builder, not seen in an upload's own output.
- **The release attaches `firmware.bin` alone**, and the build's artifact holds three of the four: `boot_app0.bin` is not in it (`.github/workflows/firmware.yml`).

### 4.2 Four parts against one merged image

ESP Web Tools' documentation tells projects to merge: "ESP32 firmware is split into 4 different files. When these files are installed using the command-line tool esptool, it will patch flash frequency, flash size and flash mode to match the target device. ESP Web Tools is not able to do this on the fly" [1]. It writes with all three set to "keep" [2].

For this repo that reason does not hold, and merging does harm:

- **The files need no patching.** The pinned esptool reads the built `bootloader.bin` as "Flash size: 8MB, Flash freq: 80m, Flash mode: DIO" already. A merged image made from the four was the same, byte for byte, as each file at its offset [26].
- **A merged image wipes the settings.** Espressif: "Because gaps between the input files are padded with 0xFF bytes, when the merged binary is written then any flash sectors between the individual files will be erased. To avoid this, write the files individually." [12] esptool-js's readme says the same and names what goes: "NVS and factory partitions inside that span are erased with it." [6] In the merged image made on the day, every byte from `0x9000` to `0xe000` was `0xFF` [26].

So the manifest should list the four parts. A merged image is the right file only for a first install, where there is nothing to lose, and it is not worth having two.

For the record, the merge command, run with the pinned esptool (v5.4.0) on the day [26]. PlatformIO has no step that does this; the pinned platform's builder has no merge in it:

```
esptool --chip esp32s3 merge-bin -o merged.bin \
  --flash-mode dio --flash-freq 80m --flash-size 8MB \
  0x0 bootloader.bin 0x8000 partitions.bin \
  0xe000 boot_app0.bin 0x10000 firmware.bin
```

It wrote 433,712 bytes. Espressif's page for the command is for the latest esptool, not 5.4.0; the form above is the one the pinned tool's own help gives [12][26]. Espressif's Intel HEX output leaves the gaps out, and esptool-js can write it without erasing them [6][12], but ESP Web Tools takes only binary parts [2].

### 4.3 The manifest

ESP Web Tools reads a JSON file: `name`, `version` and `builds` are required; each build has a `chipFamily` and `parts`; each part has a `path`, "relative to the path of the manifest", and an `offset` in bytes [2]. What this meter's would be:

```json
{
  "name": "lightmeat",
  "version": "0.1.0",
  "new_install_prompt_erase": true,
  "new_install_improv_wait_time": 0,
  "builds": [
    {
      "chipFamily": "ESP32-S3",
      "parts": [
        { "path": "bootloader.bin", "offset": 0 },
        { "path": "partitions.bin", "offset": 32768 },
        { "path": "boot_app0.bin", "offset": 57344 },
        { "path": "firmware.bin", "offset": 65536 }
      ]
    }
  ]
}
```

- **`new_install_prompt_erase`** is what keeps the settings. See section 5.
- **`new_install_improv_wait_time: 0`** turns off a wait. After an install the dialog waits 10 seconds for the firmware to answer in "Improv", a protocol for setting up Wi-Fi over the port [1][2]. The meter has no Wi-Fi and does not answer.
- **`chipFamily`** is matched against the chip the tool finds, so a board with another chip is refused: "Your ... board is not supported." [2]

## 5. The stored settings

This section was written when the calibration was in the settings' block, and was put right when it was taken out ([#66](https://github.com/laoist/lightmeat/issues/66), [ADR 0009](../adr/0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md)).

### 5.1 How the meter stores them

Read from `src/main.cpp` and `lib/meter/saved.h` and `saved.cpp`:

- **Two blocks, in the chip's NVS.** `Preferences` is opened as `lightmeat`. The settings are one blob under the key `meter`, and the calibration is another, of four bytes, under the key `calibration`.
- **The settings' block holds everything else the meter remembers**: the four cameras, the custom films and the sleep setting. No reading is stored ([#62](https://github.com/laoist/lightmeat/issues/62)).
- **It carries a layout number and a check.** `kLayout` is 7 today. The check is a sum over the block's bytes. The calibration's block has a check of its own and no layout number.
- **Nothing stored gives a new meter.** `SavedMeter::wake` gives a new meter's settings for a block of the wrong length, and an empty NVS gives a length of 0. The Arduino core starts NVS itself, and wipes and restarts it if it is full or was left by a newer NVS [26].
- **An old layout gives a new meter too, with its calibration as it was.** A settings block whose layout number is not this firmware's is not read at all, and the calibration is not in it. The spec says so: "settings are not carried across a change of layout" ([`docs/spec-v1.md`](../spec-v1.md)).
- **Each value is put back on its scale**, so a stored value this firmware cannot show does not survive as it was. A calibration that cannot be read, or is off its scale, is no calibration: the "Calibrate" row says "not set" and shows no figure.

So the meter is safe to start on anything an install can leave. What an install that erases can cost is the calibration, and the meter then says so.

### 5.2 What an install does to them

| How it is installed | The settings, and the calibration |
|---|---|
| `pio run -t upload`, as today | Kept. It writes the four files and has no erase in its command, and none of the four reaches `0x9000` to `0xe000` [26] (my reading; not seen on a board) |
| ESP Web Tools, four parts, default manifest | **Erased.** "By default a new installation will erase all data before installation." [1] |
| ESP Web Tools, four parts, `new_install_prompt_erase: true` | Kept, unless the builder ticks "Erase device" |
| ESP Web Tools, one merged image | Erased, whatever the manifest says (4.2) |
| Any of them, to a firmware with a new layout number | The settings are lost: their block is still there, and the new firmware does not read it (5.1). The calibration is kept, unless the install erased it |

- **Why the default bites this firmware.** ESP Web Tools tells an update from a new install by asking the running firmware its name over Improv. A firmware that does not answer is always a new install, and the source says "Default is to erase a device that does not support Improv Serial" [2].
- **With the key set, the builder is asked each time.** The dialog shows "Do you want to erase the device before installing lightmeat? All data on the device will be lost." with a box, "Erase device", that starts clear [2]. Leaving it clear writes the four parts and nothing else.
- **The choice is worth having.** A full erase is the cure for a meter left in a bad state.
- **The page cannot promise that settings survive an update.** A release that changes the layout loses them whatever the page does. Such a change is a `feat!` commit by `CONTRIBUTING.md`, so the release's notes say so, and the install page could.

## 6. Where the files live

### 6.1 Can the page fetch a release's file?

**No.** A request for a public repo's release file, sent with an `Origin` header as a page would send it, was answered by a redirect and then the file, and neither answer had an `Access-Control-Allow-Origin` header [25]. A page's `fetch` to another origin needs that header, by ESP Web Tools' own note: "make sure you configure the CORS-headers such that your website is allowed to fetch those files" [1]. GitHub's documentation was not found to say either way; this is what its servers did on the day.

The Pages file that was asked for the same way did come with `access-control-allow-origin: *` [25], and the manifest's paths are relative to the manifest. So the four files and the manifest go on Pages, beside the page, and no cross-origin fetch is made at all. Four files of 400 kB are far inside Pages' limit of 1 GB [24].

### 6.2 Getting the release's image, not `main`'s

The Pages site is published by the Simulator workflow on every push to `main`, and each publish replaces the whole site. So every publish has to carry the latest release's firmware, though most pushes are not releases.

| Way | For | Against |
|---|---|---|
| Download the release's files in the Pages build | The page installs the very files the release has | The release must attach all four, not one. On the push that makes a release, the file is not attached yet when the Simulator run starts. And a release made with the workflow's own token starts no other workflow [24], so nothing re-runs the publish afterwards |
| Build the release's commit again in the Pages build | No download and no token. `firmware.yml` already takes a `ref`. `version.txt` on `main` always names the latest release | The bytes are from a second build of the same commit. Whether two builds come out the same was not checked |
| Publish Pages from the Release workflow as well | The publish follows the attach | Two workflows publishing one site, and their order on the same push is not fixed |

The second is the one that fits. What it needs:

- **Which commit to build.** On a commit that raised `version.txt`, the run's own commit. On any other, the tag `v` followed by what `version.txt` says. `tools/commit.py` gives a build its version only when its commit is on `main` or carries the release's tag, so a bare commit hash will not do.
- **If the tag is not there, the run fails and publishes nothing.** The old page stays, which is correct though late.
- **`boot_app0.bin` added to what `firmware.yml` keeps.**
- **Optionally, a check that the rebuilt `firmware.bin` matches the release's**, by hash, once the first one has shown whether builds repeat.

### 6.3 Showing which version it installs

- **In the dialog.** ESP Web Tools asks "Do you want to install lightmeat 0.1.0?", from the manifest's `name` and `version` [2].
- **On the page.** The build that writes the manifest can write the same version into the page.
- **On the meter.** A build at a release shows its version on its switch-on picture and in the last row of its settings. That is the builder's proof of what went on.

The build should write the manifest's `version` from what `tools/commit.py` prints for the commit it built, not from `version.txt`, so the page cannot name one version and install another.

The Pages file observed came with `cache-control: max-age=600` [25], so a browser may show the version before for ten minutes after a release.

## 7. Safety

### 7.1 What a bad copy of the flashing tool could do

The tool's code runs in the page with the port the builder gave it.

| To | What | Source |
|---|---|---|
| The board | Write any firmware. This board has a Wi-Fi and Bluetooth radio; the repo's check that the firmware cannot start it (`tools/radio.py`) covers only the repo's own build | |
| The board | Erase everything, the calibration with it | [6] |
| The board | Read the flash back. On a board used for something else before, NVS "is used to store Wi-Fi data" | [6][15] |
| The board | Write to the chip's registers: the bootloader's `WRITE_REG` "can be used to manipulate peripherals in arbitrary ways" | [13] |
| The computer | What any web page can do, and the one serial device the builder picked: the permission "grants access to only a single serial device at a time" | [21] |

- **Whether register writes can reach the chip's one-time fuses**, and so change a board for good, was not confirmed. esptool-js says it "doesn't include companion tools similar to espefuse.py" [6], but a bad copy is not held to what the good one includes. It should be taken as possible.
- **Short of that, a board can be recovered.** The bootloader is in the chip's ROM, and BOOT with Reset reaches it whatever is in the flash [9].
- **The permission is the whole site's.** An origin is "the scheme (protocol), hostname (domain), and port" [22], and the path does not count. The page is at `laoist.github.io/lightmeat/`, so the leave a builder gives is held by everything served from `laoist.github.io`, the simulator page and any other Pages site of the same account with it (my reading).

### 7.2 Where the tool's code comes from

| Way | What fixes the bytes | Against |
|---|---|---|
| The CDN, as the tool's page shows: `esp-web-tools@10` | Nothing. The version floats, and the CDN serves what it likes | A new release, a taken-over package or a bad CDN reaches every builder at once, unseen |
| The CDN, exact version, with `integrity` | The hash, for the one file that has it | ESP Web Tools' first file is 3 kB, and the other 23 are loaded by it and by each other [5]; `integrity` on a `<script>` covers that one file (my reading of [22]). An import map's `integrity` key can cover imported modules [22], but that is 24 hashes and was not tried. The unpkg address with `?module` was not read to see whether it serves the package's bytes unchanged |
| esptool-js's one `bundle.js` from the CDN, with `integrity` | The hash, for all of it | Works, since it is one file [7]. But the builder's install then waits on a third party being up, and the page still tells that party who visits |
| A copy kept in the repo | Git | 609 kB of minified code that no review can read, and a change to it in a pull request would hide well. Nothing checks that it is the package's |
| Fetched in the Pages build, checked against a hash in the repo | The hash. npm publishes one for each version's file: for 10.5.2, `sha512-i5qsHv1bnrb/9gmKEN7qIaDTMOMy6OctrgFVXStrU2s79erY2Z7IKydveNk0eDhQTarfwyR4eXspOUIF6kYawg==` [4] | The build needs the registry to be up. A release that npm takes down stops the build, not the page |
| Built from the tool's source in the workflow | The commit | It installs the tool's whole build chain, many more packages than the one it replaces |

### 7.3 What fits the repo's rules

The repo's rules for a workflow are in `CONTRIBUTING.md` and `tools/workflows.py`: every action at a full commit, every version exact, and what is fetched from outside kept away from any token that can write. The fifth row is those rules applied to a page's script:

- **An exact version and its hash, written in the repo.** Raising either is a commit that a person reads, as raising a library's version is.
- **Fetched in the build job**, which "can read the repository and do nothing else", as the compiler and the libraries are today. The file is downloaded and unpacked, and nothing in it is run in the workflow.
- **Published on Pages with the page**, so the page, the tool, the manifest and the firmware are one origin and one publish. Nothing is fetched from anyone else while a builder installs.
- **A pull request cannot publish it.** Only a run on `main` publishes, as now. A pull request that changes the hash, the manifest or the page is read by the owner before it is merged, which is the same guard the simulator page has.

**The safest workable arrangement** is that fifth row, with two additions:

- **A content policy on the install page.** Pages cannot send headers of the repo's choosing, but a page can carry `<meta http-equiv="Content-Security-Policy" ...>` [22]. One that allows scripts and fetches from the page's own origin only would stop the page loading anything from elsewhere, even by mistake. What ESP Web Tools needs from such a policy was not tried; it sets styles from its scripts.
- **The install on a page of its own**, not on the simulator's. The simulator's page then never asks for a port.

Both tools are Apache-2.0 [2][6], which asks that a copy of the licence goes with copies of the work. Publishing the tool's files on Pages is giving out copies, so its `LICENSE` file should be published beside them. The licences of the other packages bundled inside the tool's files were not read.

## 8. What cannot be known without a board

A list of checks for the owner. All of them can be run with the page served from the owner's own computer, since `localhost` is a secure context (section 3), before anything is published.

1. **What the meter is called in the port chooser, and its USB numbers.** Expected: `303a:1001`, with a name such as "USB JTAG/serial debug unit". If it shows Seeed's `2886:0056`, section 2.1 is wrong and the reset the tool chooses will be the wrong one.
2. **A new board, straight from its bag.** Does the page find it and install with no button, or is BOOT needed the first time?
3. **A running meter, awake.** Does the install start with no button pressed?
4. **Does the port drop off the computer** when the chip goes into download mode, and when it comes back out? Does the dialog still end on "Installation complete!", or stay on "Wrapping up"?
5. **After the write, does the meter start by itself**, showing the new version on its switch-on picture?
6. **The worst case in 2.3**: BOOT and Reset, install, and then no start until Reset is pressed. Is that what happens, and does the page's wording get a builder through it?
7. **A meter with a cell joined.** Does "hold BOOT and plug in" fail, as reasoned in 2.2, and BOOT with Reset work?
8. **The settings.** Calibrate, install again with "Erase device" clear, and see the calibration still there. Install with it ticked and see a new meter.
9. **Opening the port.** Does a running meter restart when the page opens its port, before anything is written? It would be harmless, but the builder should be told.
10. **Each system and browser the page will name**: Chrome on macOS, Windows and Linux at least, and Firefox with its add-on prompt. On Windows, that no driver is asked for. On Linux, what a user outside the `dialout` group sees.
11. **A meter that falls asleep during the dialog**, 60 seconds after its last press. What does the builder see, and does waking the meter mend it?

Not a check on a board, but to be done at the same time: **whether two builds of one commit give the same `firmware.bin`**, by building twice and comparing hashes (6.2).

## 9. Recommendation

**Do it later: after the firmware has run on a board, and after the checks in section 8 have passed on one.** Until then the page would offer strangers an install that nobody has seen work, of a firmware that nobody has seen run. Correctness and safety come before convenience, and nothing is lost by waiting: `pio run -t upload` works today.

**When it is done, do it with ESP Web Tools**, at an exact version, fetched in the Pages build and checked against a hash in the repo, served from the Pages site itself, with a manifest of four parts and `new_install_prompt_erase` set. ESP Web Tools and not esptool-js alone, because it brings the dialog, the chip check and the erase question already written and already used by many projects, and the released esptool-js has the reset fault in section 1 that ESP Web Tools already works round. Not ESP Launchpad, because its code cannot be pinned.

### The smallest version worth building

- One page, `install.html`, with the button, the version it installs, and four short paragraphs: which browsers, wake the meter first, what "Erase device" costs, and what to do if nothing is found (2.3, with its last step).
- One manifest and the four files beside it, written by the build.
- No Android, no merged image, no choice of versions, no serial console of the page's own.

### What it would change in the repo

| Where | What |
|---|---|
| `web/` | A new `install.html`, a link to it from the simulator's page, and the tool's version and hash in one place |
| `web/build.sh` or a new script | Fetch the tool's package, check its hash, unpack its 24 files and its licence into the site; write `manifest.json` |
| `.github/workflows/firmware.yml` | Keep `boot_app0.bin` with the other three |
| `.github/workflows/simulator.yml` | A job that works out which commit is the latest release (6.2), a call to `firmware.yml` for it, and the four files added to the site before it is published |
| `.github/workflows/release.yml` | Nothing, unless the four files are also to be attached to the release |
| `tools/workflows.py` | Nothing: no new permission is asked for. A check that the manifest's offsets are the platform's four could sit in `tools/check.sh` |
| `tools/screenshots.py` | A picture of the new page |
| `README.md`, `docs/build.md` | The web install beside `pio run -t upload`, which stays as the way for anyone changing the code |
| `SECURITY.md` | The install page named under "What is covered" |
| `CONTRIBUTING.md` | How the tool's version and hash are raised, with the libraries' versions |
| An ADR | Why four parts and not a merged image, and why the tool is fetched at a hash and not kept in the repo or loaded from a CDN |

### Questions for the owner

1. Is there a board to run section 8 on now, or does this wait for the first meter to be built?
2. Which browsers and systems will the page name? Only those the owner has tried, or all that the tool's makers name?
3. Should the page say plainly that an update can lose the calibration, and tell the builder to write the calibration down first?
4. Is "Erase device" wanted as a choice for the builder, or should the page never erase? The second needs a page written on esptool-js and not ESP Web Tools.
5. Should the tool's files be fetched at a hash in each build, as recommended, or kept in the repo so that a build needs nothing from npm?
6. Should the release attach all four files and the manifest as well, so that a release can be installed without the page?
7. Is it acceptable that the page installs a second build of the release's commit and not the release's attached file, if the two turn out not to be the same bytes?
8. Should the install page be linked from the simulator's page from the start, or published unlinked until a builder other than the owner has used it?

## Not checked

- **Anything on a board.** No port was opened, nothing was written, and section 8 is all still to do.
- **The firmware itself.** It "builds for the board but has not run on one" ([`docs/spec-v1.md`](../spec-v1.md)).
- **Whether the port drops when the chip is reset**, either way. No source read says.
- **Seeed's factory program**: which USB mode it uses, and so whether a new board needs BOOT.
- **Whether a bad tool could burn the chip's fuses** through the bootloader's register writes.
- **ESP Launchpad's TOML format, and whether it erases.** Only its readme was read.
- **ESP Web Tools on Firefox, and on Android over WebUSB.** Its makers name both; neither was tried, and the Android path is different code.
- **Which esptool-js is inside ESP Web Tools 10.5.2**: 0.7.0 or 0.7.1. Its `package.json` allows either.
- **Whether PlatformIO builds repeat**, byte for byte.
- **The upload command as PlatformIO prints it.** It was put together from the builder's source, not seen in an upload.
- **The exact tools a workflow gets.** The pinned platform asks for its esptool and its Arduino core by range (`~2.50400.0`, `~4.40000.0`), not exactly [26]. What was run here is esptool v5.4.0 and core 4.0.0; a workflow may get a later patch of either.
- **Espressif's pages for esptool 5.4.0.** The pages read are for the latest esptool. The merge command was checked by running the pinned one.
- **GitHub's own word on cross-origin fetches of release files.** None was found; the headers were observed once, on one public repo's file.
- **A content policy that ESP Web Tools works under**, and an import map carrying 24 hashes.
- **The unpkg `?module` address**, which the tool's page uses: whether it changes the files it serves.
- **Windows and macOS with this chip's port.** Microsoft's rule and Espressif's note were read; no computer was tried.
- **Chrome's own word on Linux permissions.** The `dialout` rule is Espressif's, written for esptool.
- **The licences of the packages bundled inside either tool's files.**
- **WebKit's position.** Safari's "no" is from MDN's table.
- **The tool's other features**: its log console, and its Improv and Home Assistant screens, which the manifest above turns off or never reaches.

## Sources

All read on 2026-12-17. Read as raw files or as text extracted from the page unless marked. None was read through a summarising fetch or as a search snippet.

1. ESP Web Tools' site, read as its source file, `index.html` on `main`: https://esphome.github.io/esp-web-tools/ and https://raw.githubusercontent.com/esphome/esp-web-tools/main/index.html
2. ESP Web Tools' repo at `main`, last commit 25842563 of 2026-12-03: `README.md`, `package.json`, `LICENSE`, `src/const.ts`, `src/flash.ts`, `src/connect.ts`, `src/install-button.ts`, `src/install-dialog.ts`, `src/util/serial.ts`: https://github.com/esphome/esp-web-tools
3. GitHub's record of that repo and its releases: https://api.github.com/repos/esphome/esp-web-tools and https://api.github.com/repos/esphome/esp-web-tools/releases
4. The npm registry's record of the package, with each version's date and hash: https://registry.npmjs.org/esp-web-tools
5. The files of ESP Web Tools 10.5.2 as published, listed and three of them read: https://unpkg.com/esp-web-tools@10.5.2/dist/web/?meta
6. esptool-js's repo at `main`, last commit c3610b39 of 2026-12-04: `README.md`, `package.json`, `LICENSE`, `src/reset.ts`, `src/esploader.ts`; and the commit that mends the reset, 87ae1e56: https://github.com/espressif/esptool-js
7. esptool-js's releases, its npm record, and the files of 0.7.1 as published (`lib/reset.js`, `lib/esploader.js`, and the list with `bundle.js`): https://api.github.com/repos/espressif/esptool-js/releases, https://registry.npmjs.org/esptool-js and https://unpkg.com/esptool-js@0.7.1/?meta
8. ESP Launchpad's readme, and GitHub's record of its repo: https://github.com/espressif/esp-launchpad
9. esptool documentation, latest, ESP32-S3, "Boot Mode Selection": https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/boot-mode-selection.html
10. The same, "Advanced Options", for the reset modes: https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/advanced-options.html
11. The same, "Troubleshooting", for "Leaving Download Mode in USB-Serial/JTAG Mode": https://docs.espressif.com/projects/esptool/en/latest/esp32s3/troubleshooting.html
12. The same, "Basic Commands", for `write-flash` and `merge-bin`: https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html
13. The same, "Serial Protocol": https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/serial-protocol.html
14. ESP-IDF Programming Guide v6.1.1, ESP32-S3, "USB Serial/JTAG Controller Console": https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/usb-serial-jtag-console.html
15. The same, "Partition Tables": https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/partition-tables.html
16. The same, "Establish Serial Connection with ESP32-S3" and "Configure ESP32-S3 Built-in JTAG Interface": https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/establish-serial-connection.html and https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/jtag-debugging/configure-builtin-jtag.html
17. Arduino-ESP32 documentation, "USB CDC and DFU Flashing": https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html
18. Seeed's page for the board: https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
19. MDN, "Web Serial API" and "Serial: requestPort()", and the data behind MDN's table of browsers: https://developer.mozilla.org/en-US/docs/Web/API/Web_Serial_API, https://developer.mozilla.org/en-US/docs/Web/API/Serial/requestPort and https://github.com/mdn/browser-compat-data/blob/main/api/Serial.json
20. MDN, "Firefox 151 release notes for developers": https://developer.mozilla.org/en-US/docs/Mozilla/Firefox/Releases/151
21. Chrome for Developers, "Read from and write to a serial port", last updated 2020-08-12: https://developer.chrome.com/docs/capabilities/serial
22. MDN, "Subresource Integrity", "`<script type="importmap">`", "`<meta http-equiv>`" and "Origin": https://developer.mozilla.org/en-US/docs/Web/Security/Defenses/Subresource_Integrity, https://developer.mozilla.org/en-US/docs/Web/HTML/Reference/Elements/script/type/importmap, https://developer.mozilla.org/en-US/docs/Web/HTML/Reference/Elements/meta/http-equiv and https://developer.mozilla.org/en-US/docs/Glossary/Origin
23. Microsoft Learn, "USB serial driver (Usbser.sys)": https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/usb-driver-installation-based-on-compatible-ids
24. GitHub Docs: "Securing your GitHub Pages site with HTTPS", "GitHub Pages limits", "Linking to releases" and "GITHUB_TOKEN": https://docs.github.com/en/pages/getting-started-with-github-pages/securing-your-github-pages-site-with-https, https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits, https://docs.github.com/en/repositories/releasing-projects-on-github/linking-to-releases and https://docs.github.com/en/actions/concepts/security/github_token
25. Observed, not read: the answers to a request with an `Origin` header for one file of esptool's release v5.7.0 on GitHub, and for one file of ESP Web Tools' own Pages site.
26. The pinned packages as installed on this computer, read as source: the platform `espressif32` 9.0.0 (`boards/seeed_xiao_esp32s3.json`, `builder/main.py`, `platform.json`); the Arduino core package 4.40000.0, which calls itself 4.0.0 (`tools/platformio-build.py`, `tools/partitions/default_8MB.csv`, `cores/esp32/HardwareSerial.h`, `HWCDC.h`, `esp32-hal-misc.c`, `libraries/Preferences/src/Preferences.cpp`, `variants/XIAO_ESP32S3/pins_arduino.h`); and the esptool package 2.50400.0, which calls itself v5.4.0, run for its `merge-bin` and `write-flash` help, for `image-info`, and for one merge of the four files of a build made on the day.
