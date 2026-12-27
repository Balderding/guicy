"""gate.py - every release check in one run, with one pass / fail line per step. Standard library only.

    python -I tools/gate.py [all|quick|NAME...] [--jobs N] [--keep-going] [--no-deps] [--list] [--selftest]

    all            every step below, in order (the release gate)
    quick          build, gytest, gytest_full, gyicons, r1gen: a few minutes, for every change
    NAME...        only these steps, each after the steps it needs (build first for the tests); --no-deps runs
                   exactly the names given, on what is already built
    --jobs N       how many compiles crtscan runs at once (default 2)
    --keep-going   run the remaining steps after a failure (a step whose needed step failed is skipped); without it
                   the run stops at the first failure
    --list         the steps and what each runs
    --selftest     the runner's own test (fake steps: pass, fail, skip, stop, the summary, the exit code)

Each step runs hidden (no console, no window) and below normal priority, from the repo's root. Its whole output goes to
work/gate/NAME.log; a failed step's last lines are shown. The summary goes to work/gate/summary.txt (and summary.json).
Exit code: 0 when every step passed, else 1 (2 for a bad command line).

The compiler: build.cmd calls env.cmd itself; set GUICY_LLVM_ENV to it when the repo is not beside ..\\tools\\llvm
(a worktree, for one), as for build.cmd.
"""
import json, os, re, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gytools

ROOT = gytools.ROOT
PY = [sys.executable, '-I']


class Step:
    def __init__(self, name, cmd, needs=(), what=''):
        self.name, self.cmd, self.needs, self.what = name, cmd, tuple(needs), what


def bcmd(target=None):
    return ['cmd.exe', '/d', '/c', os.path.join(ROOT, 'build.cmd')] + ([target] if target else [])


def exe(name, *args):
    return [os.path.join(ROOT, 'build', name + '.exe')] + list(args)


def steps(jobs):
    return [
        Step('build', bcmd(), (), 'build.cmd: the tests, tools, demos, benches and GPU objects, with their smoke tests'),
        Step('gytest', exe('gytest'), ['build'], 'every off-screen test against its golden, three kernels'),
        Step('gytest_full', exe('gytest_full'), ['build'], 'the same in a GUICY_TILING_FULL build'),
        Step('old_theme', exe('gytest', '--old-theme'), ['build'], 'gytest with the old theme, against hashes-old-theme.txt'),
        Step('gytest_rgi', exe('gytest_rgi'), ['build'], 'gytest with raygui\'s icons built in'),
        Step('gyicons', exe('gyicons', '--selftest'), ['build'], 'the icon editor\'s self test, off screen'),
        Step('nooverlay', bcmd('nooverlay'), (), 'build.cmd nooverlay: the GUICY_NO_OVERLAY objects and tests'),
        Step('gytest_noovl', exe('gytest_noovl'), ['nooverlay'], 'gytest without the overlay'),
        Step('gytest_full_noovl', exe('gytest_full_noovl'), ['nooverlay'], 'gytest_full without the overlay'),
        Step('plot', bcmd('plot'), (), 'build.cmd plot: the GUICY_PLOT objects, gytest_plot.exe and examples\\charts.c (1.0 p5)'),
        Step('gytest_plot', exe('gytest_plot'), ['plot'], 'gytest with the charts built in: every golden plus the p5_* charts'),
        Step('gcc', bcmd('gcc'), (), 'build.cmd gcc: the gccavx scan and the gcc test host'),
        Step('gytest_gcc', exe('gytest_gcc'), ['gcc'], 'gytest built with MinGW gcc -O2'),
        Step('examples', bcmd('examples'), (), 'build.cmd examples: each example alone, clang and gcc, C99, GPU'),
        Step('nocrt', PY + [os.path.join(ROOT, 'tools', 'crtscan.py'), 'gate', '--jobs', str(jobs)], (),
             'crtscan gate: no C library call in any build of guicy.h'),
        Step('gylayout', bcmd('gylayout'), (), 'build.cmd gylayout: the designer, its self test and its gate'),
        Step('gystyler', bcmd('gystyler'), (), 'build.cmd gystyler: the style editor, its self test and its gate'),
        Step('gyshader', exe('gyshader', '--self-test'), ['build'], 'the shader tool\'s self test (new in 1.0 as its own step)'),
        Step('examples_render', PY + [os.path.join(ROOT, 'tools', 'examples_check.py'), '--jobs', str(jobs)], (),
             'every example alone, clang and gcc: its --render picture, dark and light, against examples/golden.txt'),
        Step('rust_hello', PY + [os.path.join(ROOT, 'tools', 'examples_check.py'), '--rust-only'], (),
             'the Rust hello example (release): its --shot hash against r1_hello (SKIP without cargo)'),
        Step('gate_selftest', PY + [os.path.join(ROOT, 'tools', 'gate.py'), '--selftest'], (), 'gate.py\'s own self test'),
        Step('r1gen', PY + [os.path.join(ROOT, 'tools', 'r1gen.py'), '--check'], (),
             'r1gen --check: the Rust bindings equal a fresh generate'),
        Step('budgets', PY + [os.path.join(ROOT, 'tools', 'budgets.py')], ['build'],
             'budgets.py: the 1.0 size and speed budgets in BENCH.md (llvm-size, gystress input best of 3)'),
    ]


