"""r1gen.py - the Rust bindings' generator and completeness check (plans/r1.md 5). Python standard library only.

    python -I tools/r1gen.py              write bindings/rust/src/sys.rs (with guicy.h's comments as docs), src/pix.rs,
                                          tests/abi.rs, tests/abi_table.c, tests/sigcheck.c
    python -I tools/r1gen.py --check      fresh = committed (line ends normalised), sigcheck.c compiled per switch set,
                                          the CRT rule on the public API, every sys::gy_* wrapped or in UNWRAPPED.txt
    python -I tools/r1gen.py --selftest   the parser against every C spelling in today's header
    python -I tools/r1gen.py --nm OBJ|DIR...  the CRT gate on built objects (a folder: every guicy_impl.o under it):
                                          only Win32 imports of gdi32 / user32 / kernel32 and mem* / ___chkstk_ms
    python -I tools/r1gen.py --lock FILE  Cargo.lock lists the guicy package and nothing else (no crates.io crate)
    python -I tools/r1gen.py --doccheck   no Rust example in the crate's sources or READMEs that opens a window runs

It reads guicy.h's public part through clang's preprocessor (clang -E -P, and -dM for the macros), once per switch
set, so it needs only a clang (LLVM) (env LLVM_HOME + SYSROOT from its env.cmd, or GUICY_LLVM_ENV, or
<repo>/../tools/llvm/env.cmd). Anything it can't parse is an error naming the statement, never a skip.
"""
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CRATE = os.path.join(ROOT, 'bindings', 'rust')
OUTS = {'sys': os.path.join(CRATE, 'src', 'sys.rs'), 'abi': os.path.join(CRATE, 'tests', 'abi.rs'),
        'table': os.path.join(CRATE, 'tests', 'abi_table.c'), 'sig': os.path.join(CRATE, 'tests', 'sigcheck.c'),
        'pix': os.path.join(CRATE, 'src', 'pix.rs')}
PIX_NOT_ICONS = {'GY_PIX_FIRST', 'GY_PIX_END', 'GY_PIX_COUNT'}   # range markers; GY_PIX_SRC_* are sources, not icons
UNWRAPPED = os.path.join(CRATE, 'UNWRAPPED.txt')
NO_WINDOW = 0x08000000
MARK = 'int r1__mark__;'

# the four cells the cfg patterns are made of (full, noovl); gpu is asserted to change nothing
CELLS = {'default': [], 'full': ['-DGUICY_TILING_FULL'], 'noovl': ['-DGUICY_NO_OVERLAY'],
         'full_noovl': ['-DGUICY_TILING_FULL', '-DGUICY_NO_OVERLAY']}
GPU_SETS = {'gpu': (['-DGUICY_GPU'], 'default'), 'gpu_full': (['-DGUICY_GPU', '-DGUICY_TILING_FULL'], 'full')}
SIG_SETS = dict(CELLS, gpu=['-DGUICY_GPU'], gpu_full=['-DGUICY_GPU', '-DGUICY_TILING_FULL'])
# a set of cells -> (Rust cfg, C #if); any other pattern is an error (a new switch needs a deliberate rule)
PATTERNS = {
    frozenset(CELLS): (None, None),
    frozenset(['full', 'full_noovl']): ('feature = "tiling_full"', 'defined(GUICY_TILING_FULL)'),
    frozenset(['default', 'full']): ('not(feature = "no_overlay")', '!defined(GUICY_NO_OVERLAY)'),
    frozenset(['default', 'noovl']): ('not(feature = "tiling_full")', '!defined(GUICY_TILING_FULL)'),
    frozenset(['full']): ('all(feature = "tiling_full", not(feature = "no_overlay"))', 'defined(GUICY_TILING_FULL) && !defined(GUICY_NO_OVERLAY)'),
    frozenset(['full_noovl']): ('all(feature = "tiling_full", feature = "no_overlay")', 'defined(GUICY_TILING_FULL) && defined(GUICY_NO_OVERLAY)'),
}
FEATURE_MACROS = {'GUICY_H', 'GUICY_TILING_FULL', 'GUICY_NO_OVERLAY', 'GUICY_GPU', 'GUICY_NO_GPU', 'GUICY_NO_ASM',
                  'GUICY_USE_CRT', 'GUICY_NO_CRT', 'GUICY_TESTS', 'GUICY_IMPLEMENTATION'}
# function-like macros, written by hand in src/sys_hand.rs (an unknown one is an error)
FN_MACROS = {'GY_RGB', 'GY_KEYCODE', 'GY_ITEM_ALL', 'GY_ITEM', 'GY_ITEM_MM', 'GY_ITEM_FOLD', 'GY_PROP_BORDER', 'GY_PROP_BASE', 'GY_PROP_TEXT'}
ALIASES = {'gy_draw_box': 'gy_canvas_box', 'gy_draw_text': 'gy_canvas_text'}   # old names: pub use
LEFT_OUT = {'gy_test_text', 'gy_test_texts', 'gy_test_text_bg', 'gy__test_key_used'}   # GUICY_TESTS only

BASE = {'int': 'c_int', 'signed int': 'c_int', 'unsigned': 'c_uint', 'unsigned int': 'c_uint', 'float': 'f32',
        'void': '()', 'uint32_t': 'u32', 'gy_color': 'u32', 'uintptr_t': 'usize', 'intptr_t': 'isize', 'char': 'c_char',
        'unsigned char': 'u8', 'unsigned long long': 'u64', 'uint16_t': 'u16'}
# the reverse map, written separately (sigcheck.c builds the C type back from the Rust one)
REV = {'c_int': 'int', 'c_uint': 'unsigned', 'f32': 'float', 'u32': 'uint32_t', 'usize': 'uintptr_t', 'isize': 'intptr_t',
       'c_char': 'char', 'u8': 'unsigned char', 'u16': 'uint16_t', 'u64': 'unsigned long long', 'c_void': 'void', '()': 'void'}
# CRT things that must never cross the boundary (Master Control's CRT rule): any of these words in the public API fails
CRT_WORDS = {'FILE', 'fpos_t', 'va_list', '__builtin_va_list', '__gnuc_va_list', 'locale_t', '_locale_t', 'errno',
             'errno_t', 'time_t', 'clock_t', 'jmp_buf', 'div_t', 'ldiv_t', 'mbstate_t', 'wint_t', 'wchar_t', 'size_t',
             'ptrdiff_t', 'malloc', 'calloc', 'realloc', 'free', 'fopen', 'fclose', 'setlocale', 'localeconv'}
NM_OK = {'memcpy', 'memmove', 'memset', 'memcmp', '___chkstk_ms'}   # stateless; memcmp with use_crt. No strlen: nocrt (gy__tnum_out) removed clang's one, and build.cmd nocrt gates it
NM_OK_DLL = {'gdi32', 'user32', 'kernel32'}
RUST_KW = {'as', 'break', 'const', 'continue', 'crate', 'else', 'enum', 'extern', 'false', 'fn', 'for', 'if', 'impl', 'in',
           'let', 'loop', 'match', 'mod', 'move', 'mut', 'pub', 'ref', 'return', 'self', 'Self', 'static', 'struct', 'super',
           'trait', 'true', 'type', 'unsafe', 'use', 'where', 'while', 'async', 'await', 'dyn', 'abstract', 'become', 'box',
           'do', 'final', 'macro', 'override', 'priv', 'typeof', 'unsized', 'virtual', 'yield', 'try', 'gen'}


