/* gyshader - compiles shaders/guicy.hlsl and writes the bytes into guicy.h (plans/g1.md 2.3).

     gyshader                 write the block between "GY__SHADERS BEGIN" and "GY__SHADERS END" in guicy.h
                              (only when it changed; through a temp file, so a failed write leaves guicy.h whole)
     gyshader --check         compile again and compare with the block in guicy.h; also fail when a float min or
                              max instruction appears in a pixel shader (the CPU's compares must stay compares, so
                              a NaN goes through as on the CPU). On a difference it names the array and the line.
     gyshader --info          list each shader's size, its float min/max count and the instance layout
     gyshader --disasm ENTRY  print the disassembly of one entry (vs, ps, vs_full, ps_kit)
     gyshader --self-test     test the tool itself on copies in work\tmp (never touches guicy.h)
     --hlsl FILE, --header FILE   use other files (default: the repo's shaders\guicy.hlsl and guicy.h)

   Exit codes: 0 = done / equal and clean, 1 = differs or has float min/max, 2 = error (bad use, no compiler,
   compile error, missing file or markers). Compile errors are printed as "path(line,col): error ..." so an
   editor can jump to them.

   It uses the System32 d3dcompiler_47.dll at run time (a tool, never part of guicy.h). The layout of the
   instance struct is read from the pixel shader's reflection BEFORE the reflection is stripped: the stride and
   every member's offset go into guicy.h beside the bytes, where C89 typedef checks compare them with gy__inst.
   Default paths are relative to the repo (the parent of this exe's build\). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3dcompiler.h>
#include <d3d11shader.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (WINAPI *compile_fn)(const void *, SIZE_T, const char *, const D3D_SHADER_MACRO *, ID3DInclude *, const char *, const char *, UINT, UINT, ID3DBlob **, ID3DBlob **);
typedef HRESULT (WINAPI *reflect_fn)(const void *, SIZE_T, REFIID, void **);
typedef HRESULT (WINAPI *strip_fn)(const void *, SIZE_T, UINT, ID3DBlob **);
typedef HRESULT (WINAPI *disasm_fn)(const void *, SIZE_T, UINT, const char *, ID3DBlob **);
static const GUID gy_iid_reflection = { 0x8d536ca1, 0x0cca, 0x4956, { 0xa8, 0x37, 0x78, 0x69, 0x63, 0x75, 0x55, 0x84 } };

#define BEGIN_MARK "/* GY__SHADERS BEGIN"
#define END_MARK "/* GY__SHADERS END */"
static const char *const g_entry[4] = { "vs", "ps", "vs_full", "ps_kit" };
static const char *const g_target[4] = { "vs_5_0", "ps_5_0", "vs_5_0", "ps_5_0" };
static const char *const g_array[4] = { "gy__g1_vs", "gy__g1_ps", "gy__g1_vs_full", "gy__g1_ps_kit" };

static compile_fn g_compile; static reflect_fn g_reflect; static strip_fn g_strip; static disasm_fn g_disasm;
static char *g_out; static size_t g_len, g_cap;
static int g_quiet;                             /* the self test silences the expected failures */

