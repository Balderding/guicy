"""examples_check.py - every example's --render golden run (new in 1.0). Standard library only.

    python -I tools/examples_check.py [--update] [--only NAME,...] [--no-gcc] [--rust] [--jobs N]

For each example in EXAMPLES: copy it, guicy.h and examples/example_shot.h into an empty folder (so nothing
else of the repo can help it build), build it with clang and with MinGW gcc (-std=c11 -O2 -Wall -Wextra
-Werror), run "NAME.exe --render OUT.bmp" and "--render OUT.bmp light" hidden, and compare each printed hash
with examples/golden.txt ("NAME dark|light HASH"). Both compilers must give the same picture.
--update writes golden.txt from the clang run (check the pictures in work/examples/ first).
--png DIR writes PNG copies of the clang pictures there (DIR/ex_NAME.png dark, ex_NAME_light.png), for the docs.
--rust-only runs only that.
--rust also builds bindings/rust's hello example (release) and checks its --shot hash against r1_hello in
tests/golden/hashes.txt; with no cargo under ../tools/rust it says SKIP and passes.
Prints PASS / FAIL lines and "examples_check: N failed"; exit code 0 when none failed.
"""
import os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gytools

ROOT = gytools.ROOT
EX = os.path.join(ROOT, 'examples')
GOLDEN = os.path.join(EX, 'golden.txt')
OUT = os.path.join(ROOT, 'work', 'examples')
EXAMPLES = ['hello', 'form', 'table', 'ide', 'anim', 'toasts', 'files', 'docks']
FLAGS = ['-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-static', '-mwindows']
HASH_RE = re.compile(r'^render ([0-9a-f]{16}) ', re.M)


def read_golden():
    g = {}
    if os.path.exists(GOLDEN):
        for line in open(GOLDEN, encoding='utf-8'):
            p = line.split()
            if len(p) == 3 and not line.startswith('#'):
                g[(p[0], p[1])] = p[2]
    return g


def build(tc, cc, name):
    d = os.path.join(OUT, cc, name)
    os.makedirs(d, exist_ok=True)
    for f in (os.path.join(ROOT, 'guicy.h'), os.path.join(EX, 'example_shot.h'), os.path.join(EX, name + '.c')):
        shutil.copy(f, d)
    exe = os.path.join(d, name + '.exe')
    if cc == 'clang':
        cmd = [tc['clang'], '--target=x86_64-w64-windows-gnu', '--sysroot=' + tc['sysroot'], '-fuse-ld=lld']
    else:
        cmd = [tc['gcc']]
    cmd += FLAGS + ['-o', exe, name + '.c', '-lgdi32', '-luser32']
    env = dict(os.environ)
    env['PATH'] = os.path.dirname(tc[cc]) + os.pathsep + os.path.dirname(tc['gcc']) + os.pathsep + env.get('PATH', '')
    tmp = os.path.join(ROOT, 'work', 'tmp')
    os.makedirs(tmp, exist_ok=True)
    env['TMP'] = env['TEMP'] = tmp
    r = gytools.run(cmd, cwd=d, env=env, creationflags=gytools.NO_WINDOW | gytools.BELOW_NORMAL)
    return exe if r.returncode == 0 else None, (r.stdout or '') + (r.stderr or '')


def render(exe, name, mode):
    bmp = os.path.join(os.path.dirname(exe), '%s_%s.bmp' % (name, mode))
    args = [exe, '--render', bmp] + (['light'] if mode == 'light' else [])
    try:
        r = gytools.run(args, timeout=60, creationflags=gytools.NO_WINDOW | gytools.BELOW_NORMAL)
    except subprocess.TimeoutExpired:
        return None, 'timed out'
    m = HASH_RE.search(r.stdout or '')
    return (m.group(1) if r.returncode == 0 and m else None), (r.stdout or '') + (r.stderr or '')


