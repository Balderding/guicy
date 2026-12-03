"""g1check - the build checks of plans/g1.md 4.3, run by build.cmd after the G1 objects are built.

    1. A build without GUICY_GPU (guicy.o, guicy_full.o) and one with GUICY_GPU and GUICY_NO_GPU (guicy_nogpu.o)
       hold no D3D or DXGI string, and the preprocessed default implementation includes no D3D header.
    2. guicy_gpu.o imports nothing from d3d11.dll or dxgi.dll by name (D3D11CreateDevice is looked up at run time).
    3. demo_gpu.exe imports the same DLLs as demo.exe (kernel32, user32, gdi32 and the C library's).
Exit code: the number of failed checks. Needs the compiler's environment (build.cmd has called env.cmd).
"""
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build')
LLVM = os.path.join(os.environ.get('LLVM_HOME', os.path.join(os.path.join(os.path.dirname(ROOT), 'tools'), 'llvm')), '23.1.4', 'bin')


def run(args):
    return subprocess.run(args, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT).stdout.decode('utf-8', 'replace')


def dlls(exe):
    out = run([os.path.join(LLVM, 'llvm-objdump.exe'), '-p', exe])
    return sorted(set(m.lower() for m in re.findall(r'DLL Name:\s*(\S+)', out)))


def main():
    bad = 0
    for o in ('guicy.o', 'guicy_full.o', 'guicy_nogpu.o'):
        data = open(os.path.join(B, o), 'rb').read().lower()
        hits = [w for w in (b'd3d11', b'dxgi', b'd3d') if w in data]
        print('g1check: %-14s %s' % (o, 'no D3D or DXGI string' if not hits else 'HOLDS ' + ', '.join(h.decode() for h in hits)))
        bad += bool(hits)
    flags = os.environ.get('CLANG_FLAGS', '').split()
    pre = run(['clang'] + flags + ['-x', 'c', '-E', '-DGUICY_IMPLEMENTATION', os.path.join(ROOT, 'guicy.h')])
    inc = sorted(set(m for m in re.findall(r'#\s*\d+\s+"([^"]*(?:d3d|dxgi)[^"]*)"', pre, re.I)))
    print('g1check: the default implementation, preprocessed: %s' % ('includes no D3D header' if not inc else 'INCLUDES ' + ', '.join(inc)))
    bad += bool(inc)
    und = run([os.path.join(LLVM, 'llvm-nm.exe'), '-u', os.path.join(B, 'guicy_gpu.o')])
    d3d = [l.strip() for l in und.splitlines() if re.search(r'D3D11Create|CreateDXGI|DXGI', l)]
    print('g1check: guicy_gpu.o imports by name from d3d11 / dxgi: %s' % (', '.join(d3d) if d3d else 'nothing'))
    bad += bool(d3d)
    a, g = dlls(os.path.join(B, 'demo.exe')), dlls(os.path.join(B, 'demo_gpu.exe'))
    print('g1check: demo.exe imports %s; demo_gpu.exe %s' % (', '.join(a), 'the same' if a == g else ', '.join(g)))
    bad += a != g
    return bad


if __name__ == '__main__':
    sys.exit(main())
