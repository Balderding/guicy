"""crtscan - the C side's no-CRT gate: no compiler may turn a GUICy loop into a C library call.

    python -I tools/crtscan.py gate                  every switch set x CRT mode x clang/gcc x -O1/-O2/-O3/-Os
    python -I tools/crtscan.py gate --header F.h     the same on another copy of guicy.h (to prove it fails on old code)
    python -I tools/crtscan.py gate --cc clang --opt O2 --set full_noovl   a part of it

Each object is guicy.h alone (-x c -DGUICY_IMPLEMENTATION -c). `llvm-nm -u` lists what it needs from outside; every
name must be one of:
  - a Win32 import: __imp_X, or X itself (gcc calls some through the import library's thunk), exported by
    kernel32, user32 or gdi32 (the only libraries a GUICy program links), and not a C library name;
  - ALLOWED: memcpy, memset, memmove, which guicy.h's header comment (GUICY_NO_CRT) names as the ones the compiler
    may call for struct copies; GUICY_NO_CRT defines them itself, so in those objects they are not undefined at all;
  - COMPILER: the stack probe of the MinGW target (libgcc / compiler-rt, not the C library);
  - and in GUICY_USE_CRT objects only, USE_CRT_EXTRA: GUICy's own helpers are #defined to the C library's there
    (memcmp; "use the C library's memset/memcpy", for bisecting bugs).
Anything else fails: strlen, strcmp, memchr, ... (a loop the optimiser recognised).
Objects go to work\\tmp\\crtscan; builds start hidden, at the caller's priority (run it through tools\\low.py).
Python standard library only.
"""
import os, re, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NO_WINDOW = 0x08000000

SETS = {
    'default': [],
    'full': ['-DGUICY_TILING_FULL'],
    'noovl': ['-DGUICY_NO_OVERLAY'],
    'full_noovl': ['-DGUICY_TILING_FULL', '-DGUICY_NO_OVERLAY'],
    'gpu': ['-DGUICY_GPU'],
    'gpu_full': ['-DGUICY_GPU', '-DGUICY_TILING_FULL'],
}
CRTS = {'crt': [], 'nocrt': ['-DGUICY_NO_CRT'], 'usecrt': ['-DGUICY_USE_CRT']}
OPTS = ['O1', 'O2', 'O3', 'Os']
CCS = ['clang', 'gcc']

ALLOWED = {'memcpy', 'memset', 'memmove'}
COMPILER = {'___chkstk_ms', '__chkstk'}
USE_CRT_EXTRA = {'memcmp'}
WIN32_DLLS = ('kernel32', 'user32', 'gdi32')
# names that are the C library's even where a system DLL happens to export them too
CRT_NAMES = {'strlen', 'strnlen', 'wcslen', 'strcmp', 'strncmp', 'strcpy', 'strncpy', 'strchr', 'strrchr', 'strstr',
             'memchr', 'memcmp', 'bcmp', 'memcpy', 'memset', 'memmove', 'mempcpy', 'stpcpy', 'wcscmp', 'wcscpy',
             'sqrt', 'sqrtf', 'floor', 'floorf', 'ceil', 'ceilf', 'fabs', 'fabsf', 'abs', 'labs', 'malloc', 'free',
             'calloc', 'realloc', 'printf', 'puts', 'putchar', 'sprintf', 'snprintf', 'qsort', 'bsearch'}


def toolchain():
    llvm, tools = os.environ.get('LLVM_HOME'), os.environ.get('TOOLS_HOME')
    if not (llvm and tools):
        env = os.environ.get('GUICY_LLVM_ENV') or os.path.join(os.path.dirname(ROOT), 'tools', 'llvm', 'env.cmd')
        if not os.path.exists(env):
            env = os.path.join('X:\\', 'tools', 'llvm', 'env.cmd')
        if not os.path.exists(env):
            sys.exit('crtscan: no compiler. Call X:\\tools\\llvm\\env.cmd first, or set GUICY_LLVM_ENV')
        llvm = os.path.dirname(os.path.abspath(env))
        tools = os.path.dirname(llvm)
    vers = sorted((d for d in os.listdir(llvm) if os.path.exists(os.path.join(llvm, d, 'bin', 'clang.exe'))),
                  key=lambda v: [int(x) if x.isdigit() else 0 for x in v.split('.')])
    if not vers:
        sys.exit('crtscan: no clang.exe under %s\\<version>\\bin' % llvm)
    b = os.path.join(llvm, vers[-1], 'bin')
    sysroot = os.path.join(tools, 'gcc', 'mingw64')
    return {'clang': os.path.join(b, 'clang.exe'), 'nm': os.path.join(b, 'llvm-nm.exe'),
            'gcc': os.path.join(sysroot, 'bin', 'gcc.exe'), 'sysroot': sysroot.replace('\\', '/')}


