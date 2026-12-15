"""Saves pictures of the simulator page in a few states, to be looked at before
a change to the page or to what the screen shows is pushed.

  web/build.sh _site
  .venv/bin/python tools/screenshots.py _site [folder for the pictures]

Needs Playwright and its browser, once:

  python3 -m venv .venv && .venv/bin/pip install playwright
  .venv/bin/playwright install chromium

It is for looking, not a check: web/smoke.js is the check. It fails only if the
page does not load or reports an error.
"""
import functools
import http.server
import pathlib
import sys
import tempfile
import threading

from playwright.sync_api import sync_playwright


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


def main():
    site = sys.argv[1] if len(sys.argv) > 1 else "_site"
    out = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp(prefix="lightmeat-"))
    out.mkdir(parents=True, exist_ok=True)

    # The page fetches its WebAssembly, which a browser only allows over HTTP.
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=site))
    threading.Thread(target=server.serve_forever, daemon=True).start()

    errors = []
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        page = browser.new_page(viewport={"width": 760, "height": 900}, device_scale_factor=2)
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.clock.install()  # so the 30 seconds before sleep can be skipped
        page.goto("http://127.0.0.1:%d/" % server.server_port)
        page.wait_for_function("document.getElementById('spoken').textContent !== ''")

        def shot(name):
            page.wait_for_timeout(200)
            page.screenshot(path=out / (name + ".png"), full_page=True)
            page.locator("#dots").screenshot(path=out / (name + "-screen.png"))
            print("%-22s %s" % (name, page.locator("#spoken").text_content()))

        def scene(ev):
            page.locator("#scene").evaluate(
                "(slider, ev) => { slider.value = ev; slider.dispatchEvent(new Event('input')); }", ev)

        shot("1-new")

        page.click("#read")
        page.wait_for_timeout(1000)
        shot("2-bright-sun")

        scene(1)
        page.click("#read")
        page.wait_for_timeout(4000)
        shot("3-dim-long-time")

        page.click("#click")
        shot("4-knob-on-next-value")

        page.click("#hold")
        page.wait_for_timeout(1200)
        shot("5-settings")
        page.click("#click")  # a click moves to the next setting; a turn would change this one
        page.wait_for_timeout(300)
        shot("6-settings-next")
        page.click("#hold")
        page.wait_for_timeout(1200)

        page.check("#real")
        shot("7-real-size")

        page.clock.fast_forward(31000)
        shot("8-asleep")
        browser.close()

    print("pictures in %s" % out)
    if errors:
        print("the page reported errors: %s" % errors)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
