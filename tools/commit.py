"""The commit a build is made from, which the meter shows as the last row of its
settings.

It is a short hash of 7 characters, with a + after it when files that git tracks
have changed since that commit. A build made outside a git checkout, or where
there is no git, has none, and the meter says so itself.

  python3 tools/commit.py   prints it. web/build.sh gives it to the simulator's
                            build.
  pio run                   platformio.ini has PlatformIO run this file before
                            it builds the board's firmware.

The tests are built with a stand-in, which is in platformio.ini.
"""
import subprocess


def commit():
    def git(*args):
        done = subprocess.run(("git",) + args, capture_output=True, text=True, check=True)
        return done.stdout.strip()

    try:
        changed = git("status", "--porcelain", "--untracked-files=no")
        # Cut to 7 characters even where git would give more, so the row always fits.
        return git("rev-parse", "--short=7", "HEAD")[:7] + ("+" if changed else "")
    except (OSError, subprocess.CalledProcessError):
        return ""


try:
    Import("env")  # only PlatformIO's build has this: it hands over what it builds with
except NameError:
    print(commit())
else:
    # Every file is given it, so the first build after a commit builds them all again.
    env.Append(CPPDEFINES=[("LIGHTMEAT_COMMIT", env.StringifyMacro(commit()))])