class GenError(Exception):
    pass


# --- the toolchain ------------------------------------------------------------------------------------------
def toolchain():
    llvm, sysroot = os.environ.get('LLVM_HOME'), os.environ.get('SYSROOT')
    if not (llvm and sysroot):
        env = os.environ.get('GUICY_LLVM_ENV') or os.path.join(os.path.dirname(ROOT), 'tools', 'llvm', 'env.cmd')
        if not os.path.exists(env):
            raise GenError('r1gen: no clang. Call your LLVM env.cmd first, or set GUICY_LLVM_ENV')
        llvm = os.path.dirname(os.path.abspath(env))
        sysroot = os.path.join(os.path.dirname(llvm), 'gcc', 'mingw64')
    vers = sorted((d for d in os.listdir(llvm) if os.path.exists(os.path.join(llvm, d, 'bin', 'clang.exe'))),
                  key=lambda v: [int(x) if x.isdigit() else 0 for x in v.split('.')])
    if not vers:
        raise GenError('r1gen: no clang.exe under %s\\<version>\\bin' % llvm)
    b = os.path.join(llvm, vers[-1], 'bin')
    return os.path.join(b, 'clang.exe'), os.path.join(b, 'llvm-nm.exe'), sysroot.replace('\\', '/')


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, creationflags=NO_WINDOW, **kw)


def tmpdir():
    d = os.path.join(ROOT, 'work', 'tmp', 'r1gen')
    os.makedirs(d, exist_ok=True)
    return d


def preprocess(tc, flags, dm):
    clang, _, sysroot = tc
    src = os.path.join(tmpdir(), 'r1gen_in.c')
    with open(src, 'w') as f:
        f.write('#include <stddef.h>\n#include <stdint.h>\n%s\n#include "%s"\n' % (MARK, os.path.join(ROOT, 'guicy.h').replace('\\', '/')))
    p = run([clang, '--target=x86_64-w64-windows-gnu', '--sysroot=' + sysroot, '-E', '-P'] + (['-dM'] if dm else []) + flags + [src])
    if p.returncode:
        raise GenError('r1gen: clang -E failed:\n' + p.stderr)
    return p.stdout


# --- the parser ---------------------------------------------------------------------------------------------
def split_top(s, sep):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch in '({[':
            depth += 1
        elif ch in ')}]':
            depth -= 1
        if ch == sep and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return out


def rtype(t, where):
    """a C type spelling (no name) -> the Rust type; an unknown base is an error"""
    t = ' '.join(t.replace('*', ' * ').split())
    segs, cur = [], []
    for tok in t.split(' '):
        if tok == '*':
            segs.append(cur)
            cur = []
        else:
            cur.append(tok)
    if segs and cur and any(x != 'const' for x in cur):
        raise GenError('%s: a type with words after its last *: %r' % (where, t))
    base_toks = segs[0] if segs else cur
    base = ' '.join(x for x in base_toks if x not in ('const', 'struct'))
    if base in BASE:
        r = BASE[base]
    elif re.fullmatch(r'gy_[a-z0-9_]+', base):
        r = base
    else:
        raise GenError('%s: unknown type %r (add it to the type map on purpose)' % (where, base))
    if not segs:
        return r
    if r == '()':
        r = 'c_void'
    out = r
    for i, seg in enumerate(segs):
        c = ('const' in base_toks) if i == 0 else ('const' in seg)
        out = ('*const ' if c else '*mut ') + out
    return out


def parse_decl(p, where):
    """one parameter or field: (name or None, Rust type)"""
    p = p.strip()
    m = re.match(r'^(.*?)\(\s*\*\s*(\w*)\s*\)\s*\((.*)\)$', p)
    if m:                                  # a function pointer
        ret, name, args = m.group(1), m.group(2), m.group(3)
        a = [] if args.strip() in ('', 'void') else [parse_decl(x, where)[1] for x in split_top(args, ',')]
        if '...' in a:
            raise GenError('%s: a variadic function pointer' % where)
        r = rtype(ret, where)
        return name or None, 'Option<unsafe extern "C" fn(%s)%s>' % (', '.join(a), '' if r == '()' else ' -> ' + r)
    if p == '...':
        return None, '...'
    if p.endswith('*'):                    # an unnamed pointer parameter ("const char *")
        return None, rtype(p, where)
    m = re.match(r'^(.*?)\b([A-Za-z_]\w*)\s*(\[\s*(\d+)\s*\])?$', p)
    if not m:
        raise GenError('%s: can\'t read %r' % (where, p))
    t, name, arr = m.group(1), m.group(2), m.group(4)
    words = t.replace('*', ' ').split()
    if not words or all(w == 'const' for w in words) or name in ('int', 'float', 'char', 'void', 'unsigned') and not t.strip().endswith('*'):
        # an unnamed parameter: the whole thing is the type ("int", "unsigned", "const char *")
        if arr:
            raise GenError('%s: an unnamed array %r' % (where, p))
        return None, rtype(p, where)
    if t.strip() in ('unsigned', 'signed', 'long', 'unsigned long', 'short') and name in ('int', 'long', 'char', 'short'):
        return None, rtype(p, where)
    if arr:
        return name, '[%s; %s]' % (rtype(t, where), arr)
    return name, rtype(t, where)


def eval_int(expr, known, where):
    """an integer constant expression of the header: numbers (hex, u suffix), names already known, ( ) - ~ << >> | & + *"""
    unsigned = bool(re.search(r'\b(0[xX][0-9A-Fa-f]+|\d+)[uU]\b', expr))
    e = re.sub(r'\b(0[xX][0-9A-Fa-f]+|\d+)[uU]?[lL]*\b', r'\1', expr)
    def name(mm):
        n = mm.group(0)
        if n not in known:
            raise GenError('%s: %r uses %s, not known yet' % (where, expr, n))
        nonlocal unsigned
        unsigned = unsigned or known[n][1]
        return '(%d)' % known[n][0]
    e = re.sub(r'\b[A-Za-z_]\w*\b', name, e)
    if not re.fullmatch(r'[0-9xXa-fA-F()\s|&+\-~*<>]*', e):
        raise GenError('%s: can\'t evaluate %r' % (where, expr))
    v = int(eval(e, {'__builtins__': {}}))
    if unsigned:
        v &= 0xFFFFFFFF
    return v, unsigned


