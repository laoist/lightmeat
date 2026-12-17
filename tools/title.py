# SPDX-License-Identifier: GPL-3.0-or-later

"""Whether a title is in the project's form: a kind, a colon, a space and a
sentence. It is Conventional Commits (https://www.conventionalcommits.org/en/v1.0.0/)
with no scope, and CONTRIBUTING.md says which kind is which.

  feat: add a settings button
  feat!: store a film by its name     the ! marks a change that breaks something

This is the one copy of the rule. The kinds are in lower case, which is stricter
than Conventional Commits asks: release-please reads them so, and "Feat" would
be left out of the change list without a word.

  python3 tools/title.py pull-request "feat: add a film"
      A pull request's title, which becomes the title of its squashed commit. The
      workflow in .github/workflows/title.yml runs this.
  python3 tools/title.py commit "fixup! feat: add a film"
      A commit's title. .githooks/commit-msg runs this. A commit that git will
      squash into another is let through, if the other's title is in the form.
  python3 tools/title.py test
      The self-test, which tools/check.sh runs.

It exits 0 for a title in the form. Any other it refuses: it says what is wrong,
shows a right one and exits 1. Only the form is checked, not the sentence.
"""
import json
import os
import subprocess
import sys
import tempfile

KINDS = ("feat", "fix", "docs", "test", "refactor", "perf", "build", "ci", "chore")
# What git puts before the title of a commit it is to squash into another (git rebase --autosquash).
TO_BE_SQUASHED = ("fixup! ", "squash! ", "amend! ")


def wrong(title, commit=False):
    """What is wrong with a title, or None if it is in the form."""
    if not title:
        return "it is empty"
    if "\n" in title:
        return "it is more than one line"
    squashed = title.startswith(TO_BE_SQUASHED)
    if squashed and not commit:
        return "it is a commit for git to squash into another, which is not what the change is called"
    if squashed:
        return wrong(title.split(" ", 1)[1], commit)
    if title.startswith('Revert "'):
        return ("git wrote it for a revert, which has no kind: say what kind of change the revert is, "
                'as in fix: revert "add a settings button"')
    if title.startswith("Merge "):
        return "it is a merge, and the history here is one line: rebase instead"
    start, colon, sentence = title.partition(":")
    kind = start.removesuffix("!")
    if not colon or " " in kind:
        return "it does not start with a kind"
    if "(" in kind:
        return "it has a scope, and none are used here"
    if kind not in KINDS:
        return '"%s" is not one of the kinds, which are in lower case' % kind
    if not sentence.strip():
        return "it has no sentence after the kind"
    if sentence[0] != " " or sentence[1] == " ":
        return "the colon is followed by one space and then the sentence"
    return None


def test():
    """Titles that pass, and titles that are refused, each for the reason it should be."""
    passes = [
        "feat: add a settings button, and retire holding the knob",
        "fix!: store a film by its name",
        # What release-please calls its pull request (release-please-config.json takes the scope out
        # of its title), and what GitHub makes of that when it squashes it.
        "chore: release 0.2.0",
        "chore: release 0.2.0 (#34)",
        # Quotes, backticks and $(...) in a sentence are only text.
        "docs: say what `tools/check.sh` \"does\" and why '$(pio run)' is in it",
    ] + [kind + ": a sentence" for kind in KINDS]
    for title in passes:
        assert wrong(title) is None, "%r was refused: %s" % (title, wrong(title))
        assert wrong(title, commit=True) is None, "%r was refused as a commit's title" % title

    refused = [
        ("Add a settings button, and retire holding the knob", "does not start with a kind"),
        ("Add a film: Tri-X 400",                             "does not start with a kind"),
        ("",                                                  "is empty"),
        ("feat(films): add Tri-X 400",                        "scope"),
        ("chore(main): release 0.2.0",                        "scope"),  # release-please's own default
        ("feature: add a settings button",                    '"feature" is not one of the kinds'),
        ("Feat: add a settings button",                       '"Feat" is not one of the kinds'),
        ("revert: add a settings button",                     '"revert" is not one of the kinds'),
        ("feat!!: add a settings button",                     '"feat!" is not one of the kinds'),
        ("feat : add a settings button",                      "does not start with a kind"),
        ("feat:add a settings button",                        "one space"),
        ("feat:  add a settings button",                      "one space"),
        ("feat:",                                             "no sentence"),
        ("feat: ",                                            "no sentence"),
        ("feat: add a film\n\nfeat: and another",             "more than one line"),
        ('Revert "feat: add a settings button"',              "git wrote it for a revert"),
        ("Merge branch 'main' into films",                    "merge"),
        ("fixup! feat: add a settings button",                "squash"),
    ]
    for title, why in refused:
        assert why in (wrong(title) or ""), "%r: expected %r, got %r" % (title, why, wrong(title))

    # A commit that git will squash into another is let through as a commit, if the title it
    # will be squashed into is in the form. A revert and a merge are refused as commits too.
    for title in ("fixup! feat: add a settings button", "squash! fixup! fix: a sentence",
                  "amend! docs: a sentence"):
        assert wrong(title, commit=True) is None, "%r was refused as a commit's title" % title
    for title, why in (("fixup! Add a settings button", "does not start with a kind"),
                       ('Revert "feat: add a settings button"', "git wrote it for a revert"),
                       ("Merge branch 'main' into films", "merge")):
        assert why in (wrong(title, commit=True) or ""), "%r as a commit's title" % title

    # The workflow hands over a pull request's title, which anyone can write, in a variable of
    # the environment. A title that would run a command if it were written into the shell's
    # line is only text this way: it runs nothing, and is judged as any other.
    with tempfile.TemporaryDirectory() as folder:
        run = [sys.executable, os.path.abspath(__file__), "pull-request"]
        for title, status in (("feat: add `touch ran` and $(touch ran) and \"; touch ran; \"", 0),
                              ("$(touch ran)`touch ran`'; touch ran; '\"; touch ran; \"", 1),
                              ("feat: add a film\ntouch ran", 1),
                              ("test", 1)):  # one of this script's own words is a title too
            done = subprocess.run(["sh", "-c", '"$@" "$TITLE"', "sh"] + run, cwd=folder,
                                  env={**os.environ, "TITLE": title}, capture_output=True, text=True)
            assert done.returncode == status, "%r exited %d: %s" % (title, done.returncode, done.stderr)
            assert not os.listdir(folder), "%r ran a command" % title
            # A refusal says what is wrong and shows a right one.
            assert status == 0 or "feat: add a settings button" in done.stderr, done.stderr

    # The kinds the change list shows are three of the kinds, as release-please is told them.
    config = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../release-please-config.json")
    listed = [section["type"] for section in json.load(open(config))["changelog-sections"]]
    assert listed == ["feat", "fix", "perf"] and set(listed) <= set(KINDS), listed
    print("title: the self-test passed")


def main():
    if sys.argv[1:] == ["test"]:
        return test()
    # The title is never read as anything but a title, whatever it says.
    if len(sys.argv) != 3 or sys.argv[1] not in ("pull-request", "commit"):
        sys.exit(__doc__)
    commit, title = sys.argv[1] == "commit", sys.argv[2]
    why = wrong(title, commit)
    if why:
        sys.exit('title: "%s" is not in the form: %s.\n'
                 "A title is a kind, a colon, a space and a sentence, as in\n"
                 "  feat: add a settings button\n"
                 "The kinds are %s and %s. CONTRIBUTING.md says which is which."
                 % (title, why, ", ".join(KINDS[:-1]), KINDS[-1]))


if __name__ == "__main__":
    main()