QUICK = ['build', 'gytest', 'gytest_full', 'gyicons', 'r1gen']
COUNT_RE = re.compile(r'^(\d+) test\(s\), (\d+) failed(?:, (\d+) skipped)?', re.M)


def counts(out):
    """'499 tests, 0 failed' from gytest's last line, else the PASS / FAIL lines the tools print"""
    m = None
    for m in COUNT_RE.finditer(out):
        pass
    if m:
        return '%s tests, %s failed' % (m.group(1), m.group(2)) + (', %s skipped' % m.group(3) if m.group(3) else '')
    p = len(re.findall(r'^PASS\b', out, re.M))
    f = len(re.findall(r'^FAIL\b', out, re.M))
    return '%d PASS lines, %d FAIL' % (p, f) if p or f else ''


def plan(table, names, deps=True):
    by = {s.name: s for s in table}
    out = []

    def add(n):
        if n in out:
            return
        if deps:
            for d in by[n].needs:
                add(d)
        out.append(n)
    for n in names:
        add(n)
    return [by[n] for n in out]


def run_step(s, logdir, timeout):
    t = time.monotonic()
    try:
        p = subprocess.run(s.cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout,
                           creationflags=gytools.NO_WINDOW | gytools.BELOW_NORMAL)
        out, rc = p.stdout.decode('utf-8', 'replace').replace('\r\n', '\n'), p.returncode
    except subprocess.TimeoutExpired as e:
        out, rc = (e.stdout or b'').decode('utf-8', 'replace') + '\n(gate: timed out after %d s)\n' % timeout, -1
    except OSError as e:
        out, rc = 'gate: could not start %s: %s\n' % (s.cmd[0], e), -1
    dt = time.monotonic() - t
    with open(os.path.join(logdir, s.name + '.log'), 'w', encoding='utf-8') as f:
        f.write('$ ' + subprocess.list2cmdline(s.cmd) + '\n' + out + '\n(exit code %d, %.1f s)\n' % (rc, dt))
    return rc, out, dt


def gate(table, names, keep_going=False, deps=True, logdir=None, timeout=3600, say=print):
    logdir = logdir or os.path.join(ROOT, 'work', 'gate')
    os.makedirs(logdir, exist_ok=True)
    todo = plan(table, names, deps)
    rows, bad, t0 = [], set(), time.monotonic()
    w = max(len(s.name) for s in todo)
    say('gate: %d step(s): %s' % (len(todo), ' '.join(s.name for s in todo)))
    for i, s in enumerate(todo):
        if bad and not keep_going:
            rows.append({'name': s.name, 'result': 'NOT RUN', 'seconds': 0, 'counts': '', 'note': 'stopped at the first failure'})
            continue
        miss = [d for d in s.needs if d in bad]
        if miss:
            bad.add(s.name)
            rows.append({'name': s.name, 'result': 'SKIP', 'seconds': 0, 'counts': '', 'note': 'needs ' + ', '.join(miss)})
            say('SKIP %-*s          needs %s, which failed' % (w, s.name, ', '.join(miss)))
            continue
        rc, out, dt = run_step(s, logdir, timeout)
        c = counts(out)
        ok = rc == 0
        if not ok:
            bad.add(s.name)
        rows.append({'name': s.name, 'result': 'PASS' if ok else 'FAIL', 'seconds': round(dt, 1), 'counts': c,
                     'exit': rc, 'log': os.path.join(logdir, s.name + '.log')})
        say('%s %-*s %7.1f s  %s' % ('PASS' if ok else 'FAIL', w, s.name, dt, c or ('exit code %d' % rc if not ok else '')))
        if not ok:
            tail = [l for l in out.rstrip().split('\n') if l.strip()][-25:]
            say('     | ' + '\n     | '.join(tail))
            say('     (exit code %d; the whole output: %s)' % (rc, os.path.join(logdir, s.name + '.log')))
    total = time.monotonic() - t0
    npass = sum(r['result'] == 'PASS' for r in rows)
    ok = npass == len(rows)
    line = 'gate: %s, %d of %d step(s) passed in %.1f s' % ('PASS' if ok else 'FAIL', npass, len(rows), total)
    say(line)
    try:
        head = gytools.run(['git', 'rev-parse', '--short', 'HEAD'], cwd=ROOT).stdout.strip()
    except OSError:
        head = ''
    with open(os.path.join(logdir, 'summary.txt'), 'w', encoding='utf-8') as f:
        f.write('gate %s at %s (commit %s)\n\n' % (' '.join(names), time.strftime('%Y-%m-%d %H:%M:%S'), head or '?'))
        for r in rows:
            f.write('%-8s %-*s %7.1f s  %s\n' % (r['result'], w, r['name'], r['seconds'], r['counts'] or r.get('note', '')))
        f.write('\n' + line + '\n')
    with open(os.path.join(logdir, 'summary.json'), 'w', encoding='utf-8') as f:
        json.dump({'ok': ok, 'commit': head, 'seconds': round(total, 1), 'steps': rows}, f, indent=1)
    return 0 if ok else 1