def pe_exports(path):
    with open(path, 'rb') as f:
        b = f.read()
    pe = struct.unpack_from('<I', b, 0x3C)[0]
    nsec = struct.unpack_from('<H', b, pe + 6)[0]
    optsz = struct.unpack_from('<H', b, pe + 20)[0]
    opt = pe + 24
    dd = opt + (112 if struct.unpack_from('<H', b, opt)[0] == 0x20B else 96)
    erva = struct.unpack_from('<I', b, dd)[0]
    secs = [struct.unpack_from('<8sIIII', b, pe + 24 + optsz + 40 * i) for i in range(nsec)]

    def off(rva):
        for _, vs, va, rs, rp in secs:
            if va <= rva < va + max(vs, rs):
                return rva - va + rp
        raise ValueError(rva)
    e = off(erva)
    nnames, names_rva = struct.unpack_from('<I', b, e + 24)[0], struct.unpack_from('<I', b, e + 32)[0]
    no = off(names_rva)
    out = set()
    for i in range(nnames):
        s = off(struct.unpack_from('<I', b, no + 4 * i)[0])
        out.add(b[s:b.index(b'\0', s)].decode('ascii'))
    return out


def win32_names():
    sysdir = os.path.join(os.environ.get('SystemRoot', 'C:\\Windows'), 'System32')
    names = set()
    for d in WIN32_DLLS:
        names |= pe_exports(os.path.join(sysdir, d + '.dll'))
    return names - CRT_NAMES


def build_one(tc, header, outdir, cc, opt, sname, crt):
    obj = os.path.join(outdir, '%s_%s_%s_%s.o' % (cc, opt, sname, crt))
    flags = ['-std=c11', '-' + opt, '-w', '-x', 'c', '-DGUICY_IMPLEMENTATION'] + SETS[sname] + CRTS[crt]
    if cc == 'clang':
        cmd = [tc['clang'], '--target=x86_64-w64-windows-gnu', '--sysroot=' + tc['sysroot']] + flags
    else:
        cmd = [tc['gcc']] + flags
    p = subprocess.run(cmd + ['-c', '-o', obj, header], capture_output=True, text=True, creationflags=NO_WINDOW,
                       cwd=outdir)
    if p.returncode:
        return obj, None, 'compile failed: ' + (p.stderr.strip().splitlines() or ['?'])[-1]
    p = subprocess.run([tc['nm'], '-u', obj], capture_output=True, text=True, creationflags=NO_WINDOW)
    if p.returncode:
        return obj, None, 'llvm-nm failed: ' + p.stderr.strip()
    syms = [w for w in p.stdout.split() if w != 'U']
    return obj, syms, None


def judge(syms, crt, win32):
    bad = []
    for s in syms:
        name = s[6:] if s.startswith('__imp_') else s
        if s.startswith('__imp_') and name in win32:
            continue
        if s in ALLOWED or s in COMPILER or (crt == 'usecrt' and s in USE_CRT_EXTRA):
            continue
        if not s.startswith('__imp_') and s in win32:
            continue                       # gcc's direct call to a Win32 function (the import library's thunk)
        bad.append(s)
    return bad


def main(argv):
    if not argv or argv[0] != 'gate':
        print(__doc__)
        return 2
    args = argv[1:]
    pick = {'--cc': CCS, '--opt': OPTS, '--set': list(SETS), '--crt': list(CRTS)}
    header, jobs = os.path.join(ROOT, 'guicy.h'), 4
    i = 0
    while i < len(args):
        a = args[i]
        if a in pick and i + 1 < len(args):
            pick[a] = args[i + 1].split(',')
        elif a == '--header' and i + 1 < len(args):
            header = os.path.abspath(args[i + 1])
        elif a == '--jobs' and i + 1 < len(args):
            jobs = max(1, int(args[i + 1]))
        else:
            print('crtscan: unknown argument %s' % a)
            return 2
        i += 2
    tc = toolchain()
    outdir = os.path.join(ROOT, 'work', 'tmp', 'crtscan')
    os.makedirs(outdir, exist_ok=True)
    win32 = win32_names()
    work = [(cc, opt, s, c) for cc in pick['--cc'] for opt in pick['--opt'] for s in pick['--set'] for c in pick['--crt']]
    print('crtscan: %s, %d objects (%s x %s x %s x %s)' % (header, len(work), ','.join(pick['--cc']),
          ','.join(pick['--opt']), ','.join(pick['--set']), ','.join(pick['--crt'])))
    print('crtscan: allowed %s; compiler %s; usecrt also %s; Win32 = %s' % (' '.join(sorted(ALLOWED)),
          ' '.join(sorted(COMPILER)), ' '.join(sorted(USE_CRT_EXTRA)), '/'.join(WIN32_DLLS)))
    with ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda w: (w,) + build_one(tc, header, outdir, *w), work))
    nfail = 0
    for (cc, opt, s, c), obj, syms, err in res:
        tag = '%-5s -%-2s %-10s %-6s' % (cc, opt, s, c)
        if err:
            print('FAIL %s %s' % (tag, err))
            nfail += 1
            continue
        bad = judge(syms, c, win32)
        if bad:
            print('FAIL %s CRT calls: %s' % (tag, ' '.join(sorted(bad))))
            nfail += 1
        else:
            print('ok   %s %d imports' % (tag, len(syms)))
    if nfail:
        print('crtscan: FAILED, %d of %d objects call outside the allowed set' % (nfail, len(res)))
        return 1
    print('crtscan: passed, %d objects, no C library call outside the allowed set' % len(res))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
