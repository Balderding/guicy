"""cheatsheet.py [OUT.html] [--fragment] | --check: the GUICy cheat sheet, made from guicy.h's public part.

Every public function (gy_*) with its signature and its own note from the header, grouped by area, in one offline
HTML page (docs/cheatsheet.html by default): a search box (press /), light and dark mode (follows the system, or the
button), a "new in 0.9" mark (every function not in tools/cheatsheet_api_0.8.txt, the list of v0.8.2), links to the
README section that explains each area or function, and a picture for an area where docs/img or tests/golden has one.
Tags say which functions exist only with GUICY_TILING_FULL, GUICY_GPU or without GUICY_NO_OVERLAY.

A function's note is its own comment; else the comment block right above its run of prototypes (also a section's
text); else "See gy_x." for a pair such as gy_x_begin / gy_x_end, gy_slider / gy_slider_i, gy_zoom_set / gy_zoom.
    python -I tools/cheatsheet.py           write docs/cheatsheet.html
    python -I tools/cheatsheet.py --check   the gate: exit 1 when a public gy_ function is not on the sheet, has no
                                            note, or docs/cheatsheet.html is not what the header makes now
Standard library only; nothing is downloaded, and the page loads nothing from the network.
"""
import base64, html, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FN = re.compile(r'^\s*((?:const\s+|unsigned\s+|struct\s+)*(?:void|int|float|double|char|unsigned|uint32_t|uint64_t|size_t|gy_\w+)[\s*]+?)\s*(gy_\w+)\s*\(')
GROUP_ID = re.compile(r'\s*\((?:[WTGPRFO]\d[\w.]*(?: core)?|plans/[^)]*|[^)]*\bplans/[^)]*)\)|\b[WTGP]\d\w*(?:\.\d+)?(?: core)?:\s*'
                      r'|\s*\b(?:g\d|full|p\d|t\d|w\d)\.md[^;,.)]*')

# the header's section titles -> the sheet's boxes (several header sections may share one box)
BOX = [
    ('Window and frame', ['a window', 'speed', "an app's own window", 'the frame without a window']),
    ('File dialogs and dropped files', ['file dialogs']),
    ('Input', ['input']),
    ('Layout', ['layout']),
    ('Widgets', ['widgets', 'more buttons', 'more sliders']),
    ('Text fields', ['more fields', 'the multi-line text box']),
    ('Containers', ['containers']),
    ('Docks, item rows, N-way splits', ['docks', 'row items', 'N-way splits']),
    ('Lists and tables', ['lists and tables']),
    ('Popups and menus', ['popups and menus', 'menus', 'commands']),
    ('Pickers', ['pickers']),
    ('Tiling', ['tiling']),
    ('Images and the canvas', ['images and the canvas']),
    ('Pixel icons', ['pixel icons']),
    ('Charts (GUICY_PLOT)', ['charts']),   # 1.0 p5
    ('Scale and accessibility', ['scale', 'accessibility basics']),
    ('Fonts, theme, styles, stats, errors', ['fonts, theme', 'styles']),
    ('Version and saved state', ['version and saved state']),   # 1.0   # styles: its header sits before stats, X-ray, errors
]

