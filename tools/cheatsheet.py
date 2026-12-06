"""cheatsheet.py [OUT.html] [--fragment]: the GUICy cheat sheet, made from guicy.h's public part.

Every public function (gy_*) with its own comment from the header, grouped by the header's sections, in one page
(docs/cheatsheet.html by default). Functions that exist only with GUICY_TILING_FULL, or only without
GUICY_NO_OVERLAY, carry a tag. Standard library only; run it after any change to the header's public part:
    python -I tools/cheatsheet.py
--fragment writes the page without <html>/<head>/<body> (for hosts that wrap the page themselves).
"""
import html, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FN = re.compile(r'^\s*((?:const\s+|unsigned\s+|struct\s+)*(?:void|int|float|double|char|unsigned|uint32_t|uint64_t|size_t|gy_\w+)[\s*]+?)\s*(gy_\w+)\s*\(')
GROUP_ID = re.compile(r'\s*\((?:[WTGPRFO]\d[\w.]*(?: core)?|plans/[^)]*|[^)]*\bplans/[^)]*)\)|\b[WTGP]\d\w*(?:\.\d+)?(?: core)?:\s*'
                      r'|\s*\b(?:g\d|full|p\d|t\d|w\d)\.md[^;,.)]*')

# the header's section titles -> the sheet's boxes (several header sections may share one box)
BOX = [
    ('Window and frame', ['a window', 'speed', "an app's own window", 'the frame without a window']),
    ('Input', ['input']),
    ('Layout', ['layout']),
    ('Widgets', ['widgets', 'more buttons', 'more sliders']),
    ('Text fields', ['more fields', 'the multi-line text box']),
    ('Containers', ['containers']),
    ('Docks, item rows, N-way splits', ['docks', 'row items', 'N-way splits']),
    ('Lists and tables', ['lists and tables']),
    ('Popups and menus', ['popups and menus', 'menus']),
    ('Pickers', ['pickers']),
    ('Tiling', ['tiling']),
    ('Images and the canvas', ['images and the canvas']),
    ('Pixel icons', ['pixel icons']),
    ('Scale', ['scale']),
    ('Fonts, theme, styles, stats, errors', ['fonts, theme', 'styles']),   # styles: its header sits before stats, X-ray, errors
]


def box_of(title):
    t = title.lower()
    for name, keys in BOX:
        for k in keys:
            if t.startswith(k.lower()):
                return name
    return None


def clean(text):
    text = GROUP_ID.sub(' ', text)
    text = re.sub(r'\s+', ' ', text).strip()
    text = re.sub(r'\s+([.,;:)])', r'\1', text).replace('( ', '(')
    return text[:1].upper() + text[1:] if text else text