def parse(text, macro_text, where='header'):
    """the public part -> (consts {name: (value, unsigned)}, structs {name: [(field, type)]}, fns {name: (ret, [(n, t)], var)},
       aliases {old: new}); every statement is read or an error"""
    if MARK not in text:
        raise GenError('r1gen: the marker is missing from clang\'s output')
    body = text.split(MARK, 1)[1]
    body = re.sub(r'extern "C" \{', '', body)
    flat = ' '.join(body.split())
    consts, structs, fns, order = {}, {}, {}, []
    for st in split_top(flat, ';'):
        st = st.strip()
        if not st or st == '}':
            continue
        st = re.sub(r'^\}\s*', '', st)
        w = '%s: "%s"' % (where, st[:90])
        if st.startswith('enum'):
            if '{' not in st or not st.endswith('}'):
                raise GenError(w + ': an enum not read')
            v = -1
            for item in split_top(st[st.index('{') + 1:st.rindex('}')], ','):
                item = item.strip()
                if not item:
                    continue
                if '=' in item:
                    n, e = [x.strip() for x in item.split('=', 1)]
                    v = eval_int(e, consts, w)[0]
                else:
                    n = item
                    v += 1
                if not re.fullmatch(r'GY_\w+', n):
                    raise GenError(w + ': enum name %r' % n)
                consts[n] = (v, False)         # an enum constant has type int, whatever its spelling
                order.append(('const', n))
        elif st.startswith('typedef struct'):
            m = re.match(r'^typedef struct (\w+) \{(.*)\} (\w+)$', st)
            if not m or m.group(1) != m.group(3):
                raise GenError(w + ': a typedef struct not read')
            fields = []
            for fd in split_top(m.group(2), ';'):
                fd = fd.strip()
                if not fd:
                    continue
                parts = split_top(fd, ',')
                first = parts[0].strip()
                mm = re.match(r'^(.*?)([*\s]*)([A-Za-z_]\w*\s*(\[\s*\d+\s*\])?)$', first)
                if not mm or not mm.group(1).strip():
                    raise GenError(w + ': field %r' % fd)
                base = mm.group(1)
                decls = [mm.group(2) + mm.group(3)] + [x.strip() for x in parts[1:]]
                for d in decls:
                    n, t = parse_decl(base + ' ' + d, w)
                    if not n:
                        raise GenError(w + ': an unnamed field in %r' % fd)
                    fields.append((n, t))
            structs[m.group(1)] = fields
            order.append(('struct', m.group(1)))
        elif st.startswith('typedef'):
            if st != 'typedef uint32_t gy_color':
                raise GenError(w + ': a typedef the generator does not know')
        else:
            m = re.match(r'^(.*?)\b(gy_\w+)\s*\((.*)\)$', st)
            if not m:
                raise GenError(w + ': not a prototype, enum or struct')
            ret, name, args = m.groups()
            if name in LEFT_OUT:
                continue
            ps = [] if args.strip() == 'void' else split_top(args, ',')
            if not ps and args.strip() != 'void':
                raise GenError(w + ': () without void')
            var, out = False, []
            for i, p in enumerate(ps):
                n, t = parse_decl(p, w)
                if t == '...':
                    if i != len(ps) - 1:
                        raise GenError(w + ': ... not last')
                    var = True
                    continue
                n = n or 'a%d' % i
                if n in RUST_KW:
                    n += '_'
                out.append((n, t))
            fns[name] = (rtype(ret, w), out, var)
            order.append(('fn', name))
    aliases, pending = {}, {}
    for line in macro_text.splitlines():
        m = re.match(r'^#define (\w+)(\([^)]*\))? ?(.*)$', line)
        if not m:
            continue
        n, fnargs, v = m.group(1), m.group(2), m.group(3).strip()
        if n in FEATURE_MACROS or n.startswith('GY__'):
            continue
        if n in ALIASES:
            if v != ALIASES[n]:
                raise GenError('%s: #define %s %s: the alias changed' % (where, n, v))
            aliases[n] = v
            continue
        if not (n.startswith('GY_') or n == 'GUICY_VERSION' or n.startswith('gy_')):
            continue
        if fnargs is not None:
            if n not in FN_MACROS:
                raise GenError('%s: a function-like macro %s the generator does not know (write it in src/sys_hand.rs and add it to FN_MACROS)' % (where, n))
            continue
        if n.startswith('gy_'):
            raise GenError('%s: #define %s %s: a lowercase macro the generator does not know' % (where, n, v))
        if n == 'GUICY_VERSION':
            if not re.fullmatch(r'"[0-9.]+[a-z0-9.-]*"', v):
                raise GenError('%s: GUICY_VERSION %r' % (where, v))
            consts[n] = (v, 'str')
            continue
        pending[n] = v
    while pending:                         # -dM lists macros by name: evaluate those whose names are known, again
        done = 0
        for n, v in list(pending.items()):
            names = set(re.findall(r'\b[A-Za-z_]\w*\b', re.sub(r'\b(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\b', '', v)))
            if names & set(pending):
                continue
            consts[n] = eval_int(v, {k: x for k, x in consts.items() if x[1] != 'str'}, '%s: #define %s' % (where, n))
            del pending[n]
            done += 1
        if not done:
            raise GenError('%s: #define %s: can\'t evaluate (a loop or an unknown name)' % (where, ', '.join(sorted(pending))))
    seen = {x for _, x in order}
    for n in sorted((k for k in consts if k not in seen), key=header_pos):
        order.append(('const', n))
    return consts, structs, fns, aliases, order


_HPOS = {}
def header_pos(name):
    """where a macro is first defined in guicy.h (the -dM list is alphabetical): the output keeps the header's order"""
    if not _HPOS:
        with open(os.path.join(ROOT, 'guicy.h'), encoding='utf-8') as f:
            for i, line in enumerate(f):
                m = re.match(r'\s*#\s*define\s+(\w+)', line)
                if m and m.group(1) not in _HPOS:
                    _HPOS[m.group(1)] = i
    return _HPOS.get(name, 1 << 30)


# --- the docs: guicy.h's own comments, as bindgen carries them ----------------------------------------------
def comment_text(c):
    """a C comment's words on one line: no /* */, no ---- rules, whitespace collapsed"""
    c = re.sub(r'^/\*+|\*+/$', '', c.strip())
    c = re.sub(r'-{3,}', ' ', c)
    return ' '.join(c.split())


def scan_docs(text):
    """{gy_name: [comment, ...]} from header text: the comment that starts after a prototype's ';' on its line, and
       the block comment that stands right above a run of prototypes (a group note: a blank line, a # line or any
       other statement ends it)"""
    docs, i, n = {}, 0, len(text)
    group, pend, depth, stmt = None, [], 0, ''         # pend: this line's prototypes, waiting for a trailing comment
    line_code = line_cmt = False
    while i < n:
        if text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            c = comment_text(text[i:j])
            if pend:
                docs.setdefault(pend[-1], []).insert(0, c)
                pend = []
            elif not line_code and depth == 0 and c:
                group = c
            line_cmt = True
            i = j
            continue
        if text.startswith('//', i):
            j = text.find('\n', i)
            i = n if j < 0 else j
            continue
        ch = text[i]
        i += 1
        if ch == '\n':
            if not line_code and not line_cmt:
                group = None                            # a blank line ends a group note
            pend, line_code, line_cmt = [], False, False
            stmt += ' '
            continue
        if ch == '#' and not line_code and not stmt.strip():
            j = text.find('\n', i)
            i = n if j < 0 else j
            group, stmt = None, ''
            continue
        if not ch.isspace():
            line_code = True
        stmt += ch
        if ch == '{':
            if ' '.join(stmt.split()) == 'extern "C" {':
                stmt = ''
            else:
                depth += 1
        elif ch == '}':
            depth = max(0, depth - 1)
            if depth == 0 and not stmt.strip().startswith(('enum', 'typedef', 'struct')):
                stmt = ''                               # the end of extern "C"
        elif ch == ';' and depth == 0:
            st = ' '.join(stmt.split())
            m = re.match(r'^[\w\s\*]*?\b(gy_\w+)\s*\(', st)
            if m and not st.startswith(('typedef', 'enum', 'struct')):
                if group:
                    docs.setdefault(m.group(1), []).append(group)
                pend.append(m.group(1))
            else:
                group = None
            stmt = ''
    return docs

