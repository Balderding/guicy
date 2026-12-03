"""avxscan - the gccavx gate: no aligned 32-byte vector move against the stack in a gcc build of guicy.h.

    avxscan.py gate [HEADER]     compile guicy.h (or HEADER, an older copy of it, without -Werror) with MinGW gcc at
                                 -O1, -O2, -O3 and -Os for the default, the GUICY_TILING_FULL and the GUICY_GPU builds
                                 (12 objects in work\\tmp\\avxscan*), then scan each one; fail on any hit, and on any
                                 out-of-line gy__avx_* helper
    avxscan.py scan OBJ...       scan objects already built (report only, the exit code is the hit count)

Why: the Win64 ABI passes a __m256i argument by hidden reference to a stack copy, and gcc writes that copy with an
aligned vmovdqa/vmovaps. Win64 only promises a 16-byte aligned stack and gcc cannot realign it to 32 there (GCC bug
54412), so the move faults on an AVX2 CPU about half the time. A hit is an aligned ymm/zmm move (vmovdqa, vmovdqa32,
vmovdqa64, vmovaps, vmovapd, vmovntdq, vmovntps, vmovntpd) whose memory operand is based on %rsp or %rbp.
The gcc comes from %TOOLS_HOME%\\gcc\\mingw64\\bin (build.cmd's env), llvm-objdump from %LLVM_HOME%.
Exit code: the number of failures.
"""
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.environ.get('TOOLS_HOME', os.path.join(os.path.dirname(ROOT), 'tools'))
GCC = os.path.join(TOOLS, 'gcc', 'mingw64', 'bin', 'gcc.exe')
OBJDUMP = os.path.join(os.environ.get('LLVM_HOME', os.path.join(TOOLS, 'llvm')), '23.1.4', 'bin', 'llvm-objdump.exe')
LEVELS = ['-O1', '-O2', '-O3', '-Os']
BUILDS = [('default', []), ('full', ['-DGUICY_TILING_FULL']), ('gpu', ['-DGUICY_GPU'])]
ALIGNED = r'vmov(?:dqa|dqa32|dqa64|aps|apd|ntdq|ntps|ntpd)'
HIT = re.compile(r'\b' + ALIGNED + r'\b.*%[yz]mm\d+.*\(%r[sb]p\)|\b' + ALIGNED + r'\b.*\(%r[sb]p\).*%[yz]mm\d+')


def scan(obj):
    """{function: [hit lines]}, [names of out-of-line gy__avx_ helpers], [names of out-of-line gy__sse_ helpers]"""
    p = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', obj], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if p.returncode:
        raise SystemExit('avxscan: llvm-objdump failed on %s' % obj)
    hits, avx, sse, fn = {}, [], [], None
    for line in p.stdout.decode('utf-8', 'replace').splitlines():
        m = re.match(r'^[0-9a-f]+ <([^>]+)>:', line)
        if m:
            fn = m.group(1)
            if fn.startswith('gy__avx_'): avx.append(fn)
            if fn.startswith('gy__sse_'): sse.append(fn)
            continue
        if HIT.search(line):
            hits.setdefault(fn, []).append(line.strip())
    return hits, avx, sse


def report(name, obj):
    hits, avx, sse = scan(obj)
    n = sum(len(v) for v in hits.values())
    print('%-12s %-44s aligned ymm stack moves %3d in %2d function(s); out-of-line gy__avx_ %d, gy__sse_ %d'
          % (name, os.path.relpath(obj, ROOT), n, len(hits), len(avx), len(sse)), flush=True)
    for f, v in hits.items():
        print('    FAIL %s: %d, e.g. %s' % (f, len(v), v[0][:100]))
    for f in avx:
        print('    FAIL out-of-line AVX2 helper %s (a __m256i crosses a call)' % f)
    if sse:
        print('    note: out-of-line SSE2 helper(s) %s (16-byte, safe on Win64)' % ', '.join(sse))
    return len(hits) + len(avx)


def gate(header, tag):
    out = os.path.join(ROOT, 'work', 'tmp', 'avxscan' + tag)
    os.makedirs(out, exist_ok=True)
    bad = 0
    for bname, bdef in BUILDS:
        for lv in LEVELS:
            obj = os.path.join(out, 'guicy_gcc_%s%s.o' % (bname, lv.replace('-', '_')))
            werr = ['-Werror'] if tag == '' else []      # an older copy only has to compile, not to be warning-free under gcc 16
            cmd = [GCC, '-std=c11', lv, '-Wall', '-Wextra'] + werr + ['-x', 'c', '-DGUICY_IMPLEMENTATION'] + bdef + \
                  ['-c', '-o', obj, header]
            p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if p.returncode:
                sys.stdout.write(p.stdout.decode('utf-8', 'replace'))
                print('    FAIL gcc %s %s did not compile' % (bname, lv))
                bad += 1
                continue
            bad += report('%s %s' % (bname, lv), obj)
    print('avxscan gate: %d failure(s) over %d gcc objects' % (bad, len(BUILDS) * len(LEVELS)))
    return bad


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == 'gate':
        if len(sys.argv) >= 3:
            return gate(os.path.abspath(sys.argv[2]), '_' + re.sub(r'\W+', '_', os.path.basename(sys.argv[2])))
        return gate(os.path.join(ROOT, 'guicy.h'), '')
    if len(sys.argv) >= 3 and sys.argv[1] == 'scan':
        return sum(report(os.path.basename(o), o) for o in sys.argv[2:])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(min(main(), 255))
