# SPDX-License-Identifier: GPL-3.0-or-later

"""Saves pictures of the simulator page in a few states, to be looked at before
a change to the page or to what the screen shows is pushed.

  web/build.sh _site
  .venv/bin/python tools/screenshots.py _site [folder for the pictures]
  .venv/bin/python tools/screenshots.py _site --docs

Each state is saved three times. Open the smallest that shows what changed:

  <name>-screen.png    the meter's screen alone
  <name>-controls.png  the meter and the page's controls, down to the last one
  <name>.png           the whole page, most of it prose that is the same in each

With --docs it also retakes the two pictures kept in the repo: docs/simulator.png,
which the README shows, and web/card.png, which a shared link shows.

Needs Playwright and its browser, once:

  python3 -m venv .venv && .venv/bin/pip install playwright
  .venv/bin/playwright install chromium

It is for looking, not a check: web/smoke.js is the check. It fails only if the
page does not load or reports an error, or a list has no row of a name it goes to.

It works the page as a person would, with its buttons, but for one thing: it
goes to a row of a list by the row's name, through the page's own driver
(web/driver.js, turnTo), and never by counting clicks. So a row or a film can
be added and each picture is still of what its name says.
"""
import base64
import functools
import http.server
import pathlib
import sys
import tempfile
import threading

from playwright.sync_api import sync_playwright

import brand


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