_DOCS = {}
def header_docs():
    if not _DOCS:
        with open(os.path.join(ROOT, 'guicy.h'), encoding='utf-8') as f:
            pub = f.read().split('#ifdef GUICY_IMPLEMENTATION', 1)[0]
        _DOCS.update(scan_docs(pub))
    return _DOCS


def md_escape(s):
    """plain header text as rustdoc Markdown that shows exactly that text; GUICy's own names (gy_*, GY_*) as code"""
    out = []
    for k, part in enumerate(re.split(r'\b((?:gy|GY|GUICY)_\w+(?:\(\))?\*?)', s)):
        out.append('`%s`' % part if k % 2 else re.sub(r'([\\`*\[\]<>~])', r'\\\1', part))
    return ''.join(out)


def doc_lines(parts, indent, width=116):
    """/// lines: the trailing comment first, then the group note as its own paragraph"""
    out = []
    for k, p in enumerate(parts):
        if k:
            out.append(indent + '///')
        words, cur = md_escape(p).split(' '), ''
        lines = []
        for w in words:
            if cur and len(cur) + 1 + len(w) > width - len(indent) - 4:
                lines.append(cur)
                cur = w
            else:
                cur = (cur + ' ' + w) if cur else w
        if cur:
            lines.append(cur)
        for ln in lines:
            ln = re.sub(r'^([-+#=])', r'\\\1', ln)              # no list, heading or rule at a line start
            ln = re.sub(r'^(\d+)([.)])', r'\1\\\2', ln)
            out.append(indent + '/// ' + ln)
    return out