def rust_hello(say):
    tools = os.path.join(os.path.dirname(ROOT), 'tools')
    home = os.environ.get('CARGO_HOME') or os.path.join(tools, 'rust', 'cargo')
    cargo = os.path.join(home, 'bin', 'cargo.exe')
    if not os.path.exists(cargo):
        say('SKIP rust hello: no cargo at %s' % cargo)
        return 0
    want = None
    for line in open(os.path.join(ROOT, 'tests', 'golden', 'hashes.txt'), encoding='utf-8'):
        if line.startswith('r1_hello '):
            want = line.split()[1]
    tc = gytools.toolchain()
    env = dict(os.environ)
    tmp = os.path.join(ROOT, 'work', 'tmp')
    env.update({'CARGO_HOME': home, 'RUSTUP_HOME': os.environ.get('RUSTUP_HOME') or os.path.join(tools, 'rust', 'rustup'),
                'CARGO_TARGET_DIR': os.path.join(ROOT, 'work', 'rust-target'), 'CARGO_NET_OFFLINE': 'true',
                'TMP': tmp, 'TEMP': tmp, 'TMPDIR': tmp, 'CARGO_BUILD_JOBS': '2', 'SYSROOT': tc['sysroot'].replace('/', '\\')})
    env['PATH'] = os.pathsep.join([os.path.join(home, 'bin'), os.path.dirname(tc['clang']), os.path.dirname(tc['gcc']), env.get('PATH', '')])
    for k in ('GUICY_ISA', 'GUICY_RENDER', 'GUICY_CC'):
        env.pop(k, None)
    r = gytools.run([cargo, 'build', '--release', '--example', 'hello'], cwd=os.path.join(ROOT, 'bindings', 'rust'), env=env,
                    creationflags=gytools.NO_WINDOW | gytools.BELOW_NORMAL)
    if r.returncode:
        say('FAIL rust hello: cargo build: ' + (r.stderr or '')[-800:])
        return 1
    exe = os.path.join(env['CARGO_TARGET_DIR'], 'release', 'examples', 'hello.exe')
    os.makedirs(OUT, exist_ok=True)
    r = gytools.run([exe, '--shot', os.path.join(OUT, 'rust_hello.bmp')], timeout=60, creationflags=gytools.NO_WINDOW)
    ok = r.returncode == 0 and want and ('r1_hello %s' % want) in (r.stdout or '')
    say('%s rust hello --shot equals r1_hello (%s)' % ('PASS' if ok else 'FAIL', (r.stdout or '').strip()))
    return 0 if ok else 1


def main(argv):
    update = '--update' in argv
    gcc = '--no-gcc' not in argv
    names = EXAMPLES
    if '--only' in argv:
        names = argv[argv.index('--only') + 1].split(',')
    if '--rust-only' in argv:
        names = []
        argv = argv + ['--rust']
    jobs = int(argv[argv.index('--jobs') + 1]) if '--jobs' in argv else 2
    tc = gytools.toolchain()
    golden = read_golden()
    fails, got = 0, {}
    ccs = ['clang'] + (['gcc'] if gcc else [])
    jobs_list = [(cc, n) for n in names for cc in ccs]
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        built = dict(zip(jobs_list, pool.map(lambda j: build(tc, j[0], j[1]), jobs_list)))
    for n in names:
        for cc in ccs:
            exe, log = built[(cc, n)]
            if not exe:
                print('FAIL %s builds with %s\n%s' % (n, cc, log[-1500:]))
                fails += 1
                continue
            for mode in ('dark', 'light'):
                h, log = render(exe, n, mode)
                if not h:
                    print('FAIL %s --render %s (%s): %s' % (n, mode, cc, log.strip()[-500:]))
                    fails += 1
                    continue
                got[(n, mode, cc)] = h
                want = golden.get((n, mode))
                if update and cc == 'clang':
                    golden[(n, mode)] = h
                    print('PASS %s %s %s (written)' % (n, mode, h))
                elif want == h:
                    print('PASS %s %s (%s) equals its golden %s' % (n, mode, cc, h))
                else:
                    print('FAIL %s %s (%s): %s, golden %s' % (n, mode, cc, h, want or 'none'))
                    fails += 1
            if cc == 'gcc':
                same = all(got.get((n, m, 'gcc')) == got.get((n, m, 'clang')) for m in ('dark', 'light'))
                print('%s %s: gcc and clang draw the same' % ('PASS' if same else 'FAIL', n))
                fails += not same
    if update:
        with open(GOLDEN, 'w', encoding='utf-8', newline='\n') as f:
            f.write('# examples/golden.txt: NAME MODE HASH, the FNV-1a 64 of each example\'s --render frame\n'
                    '# (example_shot.h). Written by python -I tools/examples_check.py --update\n')
            for (n, m) in sorted(golden):
                f.write('%s %s %s\n' % (n, m, golden[(n, m)]))
    if '--png' in argv:
        import golden_png
        d = argv[argv.index('--png') + 1]
        os.makedirs(d, exist_ok=True)
        for n in names:
            for mode in ('dark', 'light'):
                b = os.path.join(OUT, 'clang', n, '%s_%s.bmp' % (n, mode))
                if os.path.exists(b):
                    golden_png.write_png(os.path.join(d, 'ex_%s%s.png' % (n, '' if mode == 'dark' else '_light')), *golden_png.read_bmp(b))
    if '--rust' in argv:
        fails += rust_hello(print)
    print('examples_check: %d failed' % fails)
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