# each box: the README heading that explains it (None: the README's list of parts) and a picture (docs/img or
# tests/golden), shown folded under the box's title; the pictures go into the page itself, so it stays one file
README_OF = {
    'Window and frame': 'Speed and size', 'File dialogs and dropped files': 'File dialogs and dropped files (new in 0.9)',
    'Tiling': 'How the tiles move', 'Pixel icons': 'Icons (new in 0.8)',
    'Charts (GUICY_PLOT)': 'Charts (new in 1.0)',
    'Scale and accessibility': 'Accessibility basics (new in 0.9)',
    'Fonts, theme, styles, stats, errors': 'Styles (new in 0.8)', 'Widgets': 'Sizes for a few widgets (new in 0.9)',
}
PICTURE = {
    'Window and frame': ('docs/img/windows.png', 'An inner window and a modal dialog'),
    'Layout': ('docs/img/layout.png', 'Docks and a toolbar folded into its menu'),
    'Widgets': ('docs/img/inputs.png', 'Every button, slider and edit box'),
    'Text fields': ('tests/golden/v1_edit.png', 'An edit box with a selection'),
    'Containers': ('docs/img/containers.png', 'Containers: tabbed and stacked'),
    'Docks, item rows, N-way splits': ('docs/img/slots.png', 'Item rows with gaps'),
    'Lists and tables': ('docs/img/table.png', 'A table'),
    'Popups and menus': ('docs/img/menus.png', 'The menu bar with File and its Recent submenu open'),
    'Pickers': ('tests/golden/v1_combo_open.png', 'A combo list open'),
    'Tiling': ('docs/img/drop-zones.png', 'A title drag held over a drop zone'),
    'Images and the canvas': ('docs/img/shapes.png', 'Polygons and ellipses'),
    'Pixel icons': ('docs/img/gyicons.png', 'gyicons, the pixel icon editor'),
    'Charts (GUICY_PLOT)': ('tests/golden/p5_hover.png', 'A chart with two y axes, the legend and the hover readout'),
    'Scale and accessibility': ('docs/img/widgets-125.png', 'The same widgets at 125 %'),
    'Fonts, theme, styles, stats, errors': ('tests/golden/light_table.png', 'The light mode'),
}
OLD_API = os.path.join(ROOT, 'tools', 'cheatsheet_api_0.8.txt')


def slug(heading):
    """GitHub's anchor for a README heading."""
    s = re.sub(r'[^\w\- ]', '', heading.strip().lower().replace('`', ''))
    return s.replace(' ', '-')


def readme_sections():
    """[(heading, anchor, text)] of README.md, in order."""
    out, cur, txt, seen = [], None, [], {}
    for l in open(os.path.join(ROOT, 'README.md'), encoding='utf-8').read().split('\n') + ['## end']:
        m = re.match(r'#{2,4} (.*)', l)
        if m:
            if cur:
                a = slug(cur)
                n = seen.get(a, 0)
                seen[a] = n + 1
                out.append((cur, a + ('-%d' % n if n else ''), '\n'.join(txt)))
            cur, txt = m.group(1).strip(), []
        else:
            txt.append(l)
    return out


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
    cond, box, out, i, above, intro = [], None, [], 0, (-1, ''), {}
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
            blk = ''                           # the section's own text (after its title line) notes the run under it
            while '*/' not in l:
                i += 1
                l = lines[i]
                blk += ' ' + l.strip()
            blk = clean(blk.split('*/')[0])
            if b and blk:
                intro.setdefault(b, []).append(blk)   # shown at the top of the box
                above = (i + 1, 'See the note at the top of this box.', '')
            i += 1
            continue
        s = l.strip()
        if s.startswith('/*'):                 # a comment block of its own: the note of the run of functions under it
            blk = s
            while '*/' not in blk:
                i += 1
                blk += ' ' + lines[i].strip()
            above = (i + 1, blk[2:].split('*/')[0])
            i += 1
            continue
        if above[0] == i and re.match(r'(enum|typedef)\b.*;', s):   # a one-line enum between a block and its run
            above = (i + 1, above[1])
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
            more = ''
            if above[0] == start:
                first = len(above) == 2
                nm = re.search(r'(gy_\w+)\s*\(', l).group(1)
                if not comment.strip() and above[1].strip():
                    comment = above[1] if first or not above[2] else 'See %s (its note covers this one too).' % above[2]
                elif first and clean(above[1]) and clean(above[1]) != clean(comment):
                    more = above[1]            # the block shows once, folded, under the run's first function
                above = (i + 1, above[1], above[2] if not first else nm)   # the run goes on
            code = re.sub(r'\s*GY__PRINTF\([^)]*\)', '', code)
            code = re.sub(r'\s+', ' ', code).strip()
            mm = re.match(r'(.*?)\b(gy_\w+)\s*\((.*)\)$', code)
            if mm:
                tags = [t for t in cond if t in ('FULL', 'OVERLAY', 'GPU', 'NOT FULL', 'NO_OVERLAY')]
                out.append([box, mm.group(1).strip(), mm.group(2), mm.group(3).strip(), clean(comment), tags,
                            clean(more)])
        i += 1
    pair_notes(out)
    return version, out, intro


