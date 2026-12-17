# SPDX-License-Identifier: GPL-3.0-or-later

"""Which licence a file is under, and whether every file says so. The project
has three licences, and CONTRIBUTING.md, "Licences", says which covers what.
This is the one copy of that rule. It fails if:

- a file git tracks does not state its licence: in a line of its own, among its
  first ten, or by its path in REUSE.toml if its kind cannot hold such a line;
- a file states a licence other than the one its place takes, or states it in
  both ways;
- no rule says which licence the file's place takes. A new place is given one
  on purpose, in wanted() below and in CONTRIBUTING.md;
- REUSE.toml gives a licence to anything but a file git tracks, named by its
  whole path. A pattern would cover files nobody had decided;
- a licence's text at the root, where GitHub looks for it, is not the same as
  its text in LICENSES/, where the REUSE specification has it;
- the copyright holder is not written the same in every table of REUSE.toml and
  in the README's "Licence".

  python3 tools/licences.py       checks them. tools/check.sh runs this.
  python3 tools/licences.py test  the self-test, which tools/check.sh runs too.

A tool that draws a file takes the file's line from here, with notice().

The form is the REUSE specification's (https://reuse.software/spec-3.3/), and
its own tool, reuse lint, reads the same lines: tools/check.sh runs it where it
is installed. That tool cannot know which licence a place takes, and this does
not read a pattern or a second table as it would, which is why REUSE.toml may
name only whole paths here.
"""
import pathlib
import re
import subprocess
import sys
import tomllib

ROOT = pathlib.Path(__file__).resolve().parent.parent
GPL, CERN, CC = "GPL-3.0-or-later", "CERN-OHL-S-2.0", "CC-BY-SA-4.0"
# Each licence's text at the root. Its other copy is LICENSES/<the licence>.txt.
TEXTS = {GPL: "LICENSE", CERN: "LICENSE-CERN-OHL-S-2.0.txt", CC: "LICENSE-CC-BY-SA-4.0.txt"}
# The tag a licence is stated with. It is written here once and never with a licence after it,
# so that nothing reads a line of this file's code as a statement of this file's licence.
TAG = "SPDX-License-Identifier"
HOLDER = "SPDX-FileCopyrightText"

DESIGN = ("docs/build.md", "docs/wiring.svg", "docs/case.png")
PICTURES = (".png", ".jpg", ".jpeg", ".gif", ".webp", ".svg")
CODE = ("src", "lib", "web", "test", "tools", ".github", ".githooks")
BUILD = ("platformio.ini", ".gitignore", "REUSE.toml", "release-please-config.json",
         ".release-please-manifest.json", "version.txt")


def wanted(path):
    """The licence a file takes by where it is, or None if no rule covers it."""
    top = path.split("/")[0]
    # The design of the case and the wiring: all of case/, and the design written out and drawn.
    if top == "case" or path in DESIGN:
        return CERN
    # A document, or a picture: docs/, a Markdown file at the root, a picture anywhere else.
    if top == "docs" or path.endswith(PICTURES) or (top == path and path.endswith(".md")):
        return CC
    # The firmware, the simulator, the tests, the tools, the workflows, the hooks, the build's own files.
    if top in CODE or path in BUILD:
        return GPL
    return None


def notice(path):
    """The line a file states its licence with, less the marks of its kind of comment."""
    return "%s: %s" % (TAG, wanted(path))


def stated(text):
    """The licence a file's own line gives, or None if none of its first ten lines is one."""
    found = re.search(r"%s: (\S+)" % TAG, "\n".join(text.splitlines()[:10]))
    return found and found[1]


def problems(files, table):
    """What is wrong. `files` is each tracked file's text by its path, and
    `table` is the licence REUSE.toml gives each path it names."""
    found = []
    for path in sorted(files):
        want, own, listed = wanted(path), stated(files[path]), table.get(path)
        if want is None:
            found.append("%s: no rule says which licence a file there takes. Give its place one in "
                         "tools/licences.py and in CONTRIBUTING.md" % path)
        elif own and listed:
            found.append("%s states its licence itself, so it does not belong in REUSE.toml" % path)
        elif not (own or listed):
            found.append('%s does not state its licence. Where it is takes %s: give it the line "%s" in a '
                         "comment near its top, or name it in REUSE.toml if it cannot hold one"
                         % (path, want, notice(path)))
        elif (own or listed) != want:
            found.append("%s states %s, and where it is takes %s" % (path, own or listed, want))
    for path in sorted(set(table) - set(files)):
        found.append("REUSE.toml gives a licence to %s, which is not a file git tracks. It names "
                     "each file by its whole path, and no pattern" % path)
    return found


