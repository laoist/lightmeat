# SPDX-License-Identifier: GPL-3.0-or-later

"""PROTOTYPE for #74, to be thrown away: one picture of every variant of the plug.

  web/build.sh _site
  <main checkout>/.venv/bin/python tools/prototype_plug_shots.py _site <folder>

Writes <folder>/plug-sheet.png: for each of the three drawings of the plug, the main screen with
the plug alone, with the plug and the battery mark side by side, and the same on the widest top
line there is, each beside its top right corner enlarged. By turns has no picture of its own: its
two screens are the plug alone and the battery mark alone, one at each turn.
"""
import functools
import http.server
import pathlib
import sys
import threading

from playwright.sync_api import sync_playwright


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


SHEET = """<!doctype html><body style="margin:16px;background:#fff;font:14px system-ui,sans-serif">
<h2 style="margin:0 0 4px">#74 prototype: the plug on the main screen</h2>
<p style="margin:0 0 12px">Each screen at 3 dots to the dot, and its top right corner at 10. "By turns"
shows the plug alone at one turn and the battery mark alone at the next.</p>
<table id="sheet" style="border-collapse:collapse"></table>
<script>
const frames = %s;
const sheet = document.getElementById('sheet');
for (const [caption, source, fits] of frames) {
  const image = new Image();
  image.src = source;
  const row = sheet.insertRow();
  row.insertCell().innerHTML = '<div style="width:230px;padding-right:12px">' + caption +
    (fits ? '' : '<br><b style="color:#c00">DOES NOT FIT</b>') + '</div>';
  for (const [x, y, w, h, scale] of [[0, 0, 128, 64, 3], [80, 0, 48, 13, 10]]) {
    const canvas = document.createElement('canvas');
    canvas.width = w * scale;
    canvas.height = h * scale;
    canvas.style.margin = '4px 12px 4px 0';
    row.insertCell().append(canvas);
    image.decode().then(() => {
      const context = canvas.getContext('2d');
      context.imageSmoothingEnabled = false;
      context.drawImage(image, x, y, w, h, 0, 0, w * scale, h * scale);
    });
  }
}
</script>"""


def main():
    site, out = sys.argv[1], pathlib.Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=site))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    frames = []
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()

        def meter(look, share, low, film=None):
            """A page with that variant, a reading taken, and the screen left at the marks' turn."""
            page = browser.new_page(viewport={"width": 760, "height": 900})
            page.goto("http://127.0.0.1:%d/?plug=%d&share=%s" % (server.server_port, look, share))
            page.wait_for_function("document.getElementById('spoken').textContent !== ''")
            page.wait_for_timeout(1200)  # the switch-on picture's second
            if film:
                page.click("#settings")
                page.wait_for_timeout(300)
                page.evaluate("meter.turnTo('Film', 1)")
                page.click("#click")
                page.wait_for_timeout(300)
                page.evaluate("name => meter.turnTo(name, 1)", film)
                page.click("#click")  # which loads it, and goes back to the main screen
                page.wait_for_timeout(300)
            if low:
                page.locator("#battery").evaluate(
                    "slider => { slider.value = 3.42; slider.dispatchEvent(new Event('input')); }")
                page.wait_for_timeout(1200)  # the battery is read once a second
            page.click("#read")
            page.wait_for_timeout(800)
            return page

        def dots(page):
            return page.evaluate("document.getElementById('dots').toDataURL()")

        def at_marks_turn(page):
            before = dots(page)
            page.wait_for_function("was => document.getElementById('dots').toDataURL() !== was", arg=before)
            page.wait_for_timeout(100)
            return dots(page), page.evaluate("meter.fits()")

        page = meter(1, "side", low=False)
        page.uncheck("#plugIn")
        page.click("#read")
        page.wait_for_timeout(800)
        frames.append(("Today, for scale: the rated ISO", dots(page), True))
        page.close()
        page = meter(1, "side", low=True)
        page.uncheck("#plugIn")
        page.click("#read")
        page.wait_for_timeout(800)
        frames.append(("Today, for scale: the battery mark at its turn", *at_marks_turn(page)))
        page.close()

        names = ["on its side, solid", "standing", "on its side, in outline"]
        for look in (1, 2, 3):
            name = "<b>Plug %d</b>: %s<br>" % (look, names[look - 1])
            for caption, low, film in (("plugged in", False, None),
                                       ("low and plugged in, side by side", True, None),
                                       ("the same, on the widest top line", True, "Fomapan 400")):
                page = meter(look, "side", low, film)
                frames.append((name + caption, *at_marks_turn(page)))
                print("plug %d, %s: %s" % (look, caption, page.locator("#spoken").text_content()))
                page.close()

        import json
        sheet = browser.new_page(viewport={"width": 1200, "height": 800})
        sheet.set_content(SHEET % json.dumps(frames))
        sheet.wait_for_timeout(500)
        sheet.screenshot(path=out / "plug-sheet.png", full_page=True)
        print(out / "plug-sheet.png")
        browser.close()
    server.shutdown()


if __name__ == "__main__":
    main()