PAIR = [(r'_end$', '_begin'), (r'_end$', ''), (r'_pop$', '_push'), (r'_pop(_\w+)$', r'_push\1'), (r'_i$', ''),
        (r'_i$', '_f'), (r'_get$', ''), (r'_get$', '_set'), (r'^(gy_\w+)$', r'\1_set'), (r'_close$', '_open'),
        (r'_next$', '_begin'), (r'_n$', ''), (r'_ex$', ''), (r'_(\w+)$', '')]


def pair_notes(fns):
    """A function with no note of its own: "See gy_x." for its pair, when the pair has a note."""
    doc = {f[2]: f[4] for f in fns}
    for f in fns:
        if f[4]:
            continue
        for pat, rep in PAIR:
            if re.search(pat, f[2]):
                other = re.sub(pat, rep, f[2])
                if other != f[2] and doc.get(other):
                    f[4] = 'See %s.' % other
                    break


def public_names(header):
    """Every gy_ function declared in the public part (before GUICY_IMPLEMENTATION), test-only ones left out."""
    text = open(header, encoding='utf-8').read().split('#ifdef GUICY_IMPLEMENTATION')[0]
    text = re.sub(r'#ifdef GUICY_TESTS.*?#endif', '', text, flags=re.S)
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    return set(re.findall(r'^[^#\n]*?\b(gy_[a-z]\w*)\s*\(', text, flags=re.M))


TAG_TEXT = {'FULL': ('full', 'Only with #define GUICY_TILING_FULL'),
            'OVERLAY': ('overlay', 'Left out by #define GUICY_NO_OVERLAY'),
            'GPU': ('gpu', 'Only with #define GUICY_GPU'),
            'NOT FULL': ('not full', 'Only without GUICY_TILING_FULL'),
            'NO_OVERLAY': ('no overlay', 'Only with GUICY_NO_OVERLAY')}

# light and dark: green accent, gold types, blue names, violet tags, amber "new"; no red, no teal
LIGHT = ('--paper: #f5f6f2; --sheet: #ffffff; --ink: #1d2420; --dim: #56615b; --rule: #dde2dc; '
         '--accent: #2f7a3e; --accent-soft: #e6f1e6; --type: #6a5a1c; --name: #17345f; --param: #3d4a43; '
         '--tag: #6b4c8a; --tag-soft: #efe8f5; --new: #7a4d00; --new-soft: #fbefd5;')
DARK = ('color-scheme: dark; --paper: #121714; --sheet: #19201b; --ink: #e3e9e4; --dim: #9aa69f; --rule: #2c3530; '
        '--accent: #7cc98a; --accent-soft: #203427; --type: #d8bd6a; --name: #9cc0f0; --param: #c1cbc4; '
        '--tag: #c6a8e6; --tag-soft: #2c2338; --new: #f0c060; --new-soft: #3a2f16;')