def test():
    """Each place takes the licence CONTRIBUTING.md gives it, and each fault is found."""
    places = [
        ("src/main.cpp", GPL), ("lib/meter/meter.h", GPL), ("web/index.html", GPL), ("test/driver.h", GPL),
        ("tools/draw_wiring.py", GPL),               # a script that draws a picture is a tool
        (".github/workflows/test.yml", GPL), (".github/pull_request_template.md", GPL),
        (".githooks/pre-commit", GPL), ("platformio.ini", GPL), ("version.txt", GPL),
        ("case/lightmeat.scad", CERN), ("case/build.sh", CERN), ("case/trials/README.md", CERN),
        ("case/trials/deck/back.png", CERN),         # a picture of the case is the case's design
        ("docs/wiring.svg", CERN), ("docs/case.png", CERN), ("docs/build.md", CERN),
        ("docs/spec-v1.md", CC), ("docs/screens/main.svg", CC), ("docs/mark.svg", CC),
        ("README.md", CC), ("CHANGELOG.md", CC),
        ("web/card.png", CC),                        # a picture, though it is beside the page
        ("Makefile", None), ("hardware/board.kicad_pcb", None),
    ]
    for path, licence in places:
        assert wanted(path) == licence, "%s takes %s, not %s" % (path, wanted(path), licence)

    line = "%s: %s" % (TAG, GPL)
    for text in ("// %s\n\n#pragma once\n" % line, "#!/bin/sh\n# %s\n\nset -e\n" % line,
                 "<!DOCTYPE html>\n<!--\n  %s\n-->\n" % line, "; %s\n[platformio]\n" % line,
                 "---\nstatus: accepted\n---\n\n# A title\n\n<!-- %s -->\n" % line):
        assert stated(text) == GPL, "%r: found %r" % (text, stated(text))
    # A line further down is something the file says about another, not about itself.
    assert stated("\n" * 10 + "# " + line) is None
    assert stated("#pragma once\n") is None

    files = {"lib/a.h": "// %s\n" % line, "docs/a.md": "# A\n\n<!-- %s: %s -->\n" % (TAG, CC),
             "docs/a.png": "\x89PNG"}
    assert problems(files, {"docs/a.png": CC}) == []
    faults = [
        (dict(files, **{"lib/b.h": "#pragma once\n"}), {"docs/a.png": CC}, "lib/b.h does not state"),
        (files, {},                                                       "docs/a.png does not state"),
        (dict(files, **{"docs/b.md": "<!-- %s -->\n" % line}), {"docs/a.png": CC}, "docs/b.md states " + GPL),
        (files, {"docs/a.png": GPL},                                      "docs/a.png states " + GPL),
        (files, {"docs/a.png": CC, "lib/a.h": GPL},                       "lib/a.h states its licence itself"),
        (files, {"docs/a.png": CC, "docs/*.png": CC},                     "docs/*.png, which is not a file"),
        (dict(files, **{"notes.txt": "# %s\n" % line}), {"docs/a.png": CC}, "notes.txt: no rule"),
    ]
    for tracked, table, why in faults:
        found = problems(tracked, table)
        assert len(found) == 1 and why in found[0], "expected %r, got %r" % (why, found)


if __name__ == "__main__":
    if sys.argv[1:] == ["test"]:
        sys.exit(test())
    tracked = subprocess.run(["git", "ls-files"], cwd=ROOT, check=True, capture_output=True, text=True).stdout.split("\n")
    # The licences' own texts are not under the licences.
    texts = set(TEXTS.values()) | {"LICENSES/%s.txt" % licence for licence in TEXTS}
    files = {path: (ROOT / path).read_bytes()[:4096].decode("utf-8", "replace")
             for path in tracked if path and path not in texts and (ROOT / path).is_file()}
    tables = tomllib.loads((ROOT / "REUSE.toml").read_text())["annotations"]
    table = {path: each[TAG] for each in tables if TAG in each
             for path in ([each["path"]] if isinstance(each["path"], str) else each["path"])}
    found = problems(files, table)
    for licence, name in TEXTS.items():
        copy = ROOT / "LICENSES" / (licence + ".txt")
        if not copy.is_file() or copy.read_bytes() != (ROOT / name).read_bytes():
            found.append("%s and LICENSES/%s.txt are not the same text" % (name, licence))
    holders = {each.get(HOLDER) for each in tables}
    # The REUSE tool would read the line sought here as this file's own, were it not told to pass over it.
    # REUSE-IgnoreStart
    said = "Copyright © %s." % min(holders, default=None)
    # REUSE-IgnoreEnd
    if len(holders) != 1 or None in holders:
        found.append("REUSE.toml does not give every table the same one copyright holder")
    elif said not in (ROOT / "README.md").read_text():
        found.append('the README\'s "Licence" does not say "%s", as REUSE.toml has it' % said)
    for fault in found:
        print("licences: " + fault)
    sys.exit(1 if found else 0)
