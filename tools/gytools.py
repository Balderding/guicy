"""gytools.py - the small pieces the check scripts in tools/ share. Standard library only; not a script.

    import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import gytools

(python -I leaves the script's own folder off sys.path, so a tool adds it itself.)

    ROOT                  the repo
    NO_WINDOW, BELOW_NORMAL  process creation flags: no console ever shows, children run below normal priority
    run(cmd, **kw)        subprocess.run, hidden, output captured as text
    toolchain()           {'clang', 'nm', 'objdump', 'gcc', 'sysroot', 'env'}: from LLVM_HOME / TOOLS_HOME when
                          env.cmd has run, else from GUICY_LLVM_ENV or <repo>/../tools/llvm/env.cmd. Raises
                          ToolchainError when there is no compiler.
    pe_exports(path)      the names a DLL exports (read from its export table)
"""
import os, struct, subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NO_WINDOW = 0x08000000
BELOW_NORMAL = 0x00004000


class ToolchainError(Exception):
    pass


def run(cmd, **kw):
    kw.setdefault('capture_output', True)
    kw.setdefault('text', True)
    kw.setdefault('creationflags', NO_WINDOW)
    return subprocess.run(cmd, **kw)


def env_cmd():
    return os.environ.get('GUICY_LLVM_ENV') or os.path.join(os.path.dirname(ROOT), 'tools', 'llvm', 'env.cmd')


def toolchain():
    llvm, tools = os.environ.get('LLVM_HOME'), os.environ.get('TOOLS_HOME')
    if not (llvm and tools):
        env = env_cmd()
        if not os.path.exists(env):
            raise ToolchainError('no compiler: call your LLVM env.cmd first, or set GUICY_LLVM_ENV (looked at %s)' % env)
        llvm = os.path.dirname(os.path.abspath(env))
        tools = os.path.dirname(llvm)
    vers = sorted((d for d in os.listdir(llvm) if os.path.exists(os.path.join(llvm, d, 'bin', 'clang.exe'))),
                  key=lambda v: [int(x) if x.isdigit() else 0 for x in v.split('.')])
    if not vers:
        raise ToolchainError('no clang.exe under %s\\<version>\\bin' % llvm)
    b = os.path.join(llvm, vers[-1], 'bin')
    sysroot = os.environ.get('SYSROOT') or os.path.join(tools, 'gcc', 'mingw64')
    return {'clang': os.path.join(b, 'clang.exe'), 'nm': os.path.join(b, 'llvm-nm.exe'),
            'objdump': os.path.join(b, 'llvm-objdump.exe'),
            'gcc': os.path.join(tools, 'gcc', 'mingw64', 'bin', 'gcc.exe'), 'sysroot': sysroot.replace('\\', '/'),
            'env': env_cmd()}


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