CSS = r"""
/* layout: a reference sheet; the areas are boxes in balanced columns, one signature per line; system fonts only */
:root { %(light)s
  --display: "Segoe UI Variable Display", "Segoe UI", system-ui, sans-serif;
  --body: "Segoe UI Variable Text", "Segoe UI", system-ui, sans-serif;
  --mono: "Cascadia Mono", Consolas, ui-monospace, monospace; }
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) { %(dark)s } }
:root[data-theme="dark"] { %(dark)s }
body { margin: 0; background: var(--paper); color: var(--ink); font-family: var(--body); font-size: 14px; line-height: 1.45; }
.wrap { max-width: 1680px; margin: 0 auto; padding-block: 28px 48px;
  padding-left: max(16px, env(safe-area-inset-left, 0px)); padding-right: max(16px, env(safe-area-inset-right, 0px)); }
header.top { display: flex; flex-wrap: wrap; gap: 20px 40px; align-items: flex-end; justify-content: space-between;
  border-bottom: 2px solid var(--ink); padding-bottom: 16px; margin-bottom: 22px; }
h1 { font-family: var(--display); font-size: 2.1rem; line-height: 1.1; margin: 0; letter-spacing: -0.01em; text-wrap: balance; }
h1 small { font-size: 0.95rem; font-weight: 500; color: var(--dim); letter-spacing: 0.02em; margin-left: 10px; }
.lede { margin: 6px 0 0; color: var(--dim); max-width: 70ch; }
.find { display: flex; flex-direction: column; gap: 4px; min-width: min(340px, 100%%); }
.find label { font-size: 0.72rem; text-transform: uppercase; letter-spacing: 0.08em; color: var(--dim); }
.find input[type=search] { font: 15px var(--mono); padding: 8px 10px; border: 1px solid var(--rule); border-radius: 4px;
  background: var(--sheet); color: var(--ink); }
.find input:focus-visible, button:focus-visible { outline: 2px solid var(--accent); outline-offset: 1px; }
.row { display: flex; flex-wrap: wrap; gap: 6px 14px; align-items: center; font-size: 0.8rem; color: var(--dim); }
.row label { display: inline-flex; gap: 5px; align-items: center; cursor: pointer; }
button.theme { font: 0.8rem var(--body); color: var(--ink); background: var(--sheet); border: 1px solid var(--rule);
  border-radius: 4px; padding: 3px 9px; cursor: pointer; }
.count { font-variant-numeric: tabular-nums; }
nav.areas { display: flex; flex-wrap: wrap; gap: 6px; margin: 0 0 20px; }
nav.areas a { font-size: 0.8rem; color: var(--ink); text-decoration: none; background: var(--sheet);
  border: 1px solid var(--rule); border-radius: 99px; padding: 3px 10px; }
nav.areas a:hover { border-color: var(--accent); }
nav.areas a span { color: var(--dim); font-variant-numeric: tabular-nums; margin-left: 4px; }
.intro { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(100%%, 420px), 1fr)); gap: 18px; margin-bottom: 22px; }
.sheet { columns: 3 460px; column-gap: 18px; }
section.box { break-inside: avoid; background: var(--sheet); border: 1px solid var(--rule); border-radius: 6px;
  margin: 0 0 18px; display: inline-block; width: 100%%; scroll-margin-top: 12px; }
section.box > h2 { font-family: var(--display); font-size: 1rem; margin: 0; padding: 9px 14px;
  border-bottom: 1px solid var(--rule); display: flex; justify-content: space-between; gap: 10px; align-items: baseline; }
section.box > h2 span { font-family: var(--body); font-weight: 400; font-size: 0.75rem; color: var(--dim); font-variant-numeric: tabular-nums; }
section.box > h2::before { content: ""; width: 8px; height: 8px; border-radius: 2px; background: var(--accent); flex: none; align-self: center; }
section.box > h2 b { flex: 1; font-weight: 600; }
section.box > h2 a { font: 400 0.75rem var(--body); color: var(--accent); }
.extra { border-bottom: 1px solid var(--rule); padding: 6px 14px; font-size: 12.5px; color: var(--dim); }
.extra summary { cursor: pointer; color: var(--ink); }
.extra img { display: block; max-width: 100%%; height: auto; margin: 8px 0 4px; border: 1px solid var(--rule); border-radius: 4px; image-rendering: pixelated; }
.extra p { margin: 6px 0; }
ol.fns { list-style: none; margin: 0; padding: 4px 0; }
ol.fns li { padding: 5px 14px; border-top: 1px solid transparent; scroll-margin-top: 12px; }
ol.fns li + li { border-top-color: var(--rule); }
ol.fns li:target { background: var(--accent-soft); }
.sig { font-family: var(--mono); font-size: 12.5px; line-height: 1.5; overflow-wrap: anywhere; color: var(--param); }
.sig .t { color: var(--type); }
.sig a { color: var(--name); font-weight: 700; text-decoration: none; }
.sig a:hover, .sig a:focus-visible { text-decoration: underline; }
.doc { color: var(--dim); font-size: 12.5px; margin-top: 1px; }
.doc a { color: var(--name); }
.doc details { margin-top: 2px; }
.doc summary { cursor: pointer; }
.doc .rm { color: var(--accent); white-space: nowrap; }
.tag { display: inline-block; font: 600 10px/1 var(--body); text-transform: uppercase; letter-spacing: 0.06em;
  color: var(--tag); background: var(--tag-soft); border-radius: 3px; padding: 3px 5px; margin-left: 6px; vertical-align: 1px; }
.tag.new { color: var(--new); background: var(--new-soft); }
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
@media print { header .find, nav.areas, .extra { display: none; } .sheet { columns: 2; } }
""" % {'light': LIGHT, 'dark': DARK}

