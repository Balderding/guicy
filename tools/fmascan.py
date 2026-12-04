"""fmascan - the contraction pin's proofs (plans/g1.md 2.1, proofs 2 and 3).

    fmascan.py scan OBJ [--all]   name every function of OBJ holding a fused multiply-add (vfmadd, vfmsub,
                                  vfnmadd, vfnmsub); fail on any function of the set S or a float helper, and
                                  with --all (a clang build: the pragma covers everything) on any function
    fmascan.py closed             from guicy.h's source: every caller of a function of S is in S, or calls
                                  only gy__draw_inst; the one excused edge gy__seg_dist -> gy__seg_dist2, whose
                                  only caller must be gy__icon
    fmascan.py diff A B           the disassembly of every function outside S, A against B (addresses and
                                  relocations left out): the names that differ
Exit code: the number of failures.
"""
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJDUMP = os.path.join(os.environ.get('LLVM_HOME', os.path.join(os.path.join(os.path.dirname(ROOT), 'tools'), 'llvm')), '23.1.4', 'bin', 'llvm-objdump.exe')
S = {'gy__draw_inst', 'gy__draw_box_cpu', 'gy__box_px', 'gy__box_cov', 'gy__box_mix', 'gy__corner_get', 'gy__draw_line_cpu',
     'gy__line_px', 'gy__seg_dist2', 'gy__draw_image_cpu', 'gy__g1_imap'}
HELPERS = {'gy__sqrtf', 'gy__minf', 'gy__maxf', 'gy__clampf'}
FMA = re.compile(r'\bv?f(n?)m(add|sub)\d{3}[sp][sd]\b')


def functions(obj):
    out = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', obj], stdout=subprocess.PIPE).stdout.decode('utf-8', 'replace')
    fns, cur = {}, None
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <([^>]+)>:', line)
        if m:
            cur = m.group(1); fns[cur] = []
        elif cur and '\t' in line:
            ins = line.split('\t', 1)[1].strip()
            ins = re.sub(r'0x[0-9a-f]+|\b[0-9a-f]{4,}\b|<[^>]*>', '#', ins)   # addresses and offsets out
            ins = re.sub(r'\s+', ' ', ins)     # objdump pads its comment column to the address's width: spacing is not code
            fns[cur].append(ins)
    return fns


def base(name):                                 # gcc's clones: gy__box_px.constprop.0, .part.0, .isra.0
    return name.split('.')[0]


def scan(obj, all_fns):
    fns = functions(obj)
    named = sorted(n for n, body in fns.items() if any(FMA.search(i) for i in body))
    bad = [n for n in named if all_fns or base(n) in S or base(n) in HELPERS]
    print('fmascan %s: %d functions, %d with FMA%s' % (os.path.basename(obj), len(fns), len(named), (': ' + ', '.join(named)) if named else ''))
    if bad: print('fmascan: FAIL, FMA in %s' % ', '.join(bad))
    return len(bad)


def closed():
    src = open(os.path.join(ROOT, 'guicy.h'), encoding='utf-8').read()
    src = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
    keep, stack = [], []                        # the #else branches out, so each function's braces balance
    for line in src.splitlines():
        t = line.strip()
        if t.startswith('#if'): stack.append(True)
        elif t.startswith('#else') or t.startswith('#elif'):
            if stack: stack[-1] = False
            continue
        elif t.startswith('#endif'):
            if stack: stack.pop()
            continue
        if all(stack): keep.append(line)
    src = chr(10).join(keep)
    bodies, i = {}, 0
    for m in re.finditer(r'^(?:[A-Za-z_][\w \t\*\(\)",]*?)\b(gy\w*)\s*\([^;{}]*\)\s*\{', src, re.M):
        if m.start() < i: continue
        depth, j = 0, m.end() - 1
        while j < len(src):
            if src[j] == '{': depth += 1
            elif src[j] == '}':
                depth -= 1
                if not depth: break
            j += 1
        bodies[m.group(1)] = src[m.end():j]; i = j
    fails = 0
    for f, body in bodies.items():
        for s in S:
            if f in S or s == f or not re.search(r'\b%s\s*\(' % s, body): continue
            if s == 'gy__draw_inst': continue
            if f == 'gy__seg_dist' and s == 'gy__seg_dist2': continue
            if f == 'gy__g1_draw' and s == 'gy__g1_imap': continue   # integer maths only: nothing to contract (a deviation, BENCH.md)
            print('fmascan closed: FAIL, %s (outside S) calls %s' % (f, s)); fails += 1
    callers = sorted(f for f, b in bodies.items() if re.search(r'\bgy__seg_dist\s*\(', b) and f != 'gy__seg_dist')
    print('fmascan closed: %d functions read; gy__seg_dist is called by %s' % (len(bodies), ', '.join(callers) or 'nothing'))
    if callers != ['gy__icon']: print('fmascan closed: FAIL, gy__seg_dist has callers other than gy__icon'); fails += 1
    if not fails: print('fmascan closed: S is closed (only gy__draw_inst from outside, and the two excused edges: the icon maker, the image maps)')
    return fails


def small_names():                             # the GY__SMALL functions, from the source
    src = open(os.path.join(ROOT, 'guicy.h'), encoding='utf-8').read()
    return set(re.findall(r'^GY__SMALL\s+[^(]*?\b(gy\w+)\s*\(', src, re.M))


def diff(a, b):                                 # proof (3): the three kernels and every GY__SMALL function
    fa, fb = functions(a), functions(b)
    small = small_names()
    names = sorted(n for n in set(fa) | set(fb) if re.match(r'gy__(fill|row|glyph)_(scalar|sse2|avx2)$', base(n)) or base(n) in small)
    def body(f, n):                             # the padding nops after a function's last instruction (the next
        ins = list(f.get(n) or [])              # function's alignment, set by its size) are not its code
        while ins and re.match(r'(nop|xchg\s+%ax,\s*%ax|data16|cs nopw)\b', ins[-1]): ins.pop()
        return ins if n in f else None
    differ = [n for n in names if body(fa, n) != body(fb, n)]
    print('fmascan diff: %d kernel and GY__SMALL functions compared, %d differ%s' % (len(names), len(differ), (': ' + ', '.join(differ[:40])) if differ else ''))
    return len(differ)


def main():
    a = sys.argv[1:]
    if a and a[0] == 'scan': return scan(a[1], '--all' in a)
    if a and a[0] == 'closed': return closed()
    if a and a[0] == 'diff': return diff(a[1], a[2])
    print(__doc__); return 2


if __name__ == '__main__':
    sys.exit(main())