def selftest():
    import tempfile
    fails = 0

    def fake(name, code, needs=()):
        return Step(name, PY + ['-c', code], needs)
    table = [fake('a', 'print("PASS x"); print("PASS y")'),
             fake('b', 'print("12 test(s), 0 failed")', ['a']),
             fake('c', 'print("FAIL z"); raise SystemExit(3)'),
             fake('d', 'pass', ['c']),
             fake('e', 'print("3 test(s), 1 failed, 2 skipped")')]

    def check(what, cond):
        nonlocal fails
        print(('PASS ' if cond else 'FAIL ') + what)
        fails += not cond
    os.makedirs(os.path.join(ROOT, 'work', 'tmp'), exist_ok=True)
    with tempfile.TemporaryDirectory(dir=os.path.join(ROOT, 'work', 'tmp')) as d:
        quiet = lambda *a: None
        check('the needed step runs first', [s.name for s in plan(table, ['b'])] == ['a', 'b'])
        check('--no-deps runs only the names', [s.name for s in plan(table, ['b'], deps=False)] == ['b'])
        check('a step is planned once', [s.name for s in plan(table, ['a', 'b', 'a'])] == ['a', 'b'])
        check('all pass: exit 0', gate(table, ['a', 'b', 'e'], logdir=d, say=quiet) == 0)
        j = json.load(open(os.path.join(d, 'summary.json')))
        check('counts: PASS lines', j['steps'][0]['counts'] == '2 PASS lines, 0 FAIL')
        check('counts: gytest\'s line', j['steps'][1]['counts'] == '12 tests, 0 failed')
        check('counts: skipped', j['steps'][2]['counts'] == '3 tests, 1 failed, 2 skipped')
        check('a failure: exit 1', gate(table, ['c', 'd', 'a'], logdir=d, say=quiet) == 1)
        j = json.load(open(os.path.join(d, 'summary.json')))
        check('stop at the first failure', [r['result'] for r in j['steps']] == ['FAIL', 'NOT RUN', 'NOT RUN'])
        gate(table, ['c', 'd', 'a'], keep_going=True, logdir=d, say=quiet)
        j = json.load(open(os.path.join(d, 'summary.json')))
        check('--keep-going: skip what needs the failure, run the rest',
              [r['result'] for r in j['steps']] == ['FAIL', 'SKIP', 'PASS'])
        check('the log holds the output', 'FAIL z' in open(os.path.join(d, 'c.log')).read())
        check('the summary file', 'gate: FAIL, 1 of 3' in open(os.path.join(d, 'summary.txt')).read())
    print('gate.py selftest: %d failed' % fails)
    return 1 if fails else 0


def main(argv):
    jobs, keep, deps, names = 2, False, True, []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == '--jobs' and i + 1 < len(argv) and argv[i + 1].isdigit():
            jobs = int(argv[i + 1]); i += 1
        elif a in ('--keep-going', '-k'):
            keep = True
        elif a == '--no-deps':
            deps = False
        elif a == '--selftest':
            return selftest()
        elif a in ('-h', '--help'):
            print(__doc__); return 0
        elif a == '--list':
            for s in steps(jobs):
                print('%-18s %s\n%-18s   needs: %s; runs: %s' % (s.name, s.what, '', ', '.join(s.needs) or '-',
                      subprocess.list2cmdline(s.cmd).replace(ROOT + os.sep, '')))
            return 0
        elif a.startswith('-'):
            print('gate.py: unknown option %s (try --help)' % a); return 2
        else:
            names.append(a)
        i += 1
    table = steps(jobs)
    known = [s.name for s in table]
    expanded = []
    for n in names or ['all']:
        expanded += known if n == 'all' else QUICK if n == 'quick' else [n]
    wrong = [n for n in expanded if n not in known]
    if wrong:
        print('gate.py: no step %s; the steps: %s' % (', '.join(wrong), ' '.join(known))); return 2
    return gate(table, expanded, keep_going=keep, deps=deps)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