def parse(header):
    lines = open(header, encoding='utf-8').read().replace('\r\n', '\n').split('\n')
    end = next(i for i, l in enumerate(lines) if l.startswith('#ifdef GUICY_IMPLEMENTATION'))
    lines = lines[:end]
    cond, box, out, i, above = [], None, [], 0, (-1, '')
    version = next(re.search(r'"(.*)"', l).group(1) for l in lines if l.startswith('#define GUICY_VERSION'))
    while i < len(lines):
        l = lines[i]
        m = re.match(r'/\* --- (.*?)\s*(?:-{3,}.*)?(?:\*/)?$', l)
        if m:
            b = box_of(re.sub(r'\s*\(.*', '', m.group(1)).rstrip(' :-'))
            if b:
                box = b
            elif not m.group(1).startswith('docks, row items'):
                box = None
            i += 1
            continue
        s = l.strip()
        if s.startswith('/*'):                 # a comment block of its own: the note of the function right under it
            blk = s
            while '*/' not in blk:
                i += 1
                blk += ' ' + lines[i].strip()
            above = (i + 1, blk[2:].split('*/')[0])
            i += 1
            continue
        if s.startswith('#if'):
            w = s.split()
            word = w[1] if len(w) > 1 else ''
            tag = {'#ifdef GUICY_TILING_FULL': 'FULL', '#ifndef GUICY_NO_OVERLAY': 'OVERLAY',
                   '#ifdef GUICY_GPU': 'GPU', '#ifdef GUICY_TESTS': 'TESTS'}.get(w[0] + ' ' + word, '')
            cond.append(tag)
            i += 1
            continue
        if s.startswith('#else'):
            cond[-1] = {'FULL': 'NOT FULL', 'OVERLAY': 'NO_OVERLAY'}.get(cond[-1], '') if cond else ''
            i += 1
            continue
        if s.startswith('#endif'):
            if cond:
                cond.pop()
            i += 1
            continue
        m = FN.match(l)
        if m and box and 'TESTS' not in cond and not l.lstrip().startswith(('typedef', 'return', '/*', '#')):
            # the prototype: up to the ';' that closes it
            proto, start = l, i
            while proto.count('(') > proto.count(')') or ';' not in proto.split('/*')[0]:
                i += 1
                proto += '\n' + lines[i]
            code, _, rest = proto.partition(';')
            comment = ''
            if '/*' in rest:
                comment = rest.split('/*', 1)[1]
                while '*/' not in comment:
                    i += 1
                    comment += ' ' + lines[i].strip()
                comment = comment.split('*/')[0]
            if not comment.strip() and above[0] == start:
                comment = above[1]
            code = re.sub(r'\s*GY__PRINTF\([^)]*\)', '', code)
            code = re.sub(r'\s+', ' ', code).strip()
            mm = re.match(r'(.*?)\b(gy_\w+)\s*\((.*)\)$', code)
            if mm:
                tags = [t for t in cond if t in ('FULL', 'OVERLAY', 'GPU', 'NOT FULL', 'NO_OVERLAY')]
                out.append((box, mm.group(1).strip(), mm.group(2), mm.group(3).strip(), clean(comment), tags))
        i += 1
    return version, out


TAG_TEXT = {'FULL': ('full', 'Only with #define GUICY_TILING_FULL'),
            'OVERLAY': ('overlay', 'Left out by #define GUICY_NO_OVERLAY'),
            'GPU': ('gpu', 'Only with #define GUICY_GPU'),
            'NOT FULL': ('not full', 'Only without GUICY_TILING_FULL'),
            'NO_OVERLAY': ('no overlay', 'Only with GUICY_NO_OVERLAY')}

