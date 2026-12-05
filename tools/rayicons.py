"""rayicons.py: raygui's pixel icons as GUICy's GY_PIX_* table (for testing, with credit). Standard library only.

    python -I tools/rayicons.py convert RAYGUI_H    reads raygui.h (as data, never run) and rewrites, in guicy.h, the
                                                    parts between the "rayicons" markers: the GY_PIX_* names, the
                                                    name table, and raygui's notice and icon data; and writes
                                                    LICENSE-raygui-icons.txt with the same notice
    python -I tools/rayicons.py check RAYGUI_H      the same, but only says whether guicy.h and the licence file
                                                    already hold exactly that (exit 1 when not)
    python -I tools/rayicons.py gate                the build's gate: raygui's full notice stands, word for word,
                                                    right above the icon data in guicy.h, and LICENSE-raygui-icons.txt
                                                    holds the same notice (exit 1 when not)
    python -I tools/rayicons.py nm DEFAULT.o RAYGUI.o   the object built without GUICY_RAYGUI_ICONS holds no raygui
                                                    icon data (no gy__pix_raygui), the one built with it does

raygui is by Ramon Santamaria (raysan5), https://github.com/raysan5/raygui, under the zlib/libpng licence. Only
its icon data is taken; raygui's icon numbers never become part of GUICy's API (the GY_PIX_* names skip its empty
icon 0 and start at 0x100). The data is pinned to the release and commit below; convert refuses another file.
"""
import os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADER = os.path.join(ROOT, 'guicy.h')
LICENCE = os.path.join(ROOT, 'LICENSE-raygui-icons.txt')
PIN_VERSION = '5.0'
PIN_COMMIT = '020a61bebcbe288b4414de3416e219ef40af847a'
LINK = 'https://github.com/raysan5/raygui'
RENAME = {'1UP': 'ONE_UP'}                     # GUICy's names are C identifiers that never start with a digit
MARKS = ('names', 'strings', 'data')


def die(msg):
    print('rayicons: ' + msg)
    sys.exit(1)