def main():
    args = [arg for arg in sys.argv[1:] if arg != "--docs"]
    site = args[0] if args else "_site"
    out = pathlib.Path(args[1] if len(args) > 1 else tempfile.mkdtemp(prefix="lightmeat-"))
    out.mkdir(parents=True, exist_ok=True)

    # The page fetches its WebAssembly, which a browser only allows over HTTP.
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=site))
    threading.Thread(target=server.serve_forever, daemon=True).start()

    errors = []
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        page = browser.new_page(viewport={"width": 760, "height": 900}, device_scale_factor=2)
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.clock.install()  # so the switch-on picture's second and the 60 before sleep can be skipped
        page.goto("http://127.0.0.1:%d/" % server.server_port)
        page.wait_for_function("document.getElementById('spoken').textContent !== ''")

        def shot(name, wait=200):
            page.wait_for_timeout(wait)
            # The screen and its words first: they are what a short-lived screen is taken for.
            page.locator("#dots").screenshot(path=out / (name + "-screen.png"))
            print("%-22s %s" % (name, page.locator("#spoken").text_content()))
            page.screenshot(path=out / (name + ".png"), full_page=True)
            # And the meter and the page's controls alone: from the meter down to the prose under
            # the last control, which is the same in every picture.
            top, bottom = page.evaluate("""['.meter', '.meter ~ p'].map(
                part => document.querySelector(part).getBoundingClientRect().top + scrollY)""")
            page.screenshot(path=out / (name + "-controls.png"), full_page=True, clip={
                "x": 0, "y": top - 20, "width": page.viewport_size["width"], "height": bottom - top + 20})

        def scene(ev):
            page.locator("#scene").evaluate(
                "(slider, ev) => { slider.value = ev; slider.dispatchEvent(new Event('input')); }", ev)

        def battery(volts):
            page.locator("#battery").evaluate(
                "(slider, volts) => { slider.value = volts; slider.dispatchEvent(new Event('input')); }", volts)

        # Loading the page switches the meter on, so the first thing it shows
        # is the switch-on picture, for a second: it is taken at once. Every
        # picture after this one is taken once that second is over.
        shot("0-switched-on", wait=0)
        page.clock.fast_forward(1000)
        shot("1-new")

        page.click("#read")
        page.wait_for_timeout(1000)
        shot("2-bright-sun")

        # A low battery on the main screen: under the 3.50 V at which the meter says its battery
        # is low, which it reads within a second. A reading then shows the rated ISO first, and
        # the battery mark takes its place for a second in every four: that is waited for by
        # watching the screen's dots change, since when its turn comes is the meter's to say.
        battery(3.42)
        page.wait_for_timeout(1200)
        page.click("#read")
        page.wait_for_timeout(800)
        shot("2b-low-battery-rated-iso")
        iso = page.evaluate("document.getElementById('dots').toDataURL()")
        page.wait_for_function("iso => document.getElementById('dots').toDataURL() !== iso", arg=iso)
        shot("2c-low-battery-mark", wait=0)
        battery(3.9)  # as it was: at 3.60 V or more the battery is no longer low

        scene(1.5)  # dim, and over the EV 1.3 or so under which the meter says "too dark"
        page.click("#read")
        page.wait_for_timeout(4000)
        shot("3-dim-long-time")

        page.click("#click")
        shot("4-knob-on-next-value")

        def turn_to(name, back=False):
            # The page's driver turns the knob until the highlight is on the row of that name,
            # and fails if the list has no such row. Forwards or back ends on the same row: back
            # is for a row just behind, as a person would turn to it, and the knob's picture shows it.
            page.evaluate("([name, direction]) => meter.turnTo(name, direction)", [name, -1 if back else 1])
            page.wait_for_timeout(100)

        def click():
            page.click("#click")
            page.wait_for_timeout(300)  # the page presses for 150 ms: wait for it to let go

        def press_settings():
            page.click("#settings")
            page.wait_for_timeout(300)

        # The settings button opens the settings, and in them goes back one
        # level. They are a list: a turn moves the highlight, and a click
        # opens the row it is on or flips it.
        press_settings()
        shot("5-settings")
        turn_to("Diagnostics", back=True)  # the last row as the list is today, under the firmware's
        shot("6-settings-last-rows")
        click()  # the diagnostics screen, which reads the scene itself
        page.wait_for_timeout(600)
        page.click("#read")
        shot("6b-diagnostics-read-pressed", wait=50)  # while the page still presses the button

        click()  # its second page, the sensor's
        click()  # and its third, the battery's
        # The meter reads its battery between this screen's readings of the light, which in this
        # dim scene take up to two seconds each, with a second between: 4 seconds is over one round.
        shot("6c-diagnostics-battery", wait=4000)
        battery(3.42)  # under the 3.50 V at which the meter says its battery is low
        shot("6d-diagnostics-battery-low", wait=4000)
        page.check("#noBattery")  # a meter built without the three parts that read the battery
        shot("6e-diagnostics-no-battery", wait=4000)
        page.uncheck("#noBattery")
        battery(3.9)  # as it was
        press_settings()  # back to the settings, on the diagnostics' row
        turn_to("Calibrate", back=True)
        click()  # calibration, open: its value is highlighted, with the EV beside it
        shot("7-settings-row-open")
        click()
        turn_to("Film")
        click()  # the film row opens the list of films
        shot("8-film-list")
        turn_to("Fomapan 400")  # the longest name
        shot("9-film-list-longest-name")
        press_settings()  # back to the settings, with the film as it was

        # The custom films: their row opens the list of the four, and a click
        # on one opens its three numbers.
        turn_to("Custom films")
        click()
        shot("10-custom-films")
        click()
        click()  # the knob moves on from the box speed to the threshold
        shot("11-custom-film-numbers")
        press_settings()  # back to the list of custom films
        press_settings()  # and to the settings, on the custom films' row

        # A locked camera after a reading: the knob is on compensation.
        turn_to("Lock", back=True)
        click()
        shot("12-settings-lock-on")
        press_settings()
        page.click("#read")
        page.wait_for_timeout(4000)
        shot("13-locked-after-reading")

        # A flooded sensor: the box under the slider, and then a reading. The
        # meter says "too bright". Unticked, the slider's scene is read again.
        page.check("#flood")
        page.click("#read")
        page.wait_for_timeout(1500)
        shot("13b-too-bright")
        page.uncheck("#flood")

        # A light that keeps changing: the second box under the slider, and
        # then a reading, which takes a little over two seconds and says "unsteady".
        page.check("#unsteady")
        page.click("#read")
        page.wait_for_timeout(3000)
        shot("13c-unsteady")
        page.uncheck("#unsteady")

        # A meter with a fault: the last two boxes. With its sensor taken away
        # a reading says "no sensor". With a memory that will not store as
        # well, a turn gives the meter something to store, and 3 seconds after
        # the last touch the diagnostics screen says "Store failed" in its
        # last line, under "no sensor" in its first.
        page.check("#noSensor")
        page.click("#read")
        page.wait_for_timeout(2500)
        shot("13d-no-sensor")
        page.check("#noStoring")
        page.click("#right")
        # The store fails 3 seconds after the turn, and "Store failed" first has
        # its second 3 seconds after that: this is taken half-way through it.
        shot("13d2-store-failed", wait=6500)
        press_settings()
        turn_to("Diagnostics", back=True)
        click()
        shot("13e-no-sensor-store-failed", wait=4000)
        page.uncheck("#noSensor")
        page.uncheck("#noStoring")
        press_settings()
        press_settings()
        page.click("#left")  # the turn undone, so the pictures after this are as they were

        page.click("#read")
        page.wait_for_timeout(4000)

        page.check("#real")
        shot("14-real-size")

        page.clock.fast_forward(61000)
        shot("15-asleep")

        # The power switch. Asleep and off both leave the screen dark, so the
        # page has to say which. Off, no control does anything.
        page.uncheck("#real")
        page.click("#power")
        shot("16-switched-off")
        page.click("#read")
        page.wait_for_timeout(1000)
        shot("17-switched-off-read-pressed")
        page.click("#power")
        page.wait_for_timeout(200)  # the meter starts, and shows the switch-on picture again
        page.clock.fast_forward(1000)
        shot("18-switched-on-again")

        # A narrow phone, where the knob, the settings button and the reading
        # button only just fit in their row: the switch has a row of its own.
        page.set_viewport_size({"width": 320, "height": 900})
        shot("19-narrow")
        page.click("#power")
        shot("20-narrow-switched-off")

        # The scenes with a name, which are buttons over the first slider. One
        # picked with the meter switched off switches it on, moves the slider
        # and takes a reading: the pinhole camera's, on the narrow phone, and
        # then the portrait's at the first width, which is the darker scene
        # and takes a second and a half to read.
        page.get_by_role("button", name="A pinhole camera at f/225").click()
        shot("21-narrow-scene-pinhole", wait=1000)
        page.set_viewport_size({"width": 760, "height": 900})
        page.get_by_role("button", name="A portrait indoors").click()
        shot("22-scene-portrait", wait=2500)

        if "--docs" in sys.argv:
            # A new meter stopped down to f/16, after one reading in poor light:
            # a time of minutes, which the film's reciprocity correction has
            # lengthened. Much darker and the meter says "too dark": that is
            # under about EV 1.3.
            page = browser.new_page(viewport={"width": 760, "height": 900}, device_scale_factor=2)
            page.goto("http://127.0.0.1:%d/" % server.server_port)
            page.wait_for_function("document.getElementById('spoken').textContent !== ''")
            # The first turn ends the switch-on picture, and counts like the rest. The turns
            # are counted, since a click of the knob is a third of a stop: six from f/8 to f/16.
            for _ in range(6):
                page.click("#right")
            scene(1.5)
            page.click("#read")
            page.wait_for_timeout(4500)
            # The meter with some of the page around it: its own ground, so that
            # it sits the same on a light page and a dark one.
            meter, margin = page.locator(".meter").bounding_box(), 20
            page.screenshot(path=brand.ROOT / "docs/simulator.png", clip={
                "x": meter["x"] - margin, "y": meter["y"] - margin,
                "width": meter["width"] + 2 * margin, "height": meter["height"] + 2 * margin})
            dots = base64.b64encode(page.locator("#dots").screenshot()).decode()
            card = browser.new_page(viewport={"width": 1280, "height": 640})
            card.set_content(brand.card("data:image/png;base64," + dots))
            card.screenshot(path=brand.ROOT / "web/card.png")
            print("docs/simulator.png and web/card.png show: %s" % page.locator("#spoken").text_content())
        browser.close()

    print("pictures in %s" % out)
    if errors:
        print("the page reported errors: %s" % errors)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