# --- all sets -----------------------------------------------------------------------------------------------
def fnv64(s):
    x = 1469598103934665603
    for b in s.encode('utf-8'):
        x = ((x ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return x


def read_all(tc):
    per, hashes, version = {}, {}, None
    for k, fl in CELLS.items():
        text = preprocess(tc, fl, False)
        per[k] = parse(text, preprocess(tc, fl, True), k)
        hashes[k] = fnv64(' '.join(text.split(MARK, 1)[1].split()))
        version = per[k][0]['GUICY_VERSION'][0]
    for k, (fl, same) in GPU_SETS.items():
        g = parse(preprocess(tc, fl, False), preprocess(tc, fl, True), k)
        if g[:4] != per[same][:4]:
            raise GenError('r1gen: GUICY_GPU changes the public API (%s != %s): the generator needs a cfg(feature = "gpu") rule now' % (k, same))
    return per, hashes, version


def merged(per, idx):
    """[(name, definition, cfg pair)] in header order; one entry per distinct definition"""
    names = []
    for k in CELLS:
        for kind, n in per[k][4]:
            if kind == idx and n not in names:
                names.append(n)
    key = {'const': 0, 'struct': 1, 'fn': 2}[idx]
    out = []
    for n in names:
        groups = []
        for k in CELLS:
            d = per[k][key].get(n)
            if d is None:
                continue
            for g in groups:
                if g[0] == d:
                    g[1].add(k)
                    break
            else:
                groups.append([d, {k}])
        for d, cells in groups:
            pat = PATTERNS.get(frozenset(cells))
            if not pat:
                raise GenError('r1gen: %s %s exists in %s only: no cfg rule for that pattern' % (idx, n, sorted(cells)))
            out.append((n, d, pat))
    return out


def head(version, hashes, cmt):
    hs = ', '.join('%s %016x' % (k, v) for k, v in hashes.items())
    version = version.strip('"')
    return '%s generated by tools/r1gen.py from guicy.h %s (public part fnv64: %s); do not edit, run python -I tools/r1gen.py' % (cmt, version, hs)


def cfg_rs(pat, indent=''):
    return '%s#[cfg(%s)]\n' % (indent, pat[0]) if pat[0] else ''


def rev(t):
    """the Rust type back to C (sigcheck.c), written apart from rtype"""
    t = t.strip()
    if t.startswith('*const '):
        return rev(t[7:]) + ' const *'
    if t.startswith('*mut '):
        return rev(t[5:]) + ' *'
    m = re.fullmatch(r'Option<unsafe extern "C" fn\((.*?)\)(?: -> (.*))?>', t)
    if m:
        args = [rev(a) for a in split_top(m.group(1), ',')] if m.group(1).strip() else ['void']
        return '%s (*)(%s)' % (rev(m.group(2) or '()'), ', '.join(args))
    if t in REV:
        return REV[t]
    if re.fullmatch(r'gy_\w+', t):
        return t
    raise GenError('r1gen: no reverse map for %r' % t)


def generate(tc):
    per, hashes, version = read_all(tc)
    consts, structs, fns = merged(per, 'const'), merged(per, 'struct'), merged(per, 'fn')
    aliases = {}
    for k in CELLS:
        aliases.update(per[k][3])
    has_fnptr = {n: any('fn(' in t for _, t in d) for n, d, _ in structs}
    # sys.rs
    rs = [head(version, hashes, '//'),
          '//! The raw layer: every public function, constant and struct of guicy.h, `#[repr(C)]`. Unsafe to call;',
          '//! the safe layer is `guicy::Gui` / `guicy::Ui`. Function-like macros are in `sys_hand.rs`.',
          '#![allow(non_camel_case_types, non_upper_case_globals, non_snake_case, dead_code, clippy::all)]',
          'use core::ffi::{c_char, c_int, c_uint, c_void};', '',
          '/// `gy_color`: 0xAARRGGBB, straight alpha.', 'pub type gy_color = u32;', '']
    for n, (v, u), pat in consts:
        if u == 'str':
            rs.append('pub const GUICY_VERSION: &str = %s;' % v)
        else:
            rs.append('%spub const %s: %s = %d;' % (cfg_rs(pat), n, 'c_uint' if u else 'c_int', v))
    rs.append('')
    for n, fields, pat in structs:
        derive = 'Clone, Copy, Debug' + ('' if has_fnptr[n] else ', PartialEq')
        rs.append('%s#[repr(C)]\n#[derive(%s)]\npub struct %s {' % (cfg_rs(pat), derive, n))
        for f, t in fields:
            rs.append('    pub %s: %s,' % (f + '_' if f in RUST_KW else f, t))
        rs.append('}')
        rs.append('%simpl Default for %s {\n    fn default() -> Self { unsafe { core::mem::zeroed() } }   // all zero: NULL pointers, None callbacks\n}' % (cfg_rs(pat), n))
    rs.append('')
    rs.append('extern "C" {')
    docs = header_docs()
    for n, (ret, args, var), pat in fns:
        a = ', '.join('%s: %s' % x for x in args) + ((', ...' if args else '...') if var else '')
        rs += doc_lines(docs.get(n, []), '    ')
        rs.append('%s    pub fn %s(%s)%s;' % (cfg_rs(pat, '    '), n, a, '' if ret == '()' else ' -> ' + ret))
    rs.append('}')
    for old, new in sorted(aliases.items()):
        rs.append('pub use self::%s as %s;   // the old name' % (new, old))
    sys_rs = '\n'.join(rs) + '\n'
    # tests/abi_table.c
    c = [head(version, hashes, '/*') + ' */',
         '/* C\'s side of the ABI test: sizeof / offsetof of every public struct and field, every constant\'s value and',
         '   signedness. Built into libguicy_r1test.a by build.rs only when GUICY_R1_TESTS=1. */',
         '#include <stddef.h>', '#include "../../../guicy.h"',
         'typedef struct { const char *name; long long v; int is_signed; } r1_abi_row;',
         '#define R1_SIGNED(x) _Generic((x) + 0, unsigned int: 0, unsigned long: 0, unsigned long long: 0, default: 1)',
         'static const r1_abi_row rows[] = {']
    def guard(pat, lines):
        return (['#if ' + pat[1]] if pat[1] else []) + lines + (['#endif'] if pat[1] else [])
    for n, (v, u), pat in consts:
        if u != 'str':
            c += guard(pat, ['    { "%s", (long long)(%s), R1_SIGNED(%s) },' % (n, n, n)])
    for n, fields, pat in structs:
        c += guard(pat, ['    { "sizeof %s", (long long)sizeof(%s), 0 },' % (n, n)] +
                   ['    { "offsetof %s.%s", (long long)offsetof(%s, %s), 0 },' % (n, f, n, f) for f, _ in fields])
    c += ['    { 0, 0, 0 }', '};',
          'const r1_abi_row *r1_abi_rows(int *n) { *n = (int)(sizeof rows / sizeof rows[0]) - 1; return rows; }']
    table_c = '\n'.join(c) + '\n'
    # tests/abi.rs
    a = [head(version, hashes, '//'),
         '//! Rust\'s sizes, offsets and constants against C\'s table (tests/abi_table.c), and every function linked.',
         '#![allow(non_upper_case_globals, unused_imports, clippy::all)]',
         'use core::mem::{offset_of, size_of};', 'use guicy::sys::*;', '',
         'trait Signed { fn is_signed(&self) -> bool; }',
         'impl Signed for i32 { fn is_signed(&self) -> bool { true } }',
         'impl Signed for u32 { fn is_signed(&self) -> bool { false } }', '',
         '/// (name, value, signed): what Rust has', 'pub fn rust_rows() -> Vec<(&\'static str, i64, bool)> {',
         '    let mut v: Vec<(&\'static str, i64, bool)> = Vec::new();']
    for n, (val, u), pat in consts:
        if u != 'str':
            a.append('%s    v.push(("%s", %s as i64, %s.is_signed()));' % (cfg_rs(pat, '    '), n, n, n))
    for n, fields, pat in structs:
        a.append('%s    v.push(("sizeof %s", size_of::<%s>() as i64, false));' % (cfg_rs(pat, '    '), n, n))
        for f, _ in fields:
            rf = f + '_' if f in RUST_KW else f
            a.append('%s    v.push(("offsetof %s.%s", offset_of!(%s, %s) as i64, false));' % (cfg_rs(pat, '    '), n, f, n, rf))
    a += ['    v', '}', '', '/// every bound function by address: a name the library lacks fails the link of this test',
          'pub fn all_fns() -> Vec<(&\'static str, usize)> {', '    let mut v: Vec<(&\'static str, usize)> = Vec::new();']
    for n, _, pat in fns:
        a.append('%s    v.push(("%s", %s as *const () as usize));' % (cfg_rs(pat, '    '), n, n))
    a += ['    v', '}', '', 'mod abi_check {', '    include!("support/abi_check.rs");', '}']
    abi_rs = '\n'.join(a) + '\n'
    # tests/sigcheck.c
    s = [head(version, hashes, '/*') + ' */',
         '/* Every function\'s C type built back from its Rust mapping (a reverse map apart from the forward one): a',
         '   mapping slip fails this compile, naming the function. Compiled by r1gen.py --check per switch set, never linked. */',
         '#include "../../../guicy.h"']
    for n, (ret, args, var), pat in fns:
        al = [rev(t) for _, t in args] + (['...'] if var else [])
        ctype = '%s (*)(%s)' % (rev(ret), ', '.join(al) if al else 'void')
        s += guard(pat, ['_Static_assert(__builtin_types_compatible_p(__typeof__(&%s), %s), "%s");' % (n, ctype, n)])
    sig_c = '\n'.join(s) + '\n'
    # src/pix.rs: the pixel icons as typed constants (a GY_PIX_* id is no plain int in the safe layer)
    x = [head(version, hashes, '//'),
         '//! The pixel icons (`GY_PIX_*`) as [`Pix`] values, for `Ui::icon`, `Ui::label_icon`, `Ui::button_pix`',
         '//! and `Ui::canvas_icon`. Generated from guicy.h\'s enum: the names are the C ones without `GY_PIX_`.',
         'use crate::Pix;', '']
    npix = 0
    for n, (v, u), pat in consts:
        if n.startswith('GY_PIX_') and not n.startswith('GY_PIX_SRC_') and n not in PIX_NOT_ICONS:
            short = n[len('GY_PIX_'):]
            if not re.fullmatch(r'[A-Z][A-Z0-9_]*', short):
                raise GenError('r1gen: icon %s: its short name %r is no Rust constant name' % (n, short))
            x.append('%spub const %s: Pix = Pix(%d);' % (cfg_rs(pat), short, v))
            npix += 1
    x += ['', '/// every icon id from `GY_PIX_FIRST` up to (not with) `GY_PIX_END`, in order',
          'pub fn all() -> impl Iterator<Item = Pix> {', '    (crate::sys::GY_PIX_FIRST..crate::sys::GY_PIX_END).map(Pix)', '}']
    pix_rs = '\n'.join(x) + '\n'
    stats = {'consts': len(consts), 'structs': len(structs), 'fns': len(fns),
             'fns_by_cell': {k: len(per[k][2]) for k in CELLS}, 'structs_by_cell': {k: len(per[k][1]) for k in CELLS}}
    stats['pix'] = npix
    stats['docs'] = sum(1 for n, _, _ in fns if docs.get(n))
    return {'sys': sys_rs, 'abi': abi_rs, 'table': table_c, 'sig': sig_c, 'pix': pix_rs}, per, stats, fns


# --- the checks ---------------------------------------------------------------------------------------------
def crt_check(per):
    """Master Control's CRT rule: the public API never takes or returns a CRT object (FILE *, va_list, errno, a locale,
       a malloc'd block): no such word in any prototype or struct of any switch set"""
    bad = []
    for k in CELLS:
        _, structs, fns, _, _ = per[k]
        for n, (ret, args, var) in fns.items():
            words = set(re.findall(r'\w+', ret + ' ' + ' '.join(t for _, t in args)))
            if words & CRT_WORDS or n.split('gy_', 1)[-1] in CRT_WORDS:
                bad.append('%s (%s)' % (n, k))
        for n, fields in structs.items():
            if set(re.findall(r'\w+', ' '.join(t for _, t in fields))) & CRT_WORDS:
                bad.append('struct %s (%s)' % (n, k))
    return sorted(set(bad))


def crt_check_text(text):
    """the same rule on raw preprocessed text (the selftest feeds it a planted FILE *)"""
    body = text.split(MARK, 1)[1] if MARK in text else text
    return sorted(set(re.findall(r'\w+', body)) & CRT_WORDS)


def nm_gate(objs, nm):
    """the CRT gate on a built object: undefined symbols only __imp_* of gdi32/user32/kernel32 and NM_OK"""
    dll = {}
    imp = {}
    bad = []
    for o in objs:
        p = run([nm, '-u', o])
        if p.returncode:
            bad.append('%s: llvm-nm failed: %s' % (o, p.stderr.strip()))
            continue
        for line in p.stdout.split():
            s = line.strip()
            if s in ('U',) or not s:
                continue
            if s.startswith('__imp_'):
                imp.setdefault(s[6:], []).append(o)
            elif s not in NM_OK and re.fullmatch(r'(?:[A-Z]|lstr)[A-Za-z0-9]*', s):
                imp.setdefault(s, []).append(o)    # gcc calls some Win32 functions directly (the import library's thunk)
            elif s not in NM_OK:
                bad.append('%s: %s' % (os.path.basename(o), s))
    if imp:
        dll = win32_owner(sorted(imp))
        for f, d in dll.items():
            if d not in NM_OK_DLL:
                bad.append('import %s from %s' % (f, d or 'no system DLL found'))
    return bad, dll


def win32_owner(names):
    """which of gdi32 / user32 / kernel32 exports each import (read from the DLLs' export tables)"""
    out = {n: None for n in names}
    sysdir = os.path.join(os.environ.get('SystemRoot', 'C:\\Windows'), 'System32')
    for d in ('kernel32', 'user32', 'gdi32'):
        ex = pe_exports(os.path.join(sysdir, d + '.dll'))
        for n in names:
            if out[n] is None and n in ex:
                out[n] = d
    return out


def pe_exports(path):
    import struct
    with open(path, 'rb') as f:
        b = f.read()
    pe = struct.unpack_from('<I', b, 0x3C)[0]
    nsec = struct.unpack_from('<H', b, pe + 6)[0]
    optsz = struct.unpack_from('<H', b, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from('<H', b, opt)[0]
    dd = opt + (112 if magic == 0x20B else 96)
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


def sigcheck(tc, sig_c):
    clang, _, sysroot = tc
    path = os.path.join(tmpdir(), 'sigcheck.c')
    # compiled from beside the crate's tests folder so its #include resolves the same way
    with open(path, 'w', newline='\n') as f:
        f.write(sig_c.replace('#include "../../../guicy.h"', '#include "%s"' % os.path.join(ROOT, 'guicy.h').replace('\\', '/')))
    bad = []
    for k, fl in SIG_SETS.items():
        p = run([clang, '--target=x86_64-w64-windows-gnu', '--sysroot=' + sysroot, '-std=c11', '-fsyntax-only', '-Wall', '-Wextra', '-Werror'] + fl + [path])
        if p.returncode:
            bad.append('%s:\n%s' % (k, p.stderr.strip()[:3000]))
    return bad


def wrap_check(fns):
    """every sys::gy_* is called from a src/*.rs other than sys.rs, or listed in UNWRAPPED.txt with a reason"""
    src = os.path.join(CRATE, 'src')
    text = ''
    for fn in sorted(os.listdir(src)) if os.path.isdir(src) else []:
        if fn.endswith('.rs') and fn != 'sys.rs':
            with open(os.path.join(src, fn), encoding='utf-8') as f:
                text += re.sub(r'//[^\n]*', '', f.read())
    listed = {}
    if os.path.exists(UNWRAPPED):
        with open(UNWRAPPED, encoding='utf-8') as f:
            for ln, line in enumerate(f, 1):
                line = line.split('#', 1)[0].strip()
                if not line:
                    continue
                m = re.match(r'^(gy_\w+)\s+(\S.*)$', line)
                if not m:
                    listed.setdefault('!bad', []).append('UNWRAPPED.txt:%d: "name reason" expected' % ln)
                    continue
                listed[m.group(1)] = m.group(2)
    names = sorted({n for n, _, _ in fns})
    errs = list(listed.pop('!bad', []))
    for n in names:
        used = re.search(r'\b%s\s*\(' % re.escape(n), text) or re.search(r'sys::%s\b' % re.escape(n), text)
        if not used and n not in listed:
            errs.append('%s: neither wrapped in the safe layer nor listed in UNWRAPPED.txt' % n)
        if used and n in listed:
            errs.append('%s: wrapped and also listed in UNWRAPPED.txt (take the line out)' % n)
    for n in listed:
        if n not in names:
            errs.append('UNWRAPPED.txt lists %s, which guicy.h no longer has' % n)
    return errs, len(listed)


def keeps_pointer():
    """functions whose header comment says "keeps the pointer" (r1.md 17.6): the safe layer must own that memory"""
    with open(os.path.join(ROOT, 'guicy.h'), encoding='utf-8') as f:
        pub = f.read().split('#ifdef GUICY_IMPLEMENTATION', 1)[0]
    out, last = [], None
    for line in pub.splitlines():
        m = re.search(r'\b(gy_\w+)\s*\(', line)
        if m and not line.lstrip().startswith(('/*', '*')):
            last = m.group(1)
        if 'keeps the pointer' in line and last:
            out.append(last)
    return sorted(set(out))


def norm(s):
    return s.replace('\r\n', '\n')


def first_diff(a, b):
    al, bl = norm(a).split('\n'), norm(b).split('\n')
    for i in range(max(len(al), len(bl))):
        x = al[i] if i < len(al) else '<end of file>'
        y = bl[i] if i < len(bl) else '<end of file>'
        if x != y:
            return i + 1, x, y
    return None


# --- the selftest: one case for every C spelling in today's header ------------------------------------------
def selftest():
    cases = [   # (declaration, expected (name, Rust type))
        ('int x', ('x', 'c_int')), ('unsigned rev', ('rev', 'c_uint')), ('unsigned', (None, 'c_uint')),
        ('unsigned msg', ('msg', 'c_uint')), ('float w', ('w', 'f32')), ('gy_color c', ('c', 'u32')),
        ('uint32_t codepoint', ('codepoint', 'u32')), ('uintptr_t wp', ('wp', 'usize')), ('intptr_t lp', ('lp', 'isize')),
        ('const char *label', ('label', '*const c_char')), ('char *buf', ('buf', '*mut c_char')),
        ('void *user', ('user', '*mut c_void')), ('const void *px', ('px', '*const c_void')),
        ('unsigned char *sel', ('sel', '*mut u8')), ('const int *order', ('order', '*const c_int')),
        ('unsigned long long sized', ('sized', 'u64')), ('const char *const *items', ('items', '*const *const c_char')),
        ('gy_column *cols', ('cols', '*mut gy_column')), ('const gy_desc *d', ('d', '*const gy_desc')),
        ('gy_rect r', ('r', 'gy_rect')), ('const float *widths', ('widths', '*const f32')), ('float dx[3]', ('dx', '[f32; 3]')),
        ('char face[64]', ('face', '[c_char; 64]')), ('int', (None, 'c_int')), ('const char *', (None, '*const c_char')),
        ('void (*fn)(const char *line, void *user)', ('fn', 'Option<unsafe extern "C" fn(*const c_char, *mut c_void)>')),
        ('const char *(*text)(void *u, int row)', ('text', 'Option<unsafe extern "C" fn(*mut c_void, c_int) -> *const c_char>')),
        ('int (*cb)(void)', ('cb', 'Option<unsafe extern "C" fn() -> c_int>')),
        ('gy_theme *t', ('t', '*mut gy_theme')), ('const uint32_t *px', ('px', '*const u32')),
    ]
    bad = 0
    for decl, want in cases:
        try:
            got = parse_decl(decl, 'selftest')
        except GenError as e:
            got = ('error', str(e))
        if got != want:
            print('FAIL selftest %r: %r, want %r' % (decl, got, want))
            bad += 1
    for decl in ('long double z', 'size_t n', 'FILE *f', 'wchar_t *s'):
        try:
            parse_decl(decl, 'selftest')
            print('FAIL selftest %r: read, should be an unknown type error' % decl)
            bad += 1
        except GenError:
            pass
    text = MARK + '''
typedef uint32_t gy_color;
typedef struct gy_textdoc { char *buf; int cap; int len; unsigned rev; int caret, anchor; float scroll_x, scroll_y; } gy_textdoc;
typedef struct gy_stats { int a, b; unsigned next_wake_ms; int c; } gy_stats;
typedef struct gy_drag { float dx[3], dy[3]; float wheel; int held, pressed; } gy_drag;
enum { GY_A, GY_B = 4, GY_C, GY_D = GY_B | 0x10, GY_E = 1 << 3 };
enum { GY_X = 0x1Fu };
int gy_f(void);
void gy_g(const char *fmt, ...);
int gy_event(void *hwnd, unsigned msg, uintptr_t wp, intptr_t lp);
void gy_h(int, float);
int gy_list(const char *id, gy_textdoc *t, float h, const char *(*text)(void *u, int row), void *u);
void gy_on_log(void (*fn)(const char *line, void *user), void *user);
gy_rect gy_last_rect(void);
int gy_chips(const char *const *items, int n, int *sel);
'''
    macros = '#define GY_M1 0x200\n#define GY_M2 GY_M1\n#define GY_M3 (-1)\n#define GY_M4 0x1FFu\n#define GY_M5 (GY_A | GY_E)\n#define GUICY_VERSION "9.9.9"\n#define gy_draw_box gy_canvas_box\n#define GY_RGB(r,g,b) (r)\n'
    c, s, f, al, _ = parse(text, macros, 'selftest')
    want = {'GY_A': (0, False), 'GY_B': (4, False), 'GY_C': (5, False), 'GY_D': (20, False), 'GY_E': (8, False), 'GY_X': (31, False),
            'GY_M1': (512, False), 'GY_M2': (512, False), 'GY_M3': (-1, False), 'GY_M4': (511, True), 'GY_M5': (8, False)}
    for k, v in want.items():
        if c.get(k) != v:
            print('FAIL selftest const %s: %r, want %r' % (k, c.get(k), v))
            bad += 1
    if s['gy_textdoc'][3] != ('rev', 'c_uint') or s['gy_stats'][2] != ('next_wake_ms', 'c_uint') or len(s['gy_textdoc']) != 8:
        print('FAIL selftest: bare unsigned fields %r %r' % (s['gy_textdoc'], s['gy_stats']))
        bad += 1
    if s['gy_drag'][:2] != [('dx', '[f32; 3]'), ('dy', '[f32; 3]')]:
        print('FAIL selftest: array fields %r' % s['gy_drag'])
        bad += 1
    if f['gy_g'] != ('()', [('fmt', '*const c_char')], True) or f['gy_f'] != ('c_int', [], False):
        print('FAIL selftest: variadic / void %r %r' % (f['gy_g'], f['gy_f']))
        bad += 1
    if f['gy_h'][1] != [('a0', 'c_int'), ('a1', 'f32')] or f['gy_event'][1][1] != ('msg', 'c_uint'):
        print('FAIL selftest: unnamed params %r %r' % (f['gy_h'], f['gy_event']))
        bad += 1
    if al != {'gy_draw_box': 'gy_canvas_box'}:
        print('FAIL selftest: aliases %r' % al)
        bad += 1
    if rev('*const *const c_char') != 'char const * const *' or rev(f['gy_list'][1][3][1]) != 'char const * (*)(void *, int)':
        print('FAIL selftest: reverse map %r %r' % (rev('*const *const c_char'), rev(f['gy_list'][1][3][1])))
        bad += 1
    for broken, why in (('void gy_k(long double x);', 'unknown type'), ('int gy_l(int x) { return x; }', 'a body'),
                        ('typedef int gy_new;', 'a new typedef'), ('struct gy_s { int a; };', 'a bare struct')):
        try:
            parse(MARK + broken, '', 'selftest')
            print('FAIL selftest: %r (%s) was read' % (broken, why))
            bad += 1
        except GenError:
            pass
    try:
        parse(MARK, '#define GY_NEWFN(x) (x)\n', 'selftest')
        print('FAIL selftest: an unknown function-like macro was read')
        bad += 1
    except GenError:
        pass
    if crt_check_text(MARK + 'void gy_dump(FILE *f); int gy_e(void);') != ['FILE'] or crt_check_text(text):
        print('FAIL selftest: the CRT rule %r %r' % (crt_check_text(MARK + 'void gy_dump(FILE *f);'), crt_check_text(text)))
        bad += 1
    try:
        PATTERNS[frozenset(['default'])]
        print('FAIL selftest: a default-only pattern has a rule')
        bad += 1
    except KeyError:
        pass
    # the docs: a trailing comment (also over lines), a group note, what ends one, and no docs from inside { }
    hdr = ('#ifdef __cplusplus\nextern "C" {\n#endif\n'
           '/* --- the frame ---- */\nvoid gy_a(void);\nint  gy_b(int x);              /* b says\n'
           '                                 more */\n\nvoid gy_c(void);\n'
           'enum { GY_K = 1 };              /* about K */\nint gy_d(const char *s);\n'
           'typedef struct gy_s { int (*f)(void); /* f */ } gy_s;\n'
           '/* note */\n#define GY_X 1\nvoid gy_e(void);\n/* e2 */\nvoid gy_f(int a,\n          int b);   /* f2 */\n')
    want = {'gy_a': ['the frame'], 'gy_b': ['b says more', 'the frame'], 'gy_f': ['f2', 'e2']}
    got = scan_docs(hdr)
    if got != want:
        print('FAIL selftest: scan_docs gave %r, not %r' % (got, want))
        bad += 1
    esc = md_escape('w*h [a] <b> gy_x() GY_PIX_* `q`')
    if esc != r'w\*h \[a\] \<b\> `gy_x()` `GY_PIX_*` \`q\`':
        print('FAIL selftest: md_escape gave %r' % esc)
        bad += 1
    if doc_lines(['- a 1. b'], '', 9) != ['/// \\- a', '/// 1\\. b']:
        print('FAIL selftest: doc_lines %r' % doc_lines(['- a 1. b'], '', 9))
        bad += 1
    print('r1gen selftest: %d declaration spellings, then the statements, macros, reverse map, refusals, the CRT rule and the docs; %d failed' % (len(cases), bad))
    return bad


def lock_check(path):
    """Cargo.lock: [[package]] guicy only (no source, no dependency): a crates.io crate ever slipping in fails here"""
    with open(path, encoding='utf-8') as f:
        text = f.read()
    pkgs = re.findall(r'\[\[package\]\]\s*\nname = "([^"]+)"\s*\nversion = "([^"]+)"([^\[]*)', text)
    bad = []
    if not pkgs:
        bad.append('no [[package]] in %s' % path)
    for name, ver, rest in pkgs:
        if name != 'guicy':
            bad.append('%s %s is in Cargo.lock: the crate takes no dependency (plans/r1.md 4, rule 12)' % (name, ver))
        if 'source' in rest or 'dependencies' in rest or 'checksum' in rest:
            bad.append('package %s has a source, a checksum or dependencies' % name)
    return bad, pkgs


def doc_check():
    """plans/r1.md 20 P1-2: a Rust block in the crate's sources or READMEs that calls Gui::open or .frame() must be
    fenced no_run (compiled, never run): cargo test must never open a window"""
    files = [os.path.join(ROOT, 'README.md'), os.path.join(CRATE, 'README.md')]
    for d in ('src', 'examples', 'tests'):
        dd = os.path.join(CRATE, d)
        for dp, _, fs in os.walk(dd):
            files += [os.path.join(dp, f) for f in fs if f.endswith('.rs')]
    bad, n = [], 0
    for path in files:
        if not os.path.exists(path):
            continue
        with open(path, encoding='utf-8') as f:
            lines = f.read().split('\n')
        fence, info, body, start = None, '', [], 0
        for i, line in enumerate(lines):
            t = re.sub(r'^\s*(//[!/]\s?)?', '', line) if path.endswith('.rs') else line.strip()
            m = re.match(r'^(```+)\s*([\w,\- ]*)$', t.strip())
            if fence is None and m:
                fence, info, body, start = m.group(1), m.group(2), [], i + 1
                continue
            if fence is not None and t.strip() == fence:
                words = set(re.split(r'[,\s]+', info.strip())) - {''}
                rust = path.endswith('.rs') and (not words or 'rust' in words or words <= {'no_run', 'compile_fail', 'ignore', 'should_panic', 'edition2021'}) or 'rust' in words
                text = '\n'.join(body)
                if rust:
                    n += 1
                    if ('Gui::open' in text or '.frame()' in text) and not words & {'no_run', 'compile_fail', 'ignore'}:
                        bad.append('%s:%d: a Rust example that opens a window is not fenced no_run' % (os.path.relpath(path, ROOT), start))
                fence = None
                continue
            if fence is not None:
                body.append(t)
    return bad, n


def main():
    args = sys.argv[1:]
    try:
        if args[:1] == ['--selftest']:
            return 1 if selftest() else 0
        if args[:1] == ['--lock']:
            bad, pkgs = lock_check(args[1])
            for b in bad:
                print('FAIL r1gen --lock: ' + b)
            print('r1gen --lock: %s lists %s; %d bad' % (args[1], ', '.join('%s %s' % p[:2] for p in pkgs), len(bad)))
            return 1 if bad else 0
        if args[:1] == ['--doccheck']:
            bad, n = doc_check()
            for b in bad:
                print('FAIL r1gen --doccheck: ' + b)
            print('r1gen --doccheck: %d Rust examples read; %d bad' % (n, len(bad)))
            return 1 if bad else 0
        tc = toolchain()
        if args[:1] == ['--nm']:
            objs = []
            for a in args[1:]:
                if os.path.isdir(a):
                    objs += [os.path.join(dp, f) for dp, _, fs in os.walk(a) for f in fs if f == 'guicy_impl.o']
                else:
                    objs.append(a)
            if not objs:
                print('FAIL r1gen --nm: no object found in %s' % ' '.join(args[1:]))
                return 1
            args = ['--nm'] + objs
            bad, dll = nm_gate(objs, tc[1])
            for b in bad:
                print('FAIL r1gen --nm: ' + b)
            by = {}
            for f, d in dll.items():
                by.setdefault(d, []).append(f)
            print('r1gen --nm: %d objects; imports %s; plus %s; %d bad' % (len(args) - 1, ', '.join('%s %d' % (d, len(v)) for d, v in sorted(by.items(), key=str)),
                                                                          ' '.join(sorted(NM_OK)), len(bad)))
            return 1 if bad else 0
        files, per, stats, fns = generate(tc)
        crt = crt_check(per)
        if crt:
            for b in crt:
                print('FAIL r1gen: the public API takes or returns a CRT object: ' + b)
            return 1
        if args[:1] == ['--check']:
            bad = 0
            for k, path in OUTS.items():
                old = open(path, encoding='utf-8', newline='').read() if os.path.exists(path) else ''
                d = first_diff(old, files[k])
                if d:
                    print('FAIL r1gen --check: %s differs from a fresh generate at line %d:\n  committed: %s\n  fresh:     %s\n  (run python -I tools/r1gen.py and commit the result with the header change)'
                          % (os.path.relpath(path, ROOT), d[0], d[1][:160], d[2][:160]))
                    bad += 1
            sig = sigcheck(tc, files['sig'])
            for b in sig:
                print('FAIL r1gen --check: sigcheck.c ' + b)
            bad += len(sig)
            werr, nlisted = wrap_check(fns)
            for e in werr:
                print('FAIL r1gen --check: ' + e)
            bad += len(werr)
            kp = keeps_pointer()
            print('r1gen --check: %d functions (%s), %d constants, %d structs; sigcheck under %d switch sets; CRT rule: no CRT type in the API; '
                  '%d in UNWRAPPED.txt; "keeps the pointer": %s; %d bad'
                  % (stats['fns'], ', '.join('%s %d' % kv for kv in stats['fns_by_cell'].items()), stats['consts'], stats['structs'],
                     len(SIG_SETS), nlisted, ', '.join(kp) or 'none', bad))
            return 1 if bad else 0
        for k, path in OUTS.items():
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                f.write(files[k])
        print('r1gen: wrote %s; %d functions (%s), %d constants, %d structs'
              % (', '.join(os.path.relpath(p, ROOT) for p in OUTS.values()), stats['fns'],
                 ', '.join('%s %d' % kv for kv in stats['fns_by_cell'].items()), stats['consts'], stats['structs']))
        return 0
    except GenError as e:
        print('FAIL ' + str(e))
        return 1


if __name__ == '__main__':
    sys.exit(main())
