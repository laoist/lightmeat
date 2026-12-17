# SPDX-License-Identifier: GPL-3.0-or-later

"""Checks that the workflows in .github/workflows/ are safe against anything a
pull request from outside could try. It fails, naming the file and the line, if:

- a workflow starts on pull_request_target, which runs a pull request beside a
  token that can write;
- an action is not pinned to a full commit, with its version in a comment
  beside it. A workflow or action of this repo's own, named by its path, has
  nothing to pin;
- a workflow does not state its permissions, which would leave its jobs with
  whatever the repository's setting gives;
- a job that a pull request can start may write. The one way for such a job to
  write is to be kept to main, with if: github.ref == 'refs/heads/main';
- a ${{ }} is written into a run: block. What it stands for is put into the
  script before the shell reads it, so text that anyone can write, such as a
  pull request's title, would be run as commands. It goes in env: and the
  script uses the variable.

  python3 tools/workflows.py       checks them. tools/check.sh runs this.
  python3 tools/workflows.py test  the self-test, which tools/check.sh runs too.

It reads the files a line at a time and trusts their layout, which is the one
they all have: two spaces a level, so a job's name is two spaces in under jobs:
and what the job has is four. A workflow that only another calls is judged by
its own "on:", so nothing here stops it asking to write; GitHub does, by giving
it no more than the job that calls it has. GitHub's own code scanning reads the
workflows too; this is the same guard before a commit.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MAIN_ONLY = "if: github.ref == 'refs/heads/main'"


def problems(text):
    """What is wrong in one workflow: a list of (line number, what)."""
    found = []
    stated = starts_on_pull_request = False
    writes = []           # each permission to write: (line number, the job it is in, or None)
    kept_to_main = set()  # the jobs that run on main and nowhere else
    section = job = None  # where the line is: under which top-level key, and in which job
    script = None         # in a run: block that goes on over lines, how far in its key is
    for number, line in enumerate(text.splitlines(), 1):
        indent = len(line) - len(line.lstrip(" "))
        # A script is what follows run: on its line and every line after that is further in
        # than run: is, however the script is written: after a | or a >, or with neither.
        if script is None or (line.strip() and indent <= script):
            run = re.match(r"( *(?:- )?)run:", line)
            script = len(run[1]) if run else None
        if script is not None:
            # In a script a # starts the shell's comment, not the workflow's, and GitHub fills
            # in a ${{ }} there as anywhere.
            if "${{" in line:
                found.append((number, "a ${{ }} is written into a script, where what it stands for "
                                      "could run as commands: put it in env: and use the variable"))
            continue

        uses = re.match(r"\s*(?:- )?uses:\s*(\S+)(.*)", line)
        if uses and not uses[1].startswith("./"):
            if not re.fullmatch(r"[^@]+@(?:[0-9a-f]{40}|[0-9a-f]{64})", uses[1]):
                found.append((number, "%s is not pinned to a full commit" % uses[1]))
            elif not re.match(r"\s+# v\d", uses[2]):
                found.append((number, "%s has no version in a comment beside its commit" % uses[1]))

        line = re.sub(r"(^|\s)#.*", "", line).rstrip()
        if "pull_request_target" in line:
            found.append((number, "pull_request_target runs a pull request beside a token that can "
                                  "write: use pull_request"))
        key = re.match(r" *[\"']?([\w-]+)[\"']?:", line)
        if key and indent == 0:
            section, job = key[1], None
            stated = stated or section == "permissions"
        if section == "on" and re.search(r"\bpull_request\b", line):
            starts_on_pull_request = True
        if section == "jobs" and key and indent == 2:
            job = key[1]
        if job and line == "    " + MAIN_ONLY:
            kept_to_main.add(job)
        # A permission to write, on a line of its own or in braces, in quotes or not.
        if re.search(r"[\w-]: *[\"']?write(-all)?[\"']? *([,}]|$)", line):
            writes.append((number, job))

    if not stated:
        found.append((1, "the workflow does not state its permissions"))
    if starts_on_pull_request:
        found += [(number, "a pull request can start this workflow, and here it may write: take the "
                           "permission away, or keep the job to main with " + MAIN_ONLY)
                  for number, job in writes if job not in kept_to_main]
    return sorted(found)


GOOD = """\
name: Good
on:
  push:
    branches: [main]
  pull_request:

