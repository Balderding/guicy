"""gylayout's gate: for every sample layout, the generated C compiles at the repo's warning flags with
-Werror, and the picture of the program built from it is byte-equal to gylayout's own canvas picture.

    python -I tools/gylayout_check.py         (build.cmd gylayout runs it after building build\\gylayout.exe)

Per sample in tools/gylayout/samples/*.gyl:
  1. the file is canonical: gylayout --resave writes the same bytes back (the writer is deterministic);
  2. gylayout --gen writes <name>.h and <name>.c into work/gylayout/<sample>/;
  3. clang builds tools/gylayout/gate_host.c with them (-Wall -Wextra -Werror -Wshadow -Wstrict-prototypes);
  4. gate_host --shot and gylayout --canvas, at the layout's own size, write PNGs that must be equal.
The extra layouts in GOOD (written to work/gylayout/good/) go through the same four steps.
Then the reader must refuse a set of bad files (all or nothing: exit 1, nothing written), gylayout
--selftest must pass (the editing actions, keys, a canvas click, typing), and the smoke test: gylayout
--shot of the designer's page, off screen, must write a PNG.
Needs the compiler environment (build.cmd sets it). Every program runs hidden (no window)."""
import os, subprocess, sys, glob

NO_WINDOW = 0x08000000
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'build', 'gylayout.exe')
OUT = os.path.join(ROOT, 'work', 'gylayout')
W = ['-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-Wshadow', '-Wstrict-prototypes', '-DGUICY_FORMAT_CHECK']

BAD = {   # name: file text; every one must be refused
    'header': 'gyl 2\nname a\nsize 100 100\n',
    'no_size': 'gyl 1\nname a\ntext t label="x"\n',
    'indent': 'gyl 1\nname a\nsize 100 100\npanel p\n   text t label="x"\n',
    'jump': 'gyl 1\nname a\nsize 100 100\npanel p\n    text t label="x"\n',
    'kind': 'gyl 1\nname a\nsize 100 100\nwidget t\n',
    'key': 'gyl 1\nname a\nsize 100 100\nbutton b colour="x"\n',
    'twice': 'gyl 1\nname a\nsize 100 100\nbutton b label="x" label="y"\n',
    'dup_id': 'gyl 1\nname a\nsize 100 100\nbutton b\nbutton b\n',
    'c_name': 'gyl 1\nname a\nsize 100 100\nbutton 2b\n',
    'keyword': 'gyl 1\nname int\nsize 100 100\n',
    'string_end': 'gyl 1\nname a\nsize 100 100\nbutton b label="x\n',
    'long': 'gyl 1\nname a\nsize 100 100\nbutton b label="' + 'x' * 200 + '"\n',
    'control': 'gyl 1\nname a\nsize 100 100\nbutton b label="a\tb"\n',
    'utf8': 'gyl 1\nname a\nsize 100 100\nbutton b label="\xff"\n',
    'number': 'gyl 1\nname a\nsize 100 100\nslider s value=0.1234\n',
    'range': 'gyl 1\nname a\nsize 100 100\nprogress p value=2\n',
    'size': 'gyl 1\nname a\nsize 10 100\n',
    'split_one': 'gyl 1\nname a\nsize 100 100\nsplit s\n  pane p\n',
    'pane_alone': 'gyl 1\nname a\nsize 100 100\npane p\n',
    'dock_in_scroll': 'gyl 1\nname a\nsize 100 100\nscroll s\n  dock d\n',
    'dock_late': 'gyl 1\nname a\nsize 100 100\ntext t\ndock d\n',
    'tile_mixed': 'gyl 1\nname a\nsize 100 100\ntile t label="A"\ntext x\n',
    'tile_nested': 'gyl 1\nname a\nsize 100 100\npanel p\n  tile t label="A"\n',
    'items_box': 'gyl 1\nname a\nsize 100 100\nitems i\n  panel p\n',
    'field_clash': 'gyl 1\nname a\nsize 100 100\nbutton b\ncheck b_clicked\n',
    'whole_dip': 'gyl 1\nname a\nsize 100 100\ndock d def=10.5\n',
    'tab_of': 'gyl 1\nname a\nsize 100 100\ntile t label="A" tab_of="B"\n',
    'macro_null': 'gyl 1\nname a\nsize 100 100\nbutton NULL\n',
    'macro_error': 'gyl 1\nname a\nsize 100 100\ncheck ERROR\n',
    'macro_gy': 'gyl 1\nname a\nsize 100 100\ncheck GY_H\n',
    'macro_group': 'gyl 1\nname a\nsize 100 100\nradio r group="FALSE"\n',
    'tab_of_long': 'gyl 1\nname a\nsize 100 100\ntile t label="%s"\ntile u label="B" tab_of="%s"\n' % ('x' * 40, 'x' * 40),
    'col_holds': 'gyl 1\nname a\nsize 100 100\ntable t\n  col c\n    text x\n',
    'nul': 'gyl 1\nname a\nsize 100 100\nbutton b label="a\x00"\n',
}
GOOD = {  # name: canonical file text; each goes through the samples' steps (canonical, builds at -Werror, same picture)
    'multi': 'gyl 1\nname multi\nsize 400 300\ntable t rows=30 flags=multi|stripes\n  col c1 label="Name"\n  col c2 label="Size"\n',
    'no_fields': 'gyl 1\nname nofields\nsize 300 200\npanel p\n  text t label="Only text"\n  section sec label="No state"\n',
}


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=ROOT, creationflags=NO_WINDOW, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kw)


