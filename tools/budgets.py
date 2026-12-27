"""budgets.py - the 1.0 size and speed budgets, read from BENCH.md ("## 1.0 budgets") and checked.

    python -I tools/budgets.py            check every budget; exit 1 when one is over
    python -I tools/budgets.py --measure  print today's numbers only (no check)
    python -I tools/budgets.py --selftest the table reader and the compare on fixed text

A budget row in BENCH.md looks like this (the id in backticks, then the limit and the unit):

    | `size:guicy.o` | 260,000 | bytes | text + data of build\\guicy.o (llvm-size) |
    | `speed:1:0` | 4.0 | ms | gystress input: 1,000 buttons, plain frames, UI + gy_end median |

size:<file in build\\> is text + data of the object or exe (llvm-size -A, the sections that take file space).
speed:<scene>:<mode> is the UI pass + gy_end median of gystress.exe input's SPEEDGATE line for that scene and frame
kind (the same lines tools/speed_gate.py reads). The speed run is taken 3 times and the best median counts, so a
busy PC does not fail the gate; a real slowdown still does. The build step must have run first.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gytools

ROOT = gytools.ROOT
ROW = re.compile(r'^\|\s*`((?:size|speed):[^`]+)`\s*\|\s*([0-9][0-9,.]*)\s*\|\s*(\w+)\s*\|', re.M)


def table(text):
    i = text.find('## 1.0 budgets')
    if i < 0:
        raise SystemExit('budgets: BENCH.md has no "## 1.0 budgets" section')
    j = text.find('\n## ', i + 5)
    part = text[i:j if j > 0 else len(text)]
    return [(m.group(1), float(m.group(2).replace(',', '')), m.group(3)) for m in ROW.finditer(part)]


def size_of(name):
    tc = gytools.toolchain()
    llvm_size = os.path.join(os.path.dirname(tc['clang']), 'llvm-size.exe')
    path = os.path.join(ROOT, 'build', name)
    if not os.path.exists(path):
        return None
    out = gytools.run([llvm_size, '-A', path]).stdout
    total = 0
    for ln in out.splitlines():
        p = ln.split()
        if len(p) >= 2 and p[0].startswith('.') and p[1].isdigit() and not p[0].startswith(('.bss', '.debug', '.tls$')):
            total += int(p[1])
    return total


def speeds(rounds=3):
    exe = os.path.join(ROOT, 'build', 'gystress.exe')
    best = {}
    for _ in range(rounds):
        out = gytools.run([exe, 'input'], cwd=ROOT, creationflags=gytools.NO_WINDOW | gytools.BELOW_NORMAL).stdout
        for ln in out.splitlines():
            if ln.startswith('SPEEDGATE '):
                _, k, m, ui, end = ln.split()
                key, v = '%s:%s' % (k, m), float(ui) + float(end)
                best[key] = min(best.get(key, v), v)
    return best


def check(rows, measure_size, measure_speed, say=print):
    bad, sp = 0, None
    for bid, limit, unit in rows:
        kind, what = bid.split(':', 1)
        if kind == 'size':
            v = measure_size(what)
        else:
            if sp is None:
                sp = measure_speed()
            v = sp.get(what)
        if v is None:
            say('FAIL %-22s not measured (build it first)' % bid); bad += 1; continue
        ok = v <= limit
        bad += not ok
        say('%s %-22s %12s %s, budget %s' % ('PASS' if ok else 'FAIL', bid, ('{:,.0f}' if kind == 'size' else '{:.4f}').format(v), unit,
                                            ('{:,.0f}' if kind == 'size' else '{:.4f}').format(limit)))
    return bad


def selftest():
    t = 'x\n## 1.0 budgets\n| `size:a.o` | 1,000 | bytes | x |\n| `speed:1:0` | 2.5 | ms | y |\n## next\n| `size:b.o` | 1 | bytes | z |\n'
    rows = table(t)
    lines = []
    ok = rows == [('size:a.o', 1000.0, 'bytes'), ('speed:1:0', 2.5, 'ms')]
    bad = check(rows, lambda n: 999, lambda: {'1:0': 3.0}, lines.append)
    ok = ok and bad == 1 and lines[0].startswith('PASS') and lines[1].startswith('FAIL')
    bad = check(rows, lambda n: None, lambda: {}, lines.append)
    ok = ok and bad == 2
    print('%s budgets selftest: the table reader, a pass, an over-budget speed, missing numbers' % ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


def main(argv):
    if '--selftest' in argv:
        return selftest()
    rows = table(open(os.path.join(ROOT, 'BENCH.md'), encoding='utf-8').read())
    if '--measure' in argv:
        for bid, _, unit in rows:
            if bid.startswith('size:'):
                print(bid, size_of(bid[5:]), unit)
        for k, v in sorted(speeds().items()):
            print('speed:%s %.4f ms' % (k, v))
        return 0
    bad = check(rows, size_of, speeds)
    print('budgets: %d of %d within budget' % (len(rows) - bad, len(rows)))
    if not bad:
        print('PASS budgets')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