CSS = r"""
:root {
  /* layout: a reference sheet; the header's sections are boxes in balanced columns, one signature per line */
  --paper: #f5f6f2; --sheet: #ffffff; --ink: #1d2420; --dim: #5d6862; --rule: #dde2dc;
  --accent: #2f7a3e; --accent-soft: #e6f1e6; --type: #6a5a1c; --name: #17345f; --param: #3d4a43;
  --tag: #6b4c8a; --tag-soft: #efe8f5;
  --display: "Space Grotesk", "Segoe UI", system-ui, sans-serif;
  --body: "Inter", "Segoe UI", system-ui, sans-serif;
  --mono: "JetBrains Mono", "Cascadia Mono", Consolas, ui-monospace, monospace;
}
@media (prefers-color-scheme: dark) {
  :root:not([data-theme="light"]) {
    color-scheme: dark;
    --paper: #121714; --sheet: #19201b; --ink: #e3e9e4; --dim: #9aa69f; --rule: #2c3530;
    --accent: #7cc98a; --accent-soft: #203427; --type: #d8bd6a; --name: #9cc0f0; --param: #c1cbc4;
    --tag: #c6a8e6; --tag-soft: #2c2338;
  }
}
:root[data-theme="dark"] {
  color-scheme: dark;
  --paper: #121714; --sheet: #19201b; --ink: #e3e9e4; --dim: #9aa69f; --rule: #2c3530;
  --accent: #7cc98a; --accent-soft: #203427; --type: #d8bd6a; --name: #9cc0f0; --param: #c1cbc4;
  --tag: #c6a8e6; --tag-soft: #2c2338;
}
body { background: var(--paper); color: var(--ink); font-family: var(--body); font-size: 14px; line-height: 1.45; }
.wrap { max-width: 1680px; margin: 0 auto; padding-block: 28px 48px;
  padding-left: max(16px, env(safe-area-inset-left, 0px)); padding-right: max(16px, env(safe-area-inset-right, 0px)); }
header.top { display: flex; flex-wrap: wrap; gap: 20px 40px; align-items: flex-end; justify-content: space-between;
  border-bottom: 2px solid var(--ink); padding-bottom: 16px; margin-bottom: 22px; }
h1 { font-family: var(--display); font-size: 2.1rem; line-height: 1.1; margin: 0; letter-spacing: -0.01em; text-wrap: balance; }
h1 small { font-size: 0.95rem; font-weight: 500; color: var(--dim); letter-spacing: 0.02em; margin-left: 10px; }
.lede { margin: 6px 0 0; color: var(--dim); max-width: 62ch; }
.find { display: flex; flex-direction: column; gap: 4px; min-width: min(320px, 100%); }
.find label { font-size: 0.72rem; text-transform: uppercase; letter-spacing: 0.08em; color: var(--dim); }
.find input { font: 15px var(--mono); padding: 8px 10px; border: 1px solid var(--rule); border-radius: 4px;
  background: var(--sheet); color: var(--ink); }
.find input:focus { outline: 2px solid var(--accent); outline-offset: 1px; }
.count { font-size: 0.8rem; color: var(--dim); font-variant-numeric: tabular-nums; }
.intro { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(100%, 420px), 1fr)); gap: 18px; margin-bottom: 22px; }
.sheet { columns: 3 460px; column-gap: 18px; }
section.box { break-inside: avoid; background: var(--sheet); border: 1px solid var(--rule); border-radius: 6px;
  margin: 0 0 18px; display: inline-block; width: 100%; }
section.box > h2 { font-family: var(--display); font-size: 1rem; margin: 0; padding: 9px 14px;
  border-bottom: 1px solid var(--rule); display: flex; justify-content: space-between; gap: 10px; align-items: baseline; }
section.box > h2 span { font-family: var(--body); font-weight: 400; font-size: 0.75rem; color: var(--dim); font-variant-numeric: tabular-nums; }
section.box > h2::before { content: ""; width: 8px; height: 8px; border-radius: 2px; background: var(--accent); flex: none; align-self: center; }
section.box > h2 b { flex: 1; font-weight: 600; }
ol.fns { list-style: none; margin: 0; padding: 4px 0; }
ol.fns li { padding: 5px 14px; border-top: 1px solid transparent; }
ol.fns li + li { border-top-color: var(--rule); }
ol.fns li:target { background: var(--accent-soft); }
.sig { font-family: var(--mono); font-size: 12.5px; line-height: 1.5; overflow-wrap: anywhere; color: var(--param); }
.sig .t { color: var(--type); }
.sig a { color: var(--name); font-weight: 700; text-decoration: none; }
.sig a:hover, .sig a:focus-visible { text-decoration: underline; }
.doc { color: var(--dim); font-size: 12.5px; margin-top: 1px; }
.tag { display: inline-block; font: 600 10px/1 var(--body); text-transform: uppercase; letter-spacing: 0.06em;
  color: var(--tag); background: var(--tag-soft); border-radius: 3px; padding: 3px 5px; margin-left: 6px; vertical-align: 1px; }
.code { background: var(--sheet); border: 1px solid var(--rule); border-radius: 6px; overflow-x: auto; }
.code h2, .opts h2 { font-family: var(--display); font-size: 1rem; margin: 0; padding: 9px 14px; border-bottom: 1px solid var(--rule); }
.code pre { margin: 0; padding: 12px 14px; font: 12.5px/1.55 var(--mono); color: var(--ink); }
.code pre .c { color: var(--dim); }
.code pre .k { color: var(--type); }
.code pre .f { color: var(--name); font-weight: 700; }
.opts { background: var(--sheet); border: 1px solid var(--rule); border-radius: 6px; }
.opts dl { margin: 0; padding: 6px 14px 10px; display: grid; grid-template-columns: max-content 1fr; gap: 6px 14px; }
.opts dt { font: 600 12.5px var(--mono); color: var(--name); }
.opts dd { margin: 0; color: var(--dim); font-size: 12.5px; }
footer { margin-top: 10px; color: var(--dim); font-size: 12px; }
footer a, .lede a { color: var(--accent); }
[hidden] { display: none !important; }
@media (max-width: 560px) { .opts dl { grid-template-columns: 1fr; } .opts dd { margin-bottom: 6px; } h1 { font-size: 1.7rem; } }
"""