# the theme is set before the page is drawn (no flash); the button goes system -> light -> dark
THEME_JS = r"""(function () { try { var t = localStorage.getItem('gy-sheet-theme'); if (t) document.documentElement.setAttribute('data-theme', t); } catch (e) {} })();"""

JS = r"""
(function () {
  var q = document.getElementById('find'), n = document.getElementById('count'), nw = document.getElementById('onlynew');
  var items = Array.prototype.slice.call(document.querySelectorAll('ol.fns li'));
  var boxes = Array.prototype.slice.call(document.querySelectorAll('section.box'));
  function run() {
    var w = q.value.trim().toLowerCase().split(/\s+/).filter(Boolean), shown = 0, only = nw.checked;
    items.forEach(function (li) {
      var t = li.getAttribute('data-k'), ok = w.every(function (x) { return t.indexOf(x) >= 0; });
      if (only && !li.hasAttribute('data-new')) ok = false;
      li.hidden = !ok; if (ok) shown++;
    });
    boxes.forEach(function (b) {
      var any = b.querySelector('li:not([hidden])');
      b.hidden = !any;
      var a = document.querySelector('nav.areas a[href="#' + b.id + '"]');
      if (a) a.hidden = !any;
    });
    n.textContent = (w.length || only) ? shown + ' of ' + items.length + ' functions' : items.length + ' functions';
  }
  q.addEventListener('input', run);
  nw.addEventListener('change', run);
  document.addEventListener('keydown', function (e) {
    if (e.key === '/' && document.activeElement !== q) { e.preventDefault(); q.focus(); q.select(); }
    else if (e.key === 'Escape' && document.activeElement === q) { q.value = ''; run(); }
  });
  var tb = document.getElementById('theme'), root = document.documentElement, names = ['', 'light', 'dark'];
  function label() { var t = root.getAttribute('data-theme') || ''; tb.textContent = 'Look: ' + (t || 'system'); }
  tb.addEventListener('click', function () {
    var t = names[(names.indexOf(root.getAttribute('data-theme') || '') + 1) % 3];
    if (t) root.setAttribute('data-theme', t); else root.removeAttribute('data-theme');
    try { if (t) localStorage.setItem('gy-sheet-theme', t); else localStorage.removeItem('gy-sheet-theme'); } catch (e) {}
    label();
  });
  label();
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

README = '../README.md'   # the sheet lives in docs/; the links work in a checkout and on GitHub


def sig_html(ret, name, params):
    p = html.escape(params)
    p = re.sub(r'\b(const|int|float|double|char|void|unsigned|uint32_t|uint64_t|size_t|gy_\w+)\b',
               r'<span class="t">\1</span>', p)
    return '<span class="t">%s</span> <a href="#%s">%s</a>(%s)' % (html.escape(ret), name, name, p)


def doc_html(text, names):
    """The note, escaped, with every gy_ name that is on the sheet made a link to it."""
    return re.sub(r'\b(gy_\w+)\b', lambda m: '<a href="#%s">%s</a>' % (m.group(1), m.group(1))
                  if m.group(1) in names else m.group(1), html.escape(text))


def picture(path):
    """A PNG as a data: URL (the page stays one file), or None when it is not there."""
    full = os.path.join(ROOT, path)
    if not os.path.exists(full):
        return None
    return 'data:image/png;base64,' + base64.b64encode(open(full, 'rb').read()).decode('ascii')


def box_id(b):
    return 'area-' + slug(b).replace('--', '-')


def build(version, fns, intro, fragment):
    order = [b for b, _ in BOX]
    by = {b: [f for f in fns if f[0] == b] for b in order}
    names = {f[2] for f in fns}
    old = old_api()
    secs = readme_sections()
    heads = {h: a for h, a, _ in secs}
    boxes, nav = [], []
    for b in order:
        if not by[b]:
            continue
        lis = []
        for _, ret, name, params, doc, tags, more in by[b]:
            new = old is not None and name not in old
            tg = ''.join('<span class="tag" title="%s">%s</span>' % (TAG_TEXT[t][1], TAG_TEXT[t][0]) for t in tags)
            if new:
                tg += '<span class="tag new" title="Not in 0.8.2">new in 0.9</span>'
            # the README section that names this function first (most sections name each one once, where they explain it)
            rm = next(((h, a) for h, a, t in secs if h != 'What is in it'   # that list names nearly all: the box links it
                       and re.search(r'\b%s\b' % re.escape(name), t)), None)
            note = doc_html(doc, names) if doc else ''
            if rm:
                note += ' <a class="rm" href="%s#%s" title="README: %s">README</a>' % (README, rm[1], html.escape(rm[0]))
            if more:
                note += '<details><summary>More</summary>%s</details>' % doc_html(more, names)
            key = (name + ' ' + params + ' ' + doc + ' ' + more + ' ' + b + (' new' if new else '')).lower()
            lis.append('<li id="%s" data-k="%s"%s><div class="sig">%s%s</div>%s</li>' % (
                name, html.escape(key, quote=True), ' data-new' if new else '', sig_html(ret, name, params), tg,
                '<div class="doc">%s</div>' % note if note else ''))
        link = ''
        h = README_OF.get(b, 'What is in it')
        if h and h in heads:
            link = '<a href="%s#%s">README</a>' % (README, heads[h])
        extra = ''
        if b in intro:
            extra += ''.join('<p>%s</p>' % doc_html(t, names) for t in intro[b])
        if b in PICTURE:
            src = picture(PICTURE[b][0])
            if src:
                extra += '<details><summary>Picture: %s</summary><img loading="lazy" alt="%s" src="%s"></details>' % (
                    html.escape(PICTURE[b][1]), html.escape(PICTURE[b][1], quote=True), src)
        bid = box_id(b)
        boxes.append('<section class="box" id="%s"><h2><b>%s</b>%s<span>%d</span></h2>%s<ol class="fns">%s</ol></section>' % (
            bid, html.escape(b), link, len(by[b]), '<div class="extra">%s</div>' % extra if extra else '', '\n'.join(lis)))
        nav.append('<a href="#%s">%s<span>%d</span></a>' % (bid, html.escape(b), len(by[b])))
    opts = ''.join('<dt>%s</dt><dd>%s</dd>' % (k, html.escape(v)) for k, v in OPTS)
    n_new = sum(1 for f in fns if old is not None and f[2] not in old)
    body = """<div class="wrap">