permissions:
  contents: read

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1  # v7.0.1
      - uses: ./.github/actions/ours
      - name: Say the title
        env:
          TITLE: ${{ github.event.pull_request.title }}
        run: echo "$TITLE"
      - run: |
          echo one
          echo two
  publish:
    if: github.ref == 'refs/heads/main'
    permissions:
      pages: write
    uses: ./.github/workflows/ours.yml
    with:
      ref: ${{ github.sha }}
"""


def test():
    """The good workflow passes, and one thing wrong in it at a time is found, at its line."""
    assert problems(GOOD) == [], problems(GOOD)

    def changed(old, new):
        assert GOOD.count(old) == 1, old
        return GOOD.replace(old, new)

    # A commit's name is 40 characters, or 64 in a repository that uses SHA-256.
    pin = "3d3c42e5aac5ba805825da76410c181273ba90b1"
    assert problems(changed(pin, pin + 24 * "0")) == []

    bad = [
        # what is wrong                    where this is                        and this is written                         line  it says
        ("pull_request_target",            "  pull_request:",                   "  pull_request_target:",                      5, "pull_request_target"),
        ("a tag, not a commit",            "@" + pin + "  # v7.0.1",            "@v7",                                        14, "pinned"),
        ("a short commit",                 pin,                                 pin[:7],                                      14, "pinned"),
        ("no version beside the commit",   "  # v7.0.1",                        "",                                           14, "version"),
        ("no permissions",                 "permissions:\n  contents: read\n",  "",                                            1, "permissions"),
        ("a workflow that may write",      "  contents: read",                  "  contents: write",                           8, "write"),
        ("a workflow that may write all",  "permissions:\n  contents: read",    "permissions: write-all",                      7, "write"),
        ("a job that may write",           "    " + MAIN_ONLY + "\n",           "",                                           25, "write"),
        ("a job kept to more than main",   MAIN_ONLY,                           MAIN_ONLY + " || true",                       26, "write"),
        ("an event in a script",           '"$TITLE"',                          '"${{ github.event.pull_request.title }}"',   19, "env:"),
        ("a branch's name in a script",    "echo two",                          "echo ${{ github.head_ref }}",                22, "env:"),
        ("an output in a script",          "echo one",                          "echo ${{ steps.release.outputs.tag_name }}", 21, "env:"),
        # The same things, laid out in the other ways YAML allows.
        ("writing, in braces",             "permissions:\n  contents: read",    "permissions: { contents: write }",            7, "write"),
        ("writing, in quotes",             "  contents: read",                  "  contents: 'write'",                         8, "write"),
        ("a script under a comment",       "run: |\n          echo one",        "run: |  # two\n          echo ${{ a }}",     21, "env:"),
        ("a script on the line after",     'run: echo "$TITLE"',                "run:\n          echo ${{ a }}",              20, "env:"),
    ]
    quoted = changed("on:\n", '"on":\n')
    found = problems(quoted.replace("  contents: read", "  contents: write"))
    assert problems(quoted) == [] and [line for line, what in found] == [8], 'a quoted "on": %s' % found
    assert problems(changed("  build:\n", "  build:\n    name: write the firmware\n")) == []
    for what, old, new, line, word in bad:
        found = problems(changed(old, new))
        assert len(found) == 1 and found[0][0] == line and word in found[0][1], "%s: %s" % (what, found)
    print("workflows: the self-test passed")


def main():
    if sys.argv[1:] == ["test"]:
        return test()
    failed = False
    for path in sorted((ROOT / ".github/workflows").glob("*.y*ml")):
        for line, what in problems(path.read_text()):
            print("%s:%d: %s" % (path.relative_to(ROOT), line, what))
            failed = True
    if failed:
        sys.exit("workflows: a workflow is not safe against a pull request from outside")


if __name__ == "__main__":
    main()