JS = r"""
(function () {
  var q = document.getElementById('find'), n = document.getElementById('count');
  var items = Array.prototype.slice.call(document.querySelectorAll('ol.fns li'));
  var boxes = Array.prototype.slice.call(document.querySelectorAll('section.box'));
  function run() {
    var w = q.value.trim().toLowerCase().split(/\s+/).filter(Boolean), shown = 0;
    items.forEach(function (li) {
      var t = li.getAttribute('data-k'), ok = w.every(function (x) { return t.indexOf(x) >= 0; });
      li.hidden = !ok; if (ok) shown++;
    });
    boxes.forEach(function (b) { b.hidden = !b.querySelector('li:not([hidden])'); });
    n.textContent = w.length ? shown + ' of ' + items.length + ' functions' : items.length + ' functions';
  }
  q.addEventListener('input', run);
  document.addEventListener('keydown', function (e) {
    if (e.key === '/' && document.activeElement !== q) { e.preventDefault(); q.focus(); q.select(); }
    else if (e.key === 'Escape' && document.activeElement === q) { q.value = ''; run(); }
  });
  run();
})();
"""

HELLO = """<span class="k">#define</span> GUICY_IMPLEMENTATION        <span class="c">/* in ONE .c file */</span>
<span class="k">#include</span> "guicy.h"

<span class="k">int</span> main(<span class="k">void</span>) {
    <span class="k">int</span> clicks = 0;
    <span class="k">if</span> (!<span class="f">gy_open</span>(&amp;(gy_desc){ .title = "Hello", .w = 320, .h = 120 })) <span class="k">return</span> 1;
    <span class="k">while</span> (<span class="f">gy_frame</span>()) {          <span class="c">/* sleeps until something happens */</span>
        <span class="f">gy_text</span>("Clicked %d times", clicks);
        <span class="k">if</span> (<span class="f">gy_button</span>("Click me")) clicks++;
    }
    <span class="f">gy_shutdown</span>();
    <span class="k">return</span> 0;
}
<span class="c">/* clang -O2 hello.c -lgdi32 -luser32   (or gcc) */</span>"""

OPTS = [
    ('GUICY_IMPLEMENTATION', 'Define in one .c file before the include; include it without the define anywhere else.'),
    ('GUICY_TILING_FULL', 'The user\'s own locks, layout undo, automatic layouts and workspaces (functions tagged FULL).'),
    ('GUICY_GPU', 'The hybrid GPU renderer (D3D11, loaded at run time). GUICY_NO_GPU drops it again.'),
    ('GUICY_NO_OVERLAY', 'Leaves out inner windows, modal dialogs and floating tiles (functions tagged OVERLAY).'),
    ('GUICY_NO_CRT', 'For a program with no C library: GUICy defines memcpy, memset and memmove itself.'),
    ('GUICY_USE_CRT', 'Use the C library\'s memset and memcpy instead of GUICy\'s own.'),
    ('GUICY_NO_ASM', 'No hand-written assembly.'),
]


def sig_html(ret, name, params):
    p = html.escape(params)
    p = re.sub(r'\b(const|int|float|double|char|void|unsigned|uint32_t|uint64_t|size_t|gy_\w+)\b',
               r'<span class="t">\1</span>', p)
    return '<span class="t">%s</span> <a href="#%s">%s</a>(%s)' % (html.escape(ret), name, name, p)