def read_raygui(path):
    with open(path, 'r', encoding='utf-8', errors='strict') as f:
        src = f.read().replace('\r\n', '\n')
    m = re.search(r'#define\s+RAYGUI_VERSION\s+"([^"]+)"', src)
    if not m or m.group(1) != PIN_VERSION:
        die('this raygui.h is version %s, not the pinned %s' % (m.group(1) if m else '?', PIN_VERSION))
    # the notice: from "LICENSE: zlib/libpng" to clause 3, with the comment's "*   " taken off each line
    lines = src.split('\n')
    try:
        a = next(i for i, l in enumerate(lines) if l.strip('* ').startswith('LICENSE: zlib/libpng'))
        b = next(i for i in range(a, len(lines)) if 'This notice may not be removed or altered' in lines[i])
    except StopIteration:
        die('no zlib/libpng notice found in raygui.h')
    notice = []
    for l in lines[a:b + 1]:
        if not l.startswith('*'):
            die('unexpected notice line: %r' % l)
        t = l[1:]
        notice.append(t[3:] if t.startswith('   ') else t.strip())
    # the names: the GuiIconName enum (ICON_NAME = n)
    e = re.search(r'typedef enum \{(.*?)\}\s*GuiIconName;', src, re.S)
    if not e:
        die('no GuiIconName enum')
    names = {}
    for nm, num in re.findall(r'\bICON_(\w+)\s*=\s*(\d+)', e.group(1)):
        names[int(num)] = nm
    # the data: guiIcons[], 8 unsigned ints an icon (two 16-pixel rows each, low half first, bit k = column k)
    d = re.search(r'static unsigned int guiIcons\[[^\]]*\]\s*=\s*\{(.*?)\};', src, re.S)
    if not d:
        die('no guiIcons array')
    words = [int(w, 16) for w in re.findall(r'0x([0-9a-fA-F]{8})', re.sub(r'//[^\n]*', '', d.group(1)))]
    if len(words) % 8:
        die('guiIcons is not a whole number of icons')
    icons = []
    for num in sorted(names):
        if num == 0:
            continue                           # raygui's ICON_NONE (empty)
        w = words[num * 8:num * 8 + 8]
        if len(w) < 8:
            die('no data for ICON_%s' % names[num])
        rows = []
        for r in range(16):
            v = (w[r // 2] >> (16 * (r % 2))) & 0xFFFF
            rows.append(int('{:016b}'.format(v)[::-1], 2))   # GUICy's rows: the top bit is the left pixel
        if not any(rows):
            continue                           # an empty slot is not an icon
        nm = RENAME.get(names[num], names[num])
        if not re.match(r'^[A-Z_][A-Z0-9_]*$', nm):
            die('name %r is not a C identifier' % nm)
        icons.append((nm, rows))
    return notice, icons


def wrap(items, indent, width=112):
    out, line = [], indent
    for it in items:
        if len(line) + len(it) + 1 > width and line.strip():
            out.append(line.rstrip())
            line = indent
        line += it + ' '
    if line.strip():
        out.append(line.rstrip())
    return out


def parts(notice, icons):
    names = ['GY_PIX_%s%s,' % (nm, ' = GY_PIX_FIRST' if i == 0 else '') for i, (nm, _) in enumerate(icons)]
    p_names = wrap(names, '       ')
    p_strings = ['static const char gy__pix_names[] =   /* GY_PIX_* without the prefix, in order, each ended by a zero */']
    p_strings += wrap(['"%s\\0"' % nm for nm, _ in icons], '    ')
    p_strings[-1] += ';'
    p_data = ['/* These pixel icons are raygui\'s, by Ramon Santamaria (raysan5), ' + LINK + ',',
              '   included only for testing until GUICy has its own set. Taken from raygui ' + PIN_VERSION + ' (commit',
              '   ' + PIN_COMMIT + '), whose licence and notice follow, unaltered:',
              '']
    p_data += [('   ' + l).rstrip() for l in notice]
    p_data += ['',
               '   Converted from raygui\'s guiIcons array by tools/rayicons.py: one row of 16 pixels per number, the top',
               '   bit the left pixel; raygui\'s empty icon 0 is left out and the names carry GUICy\'s prefix. */',
               'static const uint16_t gy__pix_raygui[GY_PIX_COUNT][16] = {']
    for nm, rows in icons:
        p_data.append('    { ' + ', '.join('0x%04x' % r for r in rows) + ' },   /* ' + nm + ' */')
    p_data.append('};')
    return {'names': p_names, 'strings': p_strings, 'data': p_data}


def licence_text(notice):
    return '\n'.join([
        'The pixel icons that guicy.h builds in with GUICY_RAYGUI_ICONS are raygui\'s, by Ramon Santamaria (raysan5):',
        LINK,
        '',
        'They are included only for testing, until GUICy has its own icon set. They are taken from raygui',
        PIN_VERSION + ' (commit ' + PIN_COMMIT + ') and converted to GUICy\'s row format by',
        'tools/rayicons.py; nothing else of raygui is used. GUICy builds without GUICY_RAYGUI_ICONS contain none',
        'of this data. raygui\'s licence and notice, unaltered:',
        '',
        '----------------------------------------------------------------------------------------------------',
    ] + notice + [''])


def splice(text, name, lines):
    a = '/* rayicons %s: begin (tools/rayicons.py writes the lines up to the end mark) */' % name
    b = '/* rayicons %s: end */' % name
    i, j = text.find(a), text.find(b)
    if i < 0 or j < i:
        die('guicy.h has no "%s" marks' % name)
    i += len(a)
    return text[:i] + '\n' + '\n'.join(lines) + '\n' + text[j:]


def read(path):
    with open(path, 'r', encoding='utf-8', newline='') as f:
        return f.read()


def gate():
    h = read(HEADER).replace('\r\n', '\n')
    if not os.path.exists(LICENCE):
        die('gate: LICENSE-raygui-icons.txt is missing')
    lic = read(LICENCE).replace('\r\n', '\n').split('\n')
    try:
        k = lic.index('-' * 100)
    except ValueError:
        die('gate: LICENSE-raygui-icons.txt has no notice part')
    notice = lic[k + 1:]
    while notice and not notice[-1]:
        notice.pop()
    if not notice or not notice[0].startswith('LICENSE: zlib/libpng') or 'This notice may not be removed' not in notice[-1]:
        die('gate: the notice in LICENSE-raygui-icons.txt is not whole')
    at = h.find('static const uint16_t gy__pix_raygui[')
    if at < 0:
        die('gate: guicy.h has no raygui icon data')
    start = h.rfind('/*', 0, at)
    comment = h[start:at].split('\n')
    if '*/' in h[start + 2:at].rstrip().rstrip('/').rstrip('*') or not h[start:at].rstrip().endswith('*/'):
        die('gate: the comment right above the icon data is not one block')
    body = [l[3:] if l.startswith('   ') else l.strip() for l in comment]
    body = [l.rstrip() for l in body]
    want = [l.rstrip() for l in notice]
    for i in range(len(body) - len(want) + 1):
        if body[i:i + len(want)] == want:
            break
    else:
        die('gate: raygui\'s notice is missing or altered right above the icon data in guicy.h')
    for must in ('Ramon Santamaria (raysan5)', LINK, PIN_COMMIT):
        if must not in h[start:at]:
            die('gate: the credit above the icon data lacks %r' % must)
    print('rayicons gate: raygui\'s notice stands above the icon data (%d lines) and in LICENSE-raygui-icons.txt' % len(want))


def nm(default_o, raygui_o):
    tool = shutil.which('llvm-nm') or shutil.which('nm')
    if not tool:
        die('nm: no llvm-nm on the PATH (call the LLVM env.cmd first)')
    def has(obj):
        p = subprocess.run([tool, obj], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x08000000)
        if p.returncode:
            die('nm: %s failed on %s' % (tool, obj))
        return any(l.split()[-1:] == ['gy__pix_raygui'] for l in p.stdout.decode('utf-8', 'replace').splitlines())
    if has(default_o):
        die('nm: %s (no GUICY_RAYGUI_ICONS) holds raygui\'s icon data' % default_o)
    if not has(raygui_o):
        die('nm: %s (GUICY_RAYGUI_ICONS) holds no raygui icon data' % raygui_o)
    print('rayicons nm: no raygui icon data in %s; the data in %s' % (default_o, raygui_o))


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == 'gate':
        gate()
        return
    if len(sys.argv) == 4 and sys.argv[1] == 'nm':
        nm(sys.argv[2], sys.argv[3])
        return
    if len(sys.argv) < 3 or sys.argv[1] not in ('convert', 'check'):
        print(__doc__)
        sys.exit(2)
    notice, icons = read_raygui(sys.argv[2])
    p = parts(notice, icons)
    h = read(HEADER)
    nl = '\r\n' if '\r\n' in h else '\n'
    t = h.replace('\r\n', '\n')
    for name in MARKS:
        t = splice(t, name, p[name])
    t = t.replace('\n', nl)
    lic = licence_text(notice)
    old_lic = read(LICENCE).replace('\r\n', '\n') if os.path.exists(LICENCE) else None
    if sys.argv[1] == 'check':
        if t != h or old_lic != lic:
            die('check: guicy.h or LICENSE-raygui-icons.txt differs from what convert writes')
        print('rayicons check: %d icons, guicy.h and the licence file are up to date' % len(icons))
        return
    with open(HEADER, 'w', encoding='utf-8', newline='') as f:
        f.write(t)
    with open(LICENCE, 'w', encoding='utf-8', newline='\n') as f:
        f.write(lic)
    print('rayicons: %d icons written (raygui %s, commit %s)' % (len(icons), PIN_VERSION, PIN_COMMIT))


if __name__ == '__main__':
    main()
