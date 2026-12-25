"""t5_golden_rule.py - T5's rule for goldens that may change (plans/t5.md 4.1): a golden may change only in a test

STATUS: one-off (T5 milestone; done (still runs, for a later golden change in a T5 test)). Not run by tools/gate.py; kept for the record.
whose closed strip was drawn (a tile was closed by the user's hand). The single source of the list.

    python -I tools/t5_golden_rule.py [BASE]     BASE: the commit to compare hashes with (default main)

Reads work/strip_counts.txt (gytest writes "name strip_frames reopens" per test), tests/golden/hashes.txt and
hashes-old-theme.txt here and at BASE, and the tests' saved-line literals; writes work/t5_golden_list.txt:
every test with a strip count above 0, every test whose hash changed (with its count), every test whose hash
changed with a count of 0 (a T5 bug: exit 1). A golden line T5 added (no line at BASE) is listed as new.
"""
import os, re, subprocess, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
base = sys.argv[1] if len(sys.argv) > 1 else 'main'


def hashes(text):
    d = {}
    for line in text.splitlines():
        f = line.split()
        if len(f) == 2:
            d[f[0]] = f[1]
    return d


def counts(path):
    d = {}
    if os.path.exists(path):
        for line in open(path, encoding='utf-8'):
            f = line.split()
            if len(f) >= 2:
                d[f[0]] = (int(f[1]), int(f[2]) if len(f) > 2 else 0)
    return d


out, bad = [], 0
sc = counts(os.path.join(root, 'work', 'strip_counts.txt'))
out.append('tests that drew the closed strip (frames, reopens):')
for k in sorted(sc):
    if sc[k][0] > 0:
        out.append('  %-28s %6d %4d' % (k, sc[k][0], sc[k][1]))
for fname in ('hashes.txt', 'hashes-old-theme.txt'):
    new = hashes(open(os.path.join(root, 'tests', 'golden', fname), encoding='utf-8').read())
    try:
        old = hashes(subprocess.run(['git', 'show', '%s:tests/golden/%s' % (base, fname)], cwd=root, capture_output=True, text=True).stdout)
    except Exception:
        old = {}
    changed = [k for k in sorted(new) if k in old and old[k] != new[k]]
    added = [k for k in sorted(new) if k not in old]
    gone = [k for k in sorted(old) if k not in new]
    out.append('%s: %d lines, %d changed, %d added, %d gone' % (fname, len(new), len(changed), len(added), len(gone)))
    for k in changed:
        c = sc.get(k, (0, 0))[0]
        out.append('  changed %-28s strip frames %d%s' % (k, c, '' if c > 0 else '   <- count 0: a T5 bug'))
        bad += c == 0
    for k in added:
        out.append('  added   %s' % k)
    for k in gone:
        out.append('  GONE    %s' % k)
        bad += 1
lit = []                                     # saved-line literals compared byte for byte that hold a closed part
for f in sorted(os.listdir(os.path.join(root, 'tests'))):
    if f.endswith('.inc'):
        for i, line in enumerate(open(os.path.join(root, 'tests', f), encoding='utf-8'), 1):
            if re.search(r'"gy2:v\d+:[^"]*[)\]}]![^"]*"', line) or re.search(r'T2_O3_CLOSED_USER', line):
                lit.append('  %s:%d' % (f, i))
out.append('saved-line literals with a closed part (!): %d' % len(lit))
out.extend(lit)
os.makedirs(os.path.join(root, 'work'), exist_ok=True)
open(os.path.join(root, 'work', 't5_golden_list.txt'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('\n'.join(out))
sys.exit(1 if bad else 0)