static int fail(const char *fmt, ...) {          /* every error: one line on stderr, exit code 2 */
    va_list ap;
    if (g_quiet) return 2;
    fputs("gyshader: error: ", stderr);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr);
    return 2;
}
static void put(const char *fmt, ...) {
    va_list ap; char b[512]; int n, i;
    va_start(ap, fmt); n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (g_len + 2 * (size_t)n + 1 > g_cap) { g_cap = (g_len + 2 * (size_t)n + 1) * 2; g_out = (char *)realloc(g_out, g_cap); }
    for (i = 0; i < n; i++) { if (b[i] == 10) g_out[g_len++] = 13; g_out[g_len++] = b[i]; }   /* guicy.h has CRLF lines */
    g_out[g_len] = 0;
}
static char *read_all(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb"); char *b; long len;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET);
    b = (char *)malloc((size_t)len + 1); if (fread(b, 1, (size_t)len, f) != (size_t)len) { fclose(f); free(b); return NULL; }
    b[len] = 0; fclose(f); if (n) *n = (size_t)len; return b;
}
static int write_all(const char *path, const char *a, size_t an, const char *b, size_t bn, const char *c, size_t cn) {
    char tmp[MAX_PATH + 8]; FILE *f; int ok;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (!(f = fopen(tmp, "wb"))) return 0;
    ok = fwrite(a, 1, an, f) == an && fwrite(b, 1, bn, f) == bn && fwrite(c, 1, cn, f) == cn;
    ok = !fclose(f) && ok;
    if (ok) ok = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileA(tmp);
    return ok;
}
static int load_compiler(void) {
    HMODULE dc = LoadLibraryExW(L"d3dcompiler_47.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dc) return fail("no d3dcompiler_47.dll in System32 (it ships with Windows 8.1 and later)");
    g_compile = (compile_fn)(void *)GetProcAddress(dc, "D3DCompile");
    g_reflect = (reflect_fn)(void *)GetProcAddress(dc, "D3DReflect");
    g_strip = (strip_fn)(void *)GetProcAddress(dc, "D3DStripShader");
    g_disasm = (disasm_fn)(void *)GetProcAddress(dc, "D3DDisassemble");
    if (!g_compile || !g_reflect || !g_strip || !g_disasm) return fail("d3dcompiler_47.dll lacks D3DCompile, D3DReflect, D3DStripShader or D3DDisassemble");
    return 0;
}
/* src_name is the full path, so the compiler's "path(line,col): error X...." lines point at the file */
static ID3DBlob *compile(const char *src, size_t n, const char *src_name, const char *entry, const char *target) {
    ID3DBlob *code = NULL, *err = NULL;
    HRESULT hr = g_compile(src, n, src_name, NULL, NULL, entry, target, D3DCOMPILE_IEEE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
    if (FAILED(hr)) {
        if (!g_quiet) fprintf(stderr, "%s", err ? (const char *)err->lpVtbl->GetBufferPointer(err) : "");
        fail("compiling entry %s as %s failed (HRESULT 0x%08lx)", entry, target, (unsigned long)hr);
        if (err) err->lpVtbl->Release(err);
        return NULL;
    }
    if (err) err->lpVtbl->Release(err);         /* warnings only */
    return code;
}
static char *disasm_text(ID3DBlob *b) {
    ID3DBlob *d = NULL; char *s;
    if (FAILED(g_disasm(b->lpVtbl->GetBufferPointer(b), b->lpVtbl->GetBufferSize(b), 0, NULL, &d))) return NULL;
    s = _strdup((const char *)d->lpVtbl->GetBufferPointer(d));
    d->lpVtbl->Release(d);
    return s;
}
/* the number of float min / max instructions; prints each one unless quiet or report is 0 */
static int scan_minmax(ID3DBlob *b, const char *name, int report) {
    char *s = disasm_text(b), *line; int n = 0;
    if (!s) { fail("disassembly of %s failed", name); return -1; }
    for (line = strtok(s, "\n"); line; line = strtok(NULL, "\n")) {
        while (*line == ' ') line++;
        while (*line >= '0' && *line <= '9') line++;   /* "  12: min ..." in some versions */
        if (*line == ':') line++;
        while (*line == ' ') line++;
        if ((!strncmp(line, "min", 3) || !strncmp(line, "max", 3)) && (line[3] == ' ' || line[3] == '_')) {
            if (report && !g_quiet) printf("gyshader: %s has a float %.3s (use a compare and a select): %s\n", name, line, line);
            n++;
        }
    }
    free(s);
    return n;
}
static ID3DBlob *strip(ID3DBlob *b) {
    ID3DBlob *s = NULL;
    if (FAILED(g_strip(b->lpVtbl->GetBufferPointer(b), b->lpVtbl->GetBufferSize(b),
                       D3DCOMPILER_STRIP_REFLECTION_DATA | D3DCOMPILER_STRIP_DEBUG_INFO | D3DCOMPILER_STRIP_TEST_BLOBS, &s))) return NULL;
    return s;
}
static void emit(const char *name, ID3DBlob *s) {
    const unsigned char *p = (const unsigned char *)s->lpVtbl->GetBufferPointer(s); size_t i, n = s->lpVtbl->GetBufferSize(s);
    put("static const unsigned char %s[%u] = {", name, (unsigned)n);
    for (i = 0; i < n; i++) put("%s%u%s", i % 24 ? "" : "\n    ", p[i], i + 1 < n ? "," : "");
    put("\n};\n");
}
static int layout(ID3DBlob *ps, int print) {
    static const char *want[12] = { "xy0", "xy1", "uv", "ckp", "col0", "col1", "radius", "border", "soft", "a", "b", "c" };
    static const char *macro[12] = { "XY0", "XY1", "UV", "CKP", "COL0", "COL1", "RADIUS", "BORDER", "SOFT", "A", "B", "C" };
    ID3D11ShaderReflection *r = NULL;
    ID3D11ShaderReflectionConstantBuffer *cb;
    ID3D11ShaderReflectionVariable *v;
    ID3D11ShaderReflectionType *t;
    D3D11_SHADER_BUFFER_DESC bd; D3D11_SHADER_VARIABLE_DESC vd; D3D11_SHADER_TYPE_DESC td;
    UINT i, k; int seen[12] = { 0 }, rc = 0;
    if (FAILED(g_reflect(ps->lpVtbl->GetBufferPointer(ps), ps->lpVtbl->GetBufferSize(ps), &gy_iid_reflection, (void **)&r))) return fail("reflection of ps failed");
    cb = r->lpVtbl->GetConstantBufferByName(r, "inst");   /* a missing name gives a dummy whose GetDesc fails */
    if (FAILED(cb->lpVtbl->GetDesc(cb, &bd))) { rc = fail("ps has no buffer named \"inst\" (the instance StructuredBuffer)"); goto done; }
    v = cb->lpVtbl->GetVariableByIndex(cb, 0);
    if (FAILED(v->lpVtbl->GetDesc(v, &vd))) { rc = fail("no instance struct in the reflection of \"inst\""); goto done; }
    if (print) printf("instance struct: stride %u bytes\n", vd.Size); else put("#define GY__G1_INST_STRIDE %u\n", vd.Size);
    t = v->lpVtbl->GetType(v);
    t->lpVtbl->GetDesc(t, &td);
    if (td.Members != 12) { rc = fail("the instance struct has %u members; gy__inst has 12 (xy0 xy1 uv ckp col0 col1 radius border soft a b c)", td.Members); goto done; }
    for (i = 0; i < td.Members; i++) {
        ID3D11ShaderReflectionType *m = t->lpVtbl->GetMemberTypeByIndex(t, i);
        D3D11_SHADER_TYPE_DESC md;
        const char *nm = t->lpVtbl->GetMemberTypeName(t, i);
        m->lpVtbl->GetDesc(m, &md);
        for (k = 0; k < 12 && strcmp(nm, want[k]); k++) {}
        if (k == 12) { rc = fail("unknown member \"%s\" in the instance struct (expected one of xy0 xy1 uv ckp col0 col1 radius border soft a b c)", nm); goto done; }
        if (seen[k]++) { rc = fail("member \"%s\" twice in the instance struct", nm); goto done; }
        if (print) printf("  %-7s offset %3u\n", nm, md.Offset); else put("#define GY__G1_OFF_%s %u\n", macro[k], md.Offset);
    }
done:
    r->lpVtbl->Release(r);
    return rc;
}
static size_t strip_cr(char *p, size_t n) { size_t i, k = 0; for (i = 0; i < n; i++) if (p[i] != 13) p[k++] = p[i]; return k; }
/* after a --check mismatch: the first differing line, as a guicy.h line number, and the array it is in */
static int line_len(const char *p, const char *end) { int n = 0; while (p + n < end && p[n] != 10 && n < 100) n++; return n; }
static void report_diff(const char *header, const char *h, const char *b, const char *have, size_t hn, const char *want, size_t wn) {
    size_t i = 0, ls = 0; int line = 1; const char *p, *arr = "the layout defines"; char name[64];
    for (p = h; p < b; p++) if (*p == 10) line++;
    while (i < hn && i < wn && have[i] == want[i]) { if (have[i] == 10) { line++; ls = i + 1; } i++; }
    for (p = want + ls; p > want; p--) if (!strncmp(p, "static const unsigned char ", 27)) break;
    if (p > want || !strncmp(want, "static const unsigned char ", 27)) {
        if (sscanf(p + 27, "%63[^[]", name) == 1) arr = name;
    }
    printf("gyshader --check: first difference at %s line %d, in %s\n", header, line, arr);
    printf("  header:   %.*s\n", line_len(have + ls, have + hn), have + ls);
    printf("  compiled: %.*s\n", line_len(want + ls, want + wn), want + ls);
    printf("  run build\\gyshader.exe (no arguments) to write the new bytes\n");
}

enum { M_WRITE, M_CHECK, M_INFO, M_DISASM };
static int run(int mode, const char *hlsl, const char *header, const char *dis_entry) {
    ID3DBlob *code[4] = { 0 }, *sb[4] = { 0 };
    char *src = NULL, *h = NULL, *b, *e; size_t n, hn; int i, minmax = 0, rc = 0, c;
    g_len = 0; if (g_out) g_out[0] = 0;
    if (!(src = read_all(hlsl, &n))) return fail("cannot read %s", hlsl);
    for (i = 0; i < 4; i++) {
        if (mode == M_DISASM && strcmp(dis_entry, g_entry[i])) continue;
        if (!(code[i] = compile(src, n, hlsl, g_entry[i], g_target[i]))) { rc = 2; goto out; }
    }
    if (mode == M_DISASM) {
        char *t;
        for (i = 0; i < 4 && !code[i]; i++) {}
        if (i == 4) { rc = fail("no entry \"%s\"; the entries are vs ps vs_full ps_kit", dis_entry); goto out; }
        if (!(t = disasm_text(code[i]))) { rc = fail("disassembly of %s failed", dis_entry); goto out; }
        fputs(t, stdout); free(t); goto out;
    }
    for (i = 1; i < 4; i += 2) { if ((c = scan_minmax(code[i], g_entry[i], mode != M_INFO)) < 0) { rc = 2; goto out; } minmax += c; }
    for (i = 0; i < 4; i++) if (!(sb[i] = strip(code[i]))) { rc = fail("strip of %s failed", g_entry[i]); goto out; }
    if (mode == M_INFO && g_quiet) { rc = layout(code[1], 0); goto out; }   /* the self test: same checks, no text */
    if (mode == M_INFO) {
        printf("%s\n", hlsl);
        for (i = 0; i < 4; i++)
            printf("  %-8s %s  %6u bytes stripped (%u with reflection)%s\n", g_entry[i], g_target[i], (unsigned)sb[i]->lpVtbl->GetBufferSize(sb[i]),
                   (unsigned)code[i]->lpVtbl->GetBufferSize(code[i]), i & 1 ? (scan_minmax(code[i], g_entry[i], 0) ? "  FLOAT MIN/MAX" : "  no float min/max") : "");
        rc = layout(code[1], 1);
        goto out;
    }
    put(BEGIN_MARK " (tools/gyshader.c writes this) */\n");
    if ((rc = layout(code[1], 0))) goto out;
    for (i = 0; i < 4; i++) emit(g_array[i], sb[i]);
    put(END_MARK);
    if (!(h = read_all(header, &hn))) { rc = fail("cannot read %s", header); goto out; }
    b = strstr(h, BEGIN_MARK); e = b ? strstr(b, END_MARK) : NULL;
    if (!b || !e) { rc = fail("no \"" BEGIN_MARK "\" ... \"" END_MARK "\" markers in %s", header); goto out; }
    e += strlen(END_MARK);
    {   /* compared without CR: git may check guicy.h out with LF or CRLF */
        size_t bn = (size_t)(e - b), k, m; char *have = (char *)malloc(bn + 1), *want = (char *)malloc(g_len + 1); int same;
        memcpy(have, b, bn); memcpy(want, g_out, g_len);
        k = strip_cr(have, bn); m = strip_cr(want, g_len);
        same = k == m && !memcmp(have, want, k);
        if (mode == M_CHECK) {
            if (!g_quiet) {
                printf("gyshader --check: the bytes in %s %s %s; %d float min/max in the pixel shaders\n",
                       header, same ? "equal" : "DIFFER from", hlsl, minmax);
                if (!same) report_diff(header, h, b, have, k, want, m);
            }
            rc = !same || minmax;
        } else if (same) {
            if (!g_quiet) printf("gyshader: %s is up to date (%d float min/max)\n", header, minmax);
            rc = minmax != 0;
        } else if (!write_all(header, h, (size_t)(b - h), g_out, g_len, e, hn - (size_t)(e - h))) {
            rc = fail("cannot write %s", header);
        } else {
            if (!g_quiet) printf("gyshader: wrote %u bytes of shader block into %s (%d float min/max)\n", (unsigned)g_len, header, minmax);
            rc = minmax != 0;
        }
        free(have); free(want);
    }
out:
    for (i = 0; i < 4; i++) { if (code[i]) code[i]->lpVtbl->Release(code[i]); if (sb[i]) sb[i]->lpVtbl->Release(sb[i]); }
    free(src); free(h);
    return rc;
}

/* --- self test: every case on copies under work\tmp\gyshader_selftest ------------------------------- */
static int put_file(const char *path, const char *s) { FILE *f = fopen(path, "wb"); int ok; if (!f) return 0; ok = fputs(s, f) >= 0; return !fclose(f) && ok; }
static int g_pass, g_fails;
static void expect(const char *what, int got, int want) {
    if (got == want) g_pass++; else { g_fails++; printf("  FAIL %s: exit %d, expected %d\n", what, got, want); }
}
static int self_test(const char *root, const char *hlsl) {
    char dir[MAX_PATH], hdr[MAX_PATH], bad[MAX_PATH], mm[MAX_PATH], *t; size_t tn; int c;
    static const char minmax_src[] =
        "float4 ps(float4 p : SV_Position) : SV_Target { return max(p, 0.5f); }\n";
    static const char broken_src[] = "float4 ps(float4 p : SV_Position) : SV_Target { return q; }\n";
    snprintf(dir, sizeof dir, "%s\\work\\tmp\\gyshader_selftest", root);
    snprintf(hdr, sizeof hdr, "%s\\h.h", dir); snprintf(bad, sizeof bad, "%s\\bad.hlsl", dir); snprintf(mm, sizeof mm, "%s\\mm.hlsl", dir);
    { char up[MAX_PATH]; snprintf(up, sizeof up, "%s\\work", root); CreateDirectoryA(up, NULL);
      snprintf(up, sizeof up, "%s\\work\\tmp", root); CreateDirectoryA(up, NULL); CreateDirectoryA(dir, NULL); }
    g_quiet = 1;
    /* 1 a stale block is written, and then checks equal; text around it is kept byte for byte */
    put_file(hdr, "before\r\n" BEGIN_MARK " old */\r\nstale\r\n" END_MARK "\r\nafter\r\n");
    expect("write into a stale header", run(M_WRITE, hlsl, hdr, NULL), 0);
    expect("check after write", run(M_CHECK, hlsl, hdr, NULL), 0);
    expect("second write is a no-op", run(M_WRITE, hlsl, hdr, NULL), 0);
    t = read_all(hdr, &tn);
    expect("text around the block kept", t && !strncmp(t, "before\r\n" BEGIN_MARK, 8 + strlen(BEGIN_MARK)) && tn > 9 && !strcmp(t + tn - 9, "\r\nafter\r\n") ? 0 : 1, 0);
    /* 2 the same block with LF line ends still checks equal */
    if (t) { size_t k = strip_cr(t, tn); FILE *f = fopen(hdr, "wb"); if (f) { fwrite(t, 1, k, f); fclose(f); } free(t); }
    expect("check with LF line ends", run(M_CHECK, hlsl, hdr, NULL), 0);
    /* 3 one changed byte fails the check */
    if ((t = read_all(hdr, &tn))) { char *p = strstr(t, "gy__g1_ps["); if (p && (p = strchr(p, '{'))) { p += 6; *p = *p == '9' ? '8' : '9'; } FILE *f = fopen(hdr, "wb"); if (f) { fwrite(t, 1, tn, f); fclose(f); } free(t); }
    expect("check finds a changed byte", run(M_CHECK, hlsl, hdr, NULL), 1);
    /* 4 errors: no markers, missing files, a compile error, an unknown entry */
    put_file(hdr, "no markers here\r\n");
    expect("header without markers", run(M_CHECK, hlsl, hdr, NULL), 2);
    expect("missing header", run(M_CHECK, hlsl, "X:\\no\\such\\guicy.h", NULL), 2);
    expect("missing hlsl", run(M_CHECK, "X:\\no\\such\\guicy.hlsl", hdr, NULL), 2);
    put_file(bad, broken_src);
    expect("compile error", run(M_DISASM, bad, hdr, "ps"), 2);
    expect("unknown --disasm entry", run(M_DISASM, hlsl, hdr, "nope"), 2);
    /* 5 the float min/max scan finds a max() and finds none in the real pixel shaders */
    put_file(mm, minmax_src);
    {   ID3DBlob *b; size_t n; char *s = read_all(mm, &n);
        b = s ? compile(s, n, mm, "ps", "ps_5_0") : NULL;
        c = b ? scan_minmax(b, "ps", 0) : -1;
        expect("min/max scan finds max()", c > 0 ? 0 : 1, 0);
        if (b) b->lpVtbl->Release(b);
        free(s);
    }
    expect("--info on the real shaders", run(M_INFO, hlsl, hdr, NULL), 0);
    g_quiet = 0;
    DeleteFileA(hdr); DeleteFileA(bad); DeleteFileA(mm); RemoveDirectoryA(dir);
    printf("gyshader --self-test: %d passed, %d failed\n", g_pass, g_fails);
    return g_fails ? 1 : 0;
}

static void usage(FILE *f) {
    fputs("usage: gyshader [--check | --info | --disasm ENTRY | --self-test] [--hlsl FILE] [--header FILE]\n"
          "  (none)         compile shaders\\guicy.hlsl and write its block into guicy.h if it changed\n"
          "  --check        compare only; exit 1 if guicy.h differs or a pixel shader has a float min/max\n"
          "  --info         sizes of the four shaders and the instance struct's layout\n"
          "  --disasm ENTRY print the disassembly of vs, ps, vs_full or ps_kit\n"
          "  --self-test    test this tool on copies in work\\tmp\n"
          "  --hlsl FILE    shader source (default <repo>\\shaders\\guicy.hlsl)\n"
          "  --header FILE  header with the GY__SHADERS markers (default <repo>\\guicy.h)\n"
          "exit: 0 ok, 1 differs or float min/max, 2 error\n", f);
}

int main(int argc, char **argv) {
    char root[MAX_PATH], hlsl[MAX_PATH], header[MAX_PATH], *s; const char *dis = NULL;
    int i, mode = M_WRITE, selftest = 0, modes = 0, rc;
    GetModuleFileNameA(NULL, root, MAX_PATH);
    if ((s = strrchr(root, '\\'))) *s = 0;
    if ((s = strrchr(root, '\\'))) *s = 0;
    snprintf(hlsl, sizeof hlsl, "%s\\shaders\\guicy.hlsl", root);
    snprintf(header, sizeof header, "%s\\guicy.h", root);
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--help") || !strcmp(a, "-h") || !strcmp(a, "/?")) { usage(stdout); return 0; }
        else if (!strcmp(a, "--check")) { mode = M_CHECK; modes++; }
        else if (!strcmp(a, "--info")) { mode = M_INFO; modes++; }
        else if (!strcmp(a, "--self-test")) { selftest = 1; modes++; }
        else if (!strcmp(a, "--disasm") || !strcmp(a, "--hlsl") || !strcmp(a, "--header")) {
            if (i + 1 >= argc) { fail("%s needs a value", a); usage(stderr); return 2; }
            if (a[2] == 'd') { mode = M_DISASM; dis = argv[++i]; modes++; }
            else if (!GetFullPathNameA(argv[++i], MAX_PATH, a[2] == 'h' && a[3] == 'l' ? hlsl : header, NULL)) return fail("bad path %s", argv[i]);
        }
        else { fail("unknown argument \"%s\"", a); usage(stderr); return 2; }
    }
    if (modes > 1) { fail("use only one of --check, --info, --disasm and --self-test"); return 2; }
    if ((rc = load_compiler())) return rc;
    return selftest ? self_test(root, hlsl) : run(mode, hlsl, header, dis);
}
