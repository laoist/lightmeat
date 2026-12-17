# SPDX-License-Identifier: GPL-3.0-or-later

"""Writes the summary page of a workflow run on GitHub.

  python3 tools/summary.py tests report.json    from pio test --json-output-path
  python3 tools/summary.py firmware build.log   from pio run -e xiao

The summary goes to the file GitHub names in GITHUB_STEP_SUMMARY, or to the
screen when run by hand. A failed test is also printed as an annotation, which
GitHub shows against the line of the test.
"""
import json
import os
import re
import sys


def tests(path):
    report = json.load(open(path))
    suites = [suite for suite in report["test_suites"] if suite["status"] != "SKIPPED"]
    total = sum(suite["testcase_nums"] for suite in suites)
    failed = []
    for suite in suites:
        cases = [case for case in suite["test_cases"] if case["status"] == "FAILED"]
        # A suite that failed with no failed test did not build or crashed.
        failed += cases or [case for case in suite["test_cases"] if case["status"] == "ERRORED"]

    if failed:
        lines = ["### ❌ %d failed" % len(failed), ""]
    else:
        lines = ["### ✅ %d tests passed in %.0f seconds" % (total, report["duration"]), ""]

    lines += ["| Suite | Tests | Result | Time |", "|---|---:|---|---:|"]
    for suite in sorted(suites, key=lambda suite: suite["test_name"]):
        result = "✅ passed" if suite["status"] == "PASSED" else "❌ " + suite["status"].lower()
        lines.append("| %s | %d | %s | %.1f s |" % (
            suite["test_name"].removeprefix("test_"), suite["testcase_nums"], result, suite["duration"]))

    if failed:
        lines += ["", "#### What failed", ""]
    for case in failed:
        why = case["message"] or case["exception"] or "no message"
        name = case["name"].removeprefix("test_").replace("_", " ")
        source = case["source"]
        where = "%s:%d" % (source["file"], source["line"]) if source else ""
        lines.append("- **%s**: %s %s" % (name, why, ("(`%s`)" % where) if where else ""))
        if source:
            print("::error file=%s,line=%d,title=Test failed::%s: %s" % (source["file"], source["line"], name, why))
    return lines


def firmware(path):
    log = open(path).read()
    lines = ["### Firmware for the Seeed XIAO ESP32-S3", "",
             "| | Used | Available | |", "|---|---:|---:|---:|"]
    for part in ("Flash", "RAM"):
        found = re.search(part + r":\s+\[.*?\]\s+([\d.]+)% \(used (\d+) bytes from (\d+) bytes\)", log)
        assert found, "no %s line in the build's output: has PlatformIO changed its wording?" % part
        percent, used, available = found.groups()
        lines.append("| %s | %d KB | %d KB | %s%% |" % (part, int(used) // 1024, int(available) // 1024, percent))
    return lines


def main():
    lines = {"tests": tests, "firmware": firmware}[sys.argv[1]](sys.argv[2])
    out = os.environ.get("GITHUB_STEP_SUMMARY")
    with open(out, "a") if out else sys.stdout as page:
        page.write("\n".join(lines) + "\n\n")


if __name__ == "__main__":
    main()
