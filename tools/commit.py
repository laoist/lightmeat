# SPDX-License-Identifier: GPL-3.0-or-later

"""What a build is known by, which the meter shows in a row of its
settings and on its switch-on picture: its version if it was made at a release,
and otherwise its commit.

The version is written as "v0.3.0". The commit is a short hash of 7 characters,
with a + after it when files that git tracks have changed since that commit, or
when a file it does not track is where the builds take their code from. A build
made outside a git checkout, or where there is no git, has neither, and
the meter says so itself.

A build is made at a release when its commit is the one on main that raised the
version in version.txt, or made the file, and nothing has changed since that
would put the + there. That commit is the release: release-please changes version.txt
only in the pull request that makes a release, and tags the commit that pull
request becomes on main. So the commit says it, with no need of the tag, which
a workflow's checkout does not fetch and which may not have been made yet when
a workflow builds.

Where it cannot be sure, it shows the commit. It takes the commit before to see
the version rise, so a checkout that has only one commit cannot tell: a
workflow that builds what the meter shows asks for two (fetch-depth: 2). And a
commit that is not on the checkout's origin/main is no release, as a pull
request that raises the version is none until it is merged, unless it has the
release's tag on it, as a checkout of the tag alone has. The checkout's own
main does not say it: a release's commit that somebody amended is on that.

  python3 tools/commit.py       prints it. web/build.sh gives it to the
                                simulator's build.
  pio run                       platformio.ini has PlatformIO run this file
                                before it builds the board's firmware.
  python3 tools/commit.py test  the self-test, which tools/check.sh runs.

The tests are built with a stand-in, which is in platformio.ini.
"""
import os
import re
import subprocess
import sys
import tempfile


# Where the builds take whatever code they find, whether or not git tracks it: PlatformIO from
# the first four, and web/build.sh from lib and web.
BUILT_FROM = ("src", "lib", "include", "boards", "web")


def shown(folder=None):
    """What a build made from the checkout that holds this folder is known by."""
    def git(*args):
        done = subprocess.run(("git",) + args, cwd=folder, capture_output=True, text=True, check=True)
        return done.stdout.strip()

    try:
        folder = git("rev-parse", "--show-toplevel")  # version.txt is at the top of the checkout
        changed = (git("status", "--porcelain", "--untracked-files=no") or
                   git("-C", folder, "ls-files", "--others", "--exclude-standard", "--", *BUILT_FROM))
        # Cut to 7 characters even where git would give more, so the row always fits.
        commit = git("rev-parse", "--short=7", "HEAD")[:7]
    except (OSError, subprocess.CalledProcessError):
        return ""
    if changed:
        return commit + "+"

    def version(text):
        """A version's three numbers, or None if the text is not a version."""
        return tuple(map(int, text.split("."))) if re.fullmatch(r"\d+\.\d+\.\d+", text) else None

    try:
        now = version(open(os.path.join(folder, "version.txt")).read().strip())
        git("rev-parse", "--verify", "--quiet", "HEAD~1^{commit}")  # fails if that commit is not here
    except (OSError, subprocess.CalledProcessError):
        return commit
    try:
        before = version(git("show", "HEAD~1:version.txt"))
    except subprocess.CalledProcessError:
        before = None  # the commit before had no version.txt: this one is the first release
    # A release raises the version. A commit that puts it back, as a revert does, is not one.
    if not now or (before is not None and now <= before):
        return commit
    # The meter's row has room for "v99.99.99", and lib/meter/screen refuses a build with more.
    release = "v%d.%d.%d" % now

    def on(branch):
        """Whether the commit is one of that branch's. A branch that is not here says no."""
        return subprocess.run(("git", "merge-base", "--is-ancestor", "HEAD", branch), cwd=folder,
                              capture_output=True).returncode == 0

    # And a release is on main. A pull request that raises the version, as release-please's own
    # does, is not a release until it is merged. Where there is no main to look on, as in a
    # checkout of the release's tag alone, the tag says it.
    released = on("origin/main") or release in git("tag", "--points-at", "HEAD").split()
    return release if released else commit