def main():
    fails = 0
    if not os.path.exists(EXE):
        print('FAIL no build\\gylayout.exe (run build.cmd first)')
        return 1
    flags = os.environ.get('CLANG_FLAGS', '').split()
    os.makedirs(OUT, exist_ok=True)
    samples = sorted(glob.glob(os.path.join(ROOT, 'tools', 'gylayout', 'samples', '*.gyl')))
    if len(samples) < 3:
        print('FAIL fewer than 3 samples')
        return 1
    good_dir = os.path.join(OUT, 'good')
    os.makedirs(good_dir, exist_ok=True)
    goods = []
    for k, t in sorted(GOOD.items()):
        goods.append(os.path.join(good_dir, 'good_' + k + '.gyl'))
        with open(goods[-1], 'wb') as f:
            f.write(t.encode('utf-8'))
    for s in samples + goods:
        base = os.path.splitext(os.path.basename(s))[0]
        d = os.path.join(OUT, base)
        os.makedirs(d, exist_ok=True)
        text = open(s, 'rb').read().replace(b'\r\n', b'\n')   # a checkout may turn the samples' LF into CRLF; gylayout writes LF
        lines = text.decode('utf-8').split('\n')
        name = lines[1].split(' ', 1)[1]
        w, h = lines[2].split(' ')[1:3]
        # 1. canonical and deterministic
        again = os.path.join(d, base + '.resaved.gyl')
        p = run([EXE, '--resave', s, again])
        if p.returncode or open(again, 'rb').read() != text:
            print('FAIL %s: --resave did not give the same bytes (%d)' % (base, p.returncode)); fails += 1; continue
        # 2. the C
        p = run([EXE, '--gen', s, d])
        if p.returncode:
            print('FAIL %s: --gen: %s' % (base, p.stdout.decode('utf-8', 'replace').strip())); fails += 1; continue
        with open(os.path.join(d, 'gate_layout.h'), 'w', newline='\n') as f:
            f.write('#include "%s.h"\ntypedef %s_state gate_state;\n#define gate_setup %s_setup\n#define gate_frame %s_frame\n' % (name, name, name, name))
        # 3. it builds without a warning
        host = os.path.join(d, 'gate_host.exe')
        p = run(['clang'] + flags + W + ['-I' + d, '-I' + ROOT, '-static', '-mwindows', '-o', host,
                 os.path.join(ROOT, 'tools', 'gylayout', 'gate_host.c'), os.path.join(d, name + '.c'), '-lgdi32', '-luser32'])
        if p.returncode:
            print('FAIL %s: the generated C does not build:\n%s' % (base, p.stdout.decode('utf-8', 'replace'))); fails += 1; continue
        # 4. the same picture
        a, b = os.path.join(d, 'app.png'), os.path.join(d, 'canvas.png')
        for f in (a, b):
            if os.path.exists(f):
                os.remove(f)
        p1 = run([host, '--shot', a, w, h])
        p2 = run([EXE, '--canvas', b, w, h, s])
        if p1.returncode or p2.returncode or not os.path.exists(a) or not os.path.exists(b):
            print('FAIL %s: a picture was not written (%d, %d) %s %s' % (base, p1.returncode, p2.returncode, p1.stdout, p2.stdout)); fails += 1; continue
        pa, pb = open(a, 'rb').read(), open(b, 'rb').read()
        if pa != pb:
            print('FAIL %s: the generated program\'s picture differs from the canvas (%d / %d bytes)' % (base, len(pa), len(pb))); fails += 1; continue
        print('PASS %s: canonical, the C builds at -Werror, the pictures are equal (%s x %s, %d bytes)' % (base, w, h, len(pa)))
    # the reader refuses bad input, all or nothing
    bad_dir = os.path.join(OUT, 'bad')
    os.makedirs(bad_dir, exist_ok=True)
    refused = 0
    for k, t in sorted(BAD.items()):
        src, dst = os.path.join(bad_dir, k + '.gyl'), os.path.join(bad_dir, k + '.out.gyl')
        with open(src, 'wb') as f:
            f.write(t.encode('latin-1'))
        if os.path.exists(dst):
            os.remove(dst)
        p = run([EXE, '--resave', src, dst])
        if p.returncode != 1 or os.path.exists(dst):
            print('FAIL bad file %s was not refused (%d)' % (k, p.returncode)); fails += 1
        else:
            refused += 1
    print('PASS the reader refused %d of %d bad files' % (refused, len(BAD)) if refused == len(BAD) else 'FAIL the reader refused only %d of %d bad files' % (refused, len(BAD)))
    # the editing actions and keys, off screen
    p = run([EXE, '--selftest'])
    out = p.stdout.decode('utf-8', 'replace')
    if p.returncode or 'FAIL' in out or 'selftest: 0 failed' not in out:
        print(out.rstrip()); print('FAIL selftest (%d)' % p.returncode); fails += 1
    else:
        print('PASS selftest: %d checks of the editing actions, keys, canvas click and typing' % out.count('PASS selftest'))
    # smoke: the designer's page off screen
    shot = os.path.join(OUT, 'designer.png')
    if os.path.exists(shot):
        os.remove(shot)
    p = run([EXE, '--shot', shot, '1280', '800', samples[0]])
    if p.returncode or not os.path.exists(shot) or open(shot, 'rb').read(8) != b'\x89PNG\r\n\x1a\n':
        print('FAIL smoke: gylayout --shot (%d) %s' % (p.returncode, p.stdout.decode('utf-8', 'replace'))); fails += 1
    else:
        print('PASS smoke: gylayout --shot wrote %s' % os.path.relpath(shot, ROOT))
    print('gylayout gate: %d sample(s) and %d extra layout(s), %d failed' % (len(samples), len(goods), fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
