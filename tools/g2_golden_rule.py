"""g2.md 4.1: with the » on, a golden of a test that existed before G2 may change only when that test

STATUS: one-off (G2 milestone (base 2a5c686); done). Not run by tools/gate.py; kept for the record.
drew a » or opened a list (its count in work/more_counts.txt is above 0), or it is l1_fuzz.

    python tools/g2_golden_rule.py [BASE]      BASE: the commit before G2 (default 2a5c686)

Compares tests/golden/hashes.txt and hashes-old-theme.txt with BASE's, lists every changed line with
its test's count, and prints the counts of every old test. Exit code 0 when the rule holds.
"""
import os, subprocess, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def hashes(text):
    d = {}
    for ln in text.splitlines():
        p = ln.split()
        if len(p) == 2: d[p[0]] = p[1]
    return d


def main():
    base = sys.argv[1] if len(sys.argv) > 1 else "2a5c686"
    counts = {}
    path = os.path.join(root, "work", "more_counts.txt")
    if not os.path.exists(path):
        print("FAIL no work/more_counts.txt: run gytest first"); return 1
    for ln in open(path):
        p = ln.split()
        if len(p) == 2: counts[p[0]] = int(p[1])
    bad = 0
    for f in ("hashes.txt", "hashes-old-theme.txt"):
        old = hashes(subprocess.run(["git", "show", "%s:tests/golden/%s" % (base, f)], cwd=root, capture_output=True, text=True).stdout)
        new = hashes(open(os.path.join(root, "tests", "golden", f)).read())
        changed = [n for n in old if n in new and old[n] != new[n]]
        gone = [n for n in old if n not in new]
        print("%s: %d old lines, %d changed, %d gone, %d new" % (f, len(old), len(changed), len(gone), len([n for n in new if n not in old])))
        for n in changed:
            c = counts.get(n, 0)
            ok = c > 0 or n == "l1_fuzz"
            print("  %s %s (count %d)" % ("ok  " if ok else "FAIL", n, c))
            bad += not ok
        for n in gone:
            print("  FAIL %s is gone" % n); bad += 1
    shown = sorted((n, c) for n, c in counts.items() if c > 0 and not n.startswith("g2_"))
    print("old tests that drew a » or opened a list: %s" % (", ".join("%s %d" % nc for nc in shown) or "none"))
    print("PASS" if not bad else "FAIL %d lines break the rule" % bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