<header class="top">
  <div>
    <h1>GUICy cheat sheet<small>v%(v)s</small></h1>
    <p class="lede">Every public function in <code>guicy.h</code>, an immediate-mode GUI library for Windows in one C header.
    Each line is the function as declared, with the header's own note under it; README links go to the part of the
    <a href="%(readme)s">README</a> that explains it. %(nnew)d functions are new in 0.9
    (<a href="../CHANGELOG.md">CHANGELOG</a>, <a href="../UPGRADING.md">UPGRADING</a>).
    Docs, a page per area: <a href="index.md">all pages</a>, <a href="getting-started.md">getting started</a>,
    <a href="widgets.md">widgets</a>, <a href="layout.md">layout</a>, <a href="motion.md">motion</a>,
    <a href="looks.md">looks</a>, <a href="files.md">files</a>, <a href="tools.md">tools</a>,
    <a href="testing.md">testing</a>, <a href="rust.md">Rust</a>.</p>
  </div>
  <div class="find">
    <label for="find">Find a function (press /)</label>
    <input id="find" type="search" placeholder="button, tiles, color ..." autocomplete="off" spellcheck="false">
    <div class="row"><span class="count" id="count"></span>
      <label><input type="checkbox" id="onlynew"> only new in 0.9</label>
      <button type="button" class="theme" id="theme">Look: system</button></div>
  </div>