def test():
    """Each case, in checkouts made for it. The hashes expected are the ones git gives."""
    # A hook hands its own repository on in the environment; these are other repositories.
    for name in [name for name in os.environ if name.startswith("GIT_")]:
        del os.environ[name]
    os.environ.update(GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_SYSTEM=os.devnull,
                      GIT_AUTHOR_NAME="A test", GIT_AUTHOR_EMAIL="test@example.com",
                      GIT_COMMITTER_NAME="A test", GIT_COMMITTER_EMAIL="test@example.com")

    def git(folder, *args):
        done = subprocess.run(("git",) + args, cwd=folder, capture_output=True, text=True, check=True)
        return done.stdout.strip()

    def commit(folder, files):
        for name, content in files.items():
            with open(os.path.join(folder, name), "w") as file:
                file.write(content)
        git(folder, "add", "-A")
        git(folder, "commit", "-m", "a commit")
        return git(folder, "rev-parse", "HEAD")[:7]

    def pushed(folder):
        """The checkout's main is on GitHub: its origin/main is there too."""
        git(folder, "update-ref", "refs/remotes/origin/main", "main")

    with tempfile.TemporaryDirectory() as top:
        # Not a git checkout: neither a version nor a commit.
        os.environ["GIT_CEILING_DIRECTORIES"] = top
        assert shown(top) == "", shown(top)

        work = os.path.join(top, "work")
        os.mkdir(work)
        git(work, "init", "--quiet", "--initial-branch", "main")
        # Before there is a version.txt, a build is known by its commit.
        first = commit(work, {"main.cpp": "one"})
        assert len(first) == 7 and shown(work) == first, shown(work)

        # The commit that makes version.txt is a release, as the commit that adds releases is 0.1.0.
        local = commit(work, {"version.txt": "0.1.0\n"})
        # Until it is on GitHub it is nobody's release.
        assert shown(work) == local, shown(work)
        pushed(work)
        assert shown(work) == "v0.1.0", shown(work)
        # It is the checkout that is asked, from any folder in it.
        os.mkdir(os.path.join(work, "tools"))
        assert shown(os.path.join(work, "tools")) == "v0.1.0", shown(os.path.join(work, "tools"))
        # A file git does not track changes nothing, unless it is where a build would compile it.
        open(os.path.join(work, "notes"), "w").close()
        assert shown(work) == "v0.1.0", shown(work)
        os.remove(os.path.join(work, "notes"))
        os.makedirs(os.path.join(work, "lib", "extra"))
        added = os.path.join(work, "lib", "extra", "extra.cpp")
        open(added, "w").close()
        assert shown(work) == local + "+", shown(work)
        assert shown(os.path.join(work, "tools")) == local + "+", shown(os.path.join(work, "tools"))
        os.remove(added)

        # A build with a tracked file changed is never a release: it is the commit, with its +.
        release = git(work, "rev-parse", "HEAD")[:7]
        with open(os.path.join(work, "main.cpp"), "w") as file:
            file.write("changed")
        assert shown(work) == release + "+", shown(work)
        # Nor is the release's commit with that change amended into it.
        git(work, "commit", "--quiet", "--all", "--amend", "-m", "amended")
        assert shown(work) == git(work, "rev-parse", "HEAD")[:7], shown(work)
        git(work, "reset", "--quiet", "--keep", "origin/main")

        # The commit after a release is not one, though version.txt still says 0.1.0.
        after = commit(work, {"main.cpp": "two"})
        assert shown(work) == after, shown(work)

        # The next release: release-please changes version.txt, as it writes it, with the change list.
        commit(work, {"version.txt": "0.2.0", "CHANGELOG.md": "## 0.2.0\n"})
        pushed(work)
        assert shown(work) == "v0.2.0", shown(work)

        # A checkout with that one commit cannot tell, and shows the commit. With two, it can.
        release = git(work, "rev-parse", "HEAD")[:7]
        for depth, expected in ((1, release), (2, "v0.2.0")):
            shallow = os.path.join(top, "depth-%d" % depth)
            git(top, "clone", "--quiet", "--depth", str(depth), "file://" + work, shallow)
            assert shown(shallow) == expected, "at depth %d: %s" % (depth, shown(shallow))

        # A release goes up. Taking one back, which puts version.txt back, is not the release before.
        back = commit(work, {"version.txt": "0.1.0\n", "CHANGELOG.md": ""})
        assert shown(work) == back, shown(work)
        # Up is by the numbers, not the letters: 0.10.0 is after 0.9.0.
        commit(work, {"version.txt": "0.9.0\n"})
        commit(work, {"version.txt": "0.10.0\n"})
        pushed(work)
        assert shown(work) == "v0.10.0", shown(work)

        # release-please's pull request raises the version on a branch of its own. Until it is
        # merged that commit is not on main, and a build from it is not the release it asks for.
        git(work, "checkout", "--quiet", "-b", "release-please--branches--main")
        asked = commit(work, {"version.txt": "0.11.0\n"})
        assert shown(work) == asked, shown(work)

        def fetched(name, ref):
            """A checkout of one branch or tag and nothing else, as a workflow makes for it."""
            folder = os.path.join(top, name)
            os.mkdir(folder)
            git(folder, "init", "--quiet")
            git(folder, "fetch", "--quiet", "--depth", "2", "file://" + work, ref)
            git(folder, "checkout", "--quiet", "--detach", ref.split(":")[1])
            return folder

        # A workflow that runs for a pull request has the pull request and no main to find it on.
        pull = fetched("pull", "+refs/heads/release-please--branches--main:refs/remotes/pull/1/merge")
        assert shown(pull) == asked, shown(pull)
        # Merged, it is the release.
        git(work, "checkout", "--quiet", "main")
        git(work, "merge", "--quiet", "--ff-only", "release-please--branches--main")
        pushed(work)
        assert shown(work) == "v0.11.0", shown(work)
        # A checkout of the release's tag alone has no main beside it. The tag says it.
        git(work, "tag", "v0.11.0")
        tagged = fetched("tagged", "+refs/tags/v0.11.0:refs/tags/v0.11.0")
        assert shown(tagged) == "v0.11.0", shown(tagged)

        # A version.txt that does not hold a version makes no release.
        odd = commit(work, {"version.txt": "soon\n"})
        assert shown(work) == odd, shown(work)
        # Nor does taking version.txt away.
        os.remove(os.path.join(work, "version.txt"))
        gone = commit(work, {})
        assert shown(work) == gone, shown(work)
    print("commit: the self-test passed")


try:
    Import("env")  # only PlatformIO's build has this: it hands over what it builds with
except NameError:
    if sys.argv[1:] == ["test"]:
        test()
    else:
        print(shown())
else:
    # Every file is given it, so the first build after a commit builds them all again.
    env.Append(CPPDEFINES=[("LIGHTMEAT_COMMIT", env.StringifyMacro(shown()))])