def build(version, fns, fragment):
    order = [b for b, _ in BOX]
    by = {b: [f for f in fns if f[0] == b] for b in order}
    boxes = []
    for b in order:
        if not by[b]:
            continue
        lis = []
        for _, ret, name, params, doc, tags in by[b]:
            tg = ''.join('<span class="tag" title="%s">%s</span>' % (TAG_TEXT[t][1], TAG_TEXT[t][0]) for t in tags)
            key = (name + ' ' + params + ' ' + doc + ' ' + b).lower()
            lis.append('<li id="%s" data-k="%s"><div class="sig">%s%s</div>%s</li>' % (
                name, html.escape(key, quote=True), sig_html(ret, name, params), tg,
                '<div class="doc">%s</div>' % html.escape(doc) if doc else ''))
        boxes.append('<section class="box"><h2><b>%s</b><span>%d</span></h2><ol class="fns">%s</ol></section>' % (
            html.escape(b), len(by[b]), '\n'.join(lis)))
    opts = ''.join('<dt>%s</dt><dd>%s</dd>' % (k, html.escape(v)) for k, v in OPTS)
    body = """<div class="wrap">
<header class="top">
  <div>
    <h1>GUICy cheat sheet<small>v%(v)s</small></h1>
    <p class="lede">Every public function in <code>guicy.h</code>, an immediate-mode GUI library for Windows in one C header.
    Each line is the function as declared, with the header's own note under it.
    <a href="https://github.com/Balderding/guicy">github.com/Balderding/guicy</a></p>
  </div>
  <div class="find">
    <label for="find">Find a function (press /)</label>
    <input id="find" type="search" placeholder="button, tiles, color ..." autocomplete="off" spellcheck="false">
    <span class="count" id="count"></span>
  </div>
</header>
<div class="intro">
  <div class="code"><h2>A whole program</h2><pre>%(hello)s</pre></div>
  <div class="opts"><h2>Build switches (#define before the include)</h2><dl>%(opts)s</dl></div>
</div>
<div class="sheet">
%(boxes)s
</div>
<footer>Made from guicy.h %(v)s by tools/cheatsheet.py. Coordinates and sizes are in DIPs (1/96 inch at 100 %%); colours are gy_color (0xAARRGGBB). The pixel icons built in with GUICY_RAYGUI_ICONS are raygui's, by Ramon Santamaria (raysan5), <a href="https://github.com/raysan5/raygui">github.com/raysan5/raygui</a>, under the zlib/libpng licence (LICENSE-raygui-icons.txt), for testing until GUICy has its own set.</footer>
</div>""" % {'v': version, 'hello': HELLO, 'opts': opts, 'boxes': '\n'.join(boxes)}
    head = ('<title>GUICy cheat sheet</title>\n<meta name="claude:viewport-fit-sides" content="cover">\n'
            '<link rel="preconnect" href="https://fonts.googleapis.com">\n'
            '<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Inter:wght@400;600&amp;'
            'family=JetBrains+Mono:wght@400;600;700&amp;family=Space+Grotesk:wght@500;600&amp;display=swap">\n'
            '<style>%s</style>\n' % CSS)
    if fragment:
        return head + body + '\n<script>%s</script>\n' % JS
    return ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
            '<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">\n'
            + head + '</head>\n<body>\n' + body + '\n<script>%s</script>\n</body>\n</html>\n' % JS)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    out = args[0] if args else os.path.join(ROOT, 'docs', 'cheatsheet.html')
    version, fns = parse(os.path.join(ROOT, 'guicy.h'))
    open(out, 'w', encoding='utf-8', newline='\n').write(build(version, fns, '--fragment' in sys.argv))
    names = [f[2] for f in fns]
    dup = sorted({n for n in names if names.count(n) > 1})
    print('cheatsheet: %d functions in %d boxes -> %s%s' % (len(fns), len({f[0] for f in fns}), out,
                                                          ('; declared twice: ' + ', '.join(dup)) if dup else ''))


if __name__ == '__main__':
    main()