</header>
<nav class="areas" aria-label="Areas">%(nav)s</nav>
<div class="intro">
  <div class="code"><h2>A whole program</h2><pre>%(hello)s</pre></div>
  <div class="opts"><h2>Build switches (#define before the include)</h2><dl>%(opts)s</dl></div>
</div>
<div class="sheet">
%(boxes)s
</div>
<footer>Made from guicy.h %(v)s by tools/cheatsheet.py; it works offline and loads nothing from the network. Coordinates and sizes are in DIPs (1/96 inch at 100 %%); colours are gy_color (0xAARRGGBB). The pixel icons built in with GUICY_RAYGUI_ICONS are raygui's, by Ramon Santamaria (raysan5), github.com/raysan5/raygui, under the zlib/libpng licence (LICENSE-raygui-icons.txt), for testing until GUICy has its own set.</footer>
</div>""" % {'v': version, 'hello': HELLO, 'opts': opts, 'boxes': '\n'.join(boxes), 'nav': ''.join(nav),
             'readme': README, 'nnew': n_new}
    head = ('<title>GUICy cheat sheet</title>\n<meta name="claude:viewport-fit-sides" content="cover">\n'
            '<script>%s</script>\n<style>%s</style>\n' % (THEME_JS, CSS))
    if fragment:
        return head + body + '\n<script>%s</script>\n' % JS
    return ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
            '<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">\n'
            + head + '</head>\n<body>\n' + body + '\n<script>%s</script>\n</body>\n</html>\n' % JS)


def old_api():
    if not os.path.exists(OLD_API):
        return None
    return {l.strip() for l in open(OLD_API, encoding='utf-8') if l.strip() and not l.startswith('#')}


def check(version, fns, page):
    """The gate: every public function is on the sheet with a note, and the sheet on disk is up to date."""
    bad = []
    on = {f[2] for f in fns}
    for n in sorted(public_names(os.path.join(ROOT, 'guicy.h')) - on):
        bad.append('%s: public but not on the sheet (its header section has no box in BOX)' % n)
    for f in fns:
        if not f[4]:
            bad.append('%s: no note (give it a comment in guicy.h)' % f[2])
    names = [f[2] for f in fns]
    for n in sorted({n for n in names if names.count(n) > 1 and
                     len({tuple(f[5]) for f in fns if f[2] == n}) < names.count(n)}):
        bad.append('%s: declared twice under the same switches' % n)
    if re.search(r'''(?:src|href)\s*=\s*["']?(?:https?:)?//''', page.split('<footer>')[0]
                 .replace('href="https://github.com', '')):
        bad.append('the page loads something from the network')
    sheet = os.path.join(ROOT, 'docs', 'cheatsheet.html')
    if not os.path.exists(sheet) or open(sheet, encoding='utf-8').read().replace('\r\n', '\n') != page:   # any line ends
        bad.append('docs/cheatsheet.html is out of date: run python -I tools/cheatsheet.py')
    for b in bad:
        print('FAIL cheatsheet: ' + b)
    if not bad:
        print('PASS cheatsheet: %d public functions, each on the sheet with a note; docs/cheatsheet.html is up to date'
              % len(on))
    return not bad


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    out = args[0] if args else os.path.join(ROOT, 'docs', 'cheatsheet.html')
    version, fns, intro = parse(os.path.join(ROOT, 'guicy.h'))
    page = build(version, fns, intro, '--fragment' in sys.argv)
    if '--check' in sys.argv:
        sys.exit(0 if check(version, fns, page) else 1)
    open(out, 'w', encoding='utf-8', newline='\n').write(page)
    missing = [f[2] for f in fns if not f[4]]
    print('cheatsheet: %d functions in %d boxes -> %s%s' % (len(fns), len({f[0] for f in fns}), out,
                                                          ('; no note: ' + ', '.join(missing)) if missing else ''))


if __name__ == '__main__':
    main()
