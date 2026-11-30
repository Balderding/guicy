/* gyshader - compiles shaders/guicy.hlsl and writes the bytes into guicy.h (plans/g1.md 2.3).

     gyshader          write the block between "GY__SHADERS BEGIN" and "GY__SHADERS END" in guicy.h
     gyshader --check  compile again and compare with the block in guicy.h; also fail when a float
                       min or max instruction appears in the pixel shader (the CPU's compares must stay
                       compares, so a NaN goes through as on the CPU). Exit code 0 = equal and clean.

   It uses the System32 d3dcompiler_47.dll at run time (a tool, never part of guicy.h). The layout of
   the instance struct is read from the pixel shader's reflection BEFORE the reflection is stripped:
   the stride and every member's offset go into guicy.h beside the bytes, where C89 typedef checks
   compare them with gy__inst. Paths are relative to the repo (the parent of this exe's build\). */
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

static compile_fn g_compile; static reflect_fn g_reflect; static strip_fn g_strip; static disasm_fn g_disasm;
static char *g_out; static size_t g_len, g_cap;
static void put(const char *fmt, ...) {
    va_list ap; char b[512]; int n;
    va_start(ap, fmt); n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (g_len + 2 * (size_t)n + 1 > g_cap) { g_cap = (g_len + 2 * (size_t)n + 1) * 2; g_out = (char *)realloc(g_out, g_cap); }
    for (int i = 0; i < n; i++) { if (b[i] == 10) g_out[g_len++] = 13; g_out[g_len++] = b[i]; }   /* guicy.h has CRLF lines */
    g_out[g_len] = 0;
}
static char *read_all(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb"); char *b; long len;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET);
    b = (char *)malloc((size_t)len + 1); if (fread(b, 1, (size_t)len, f) != (size_t)len) { fclose(f); free(b); return NULL; }
    b[len] = 0; fclose(f); if (n) *n = (size_t)len; return b;
}
static ID3DBlob *compile(const char *src, size_t n, const char *entry, const char *target) {
    ID3DBlob *code = NULL, *err = NULL;
    HRESULT hr = g_compile(src, n, "guicy.hlsl", NULL, NULL, entry, target, D3DCOMPILE_IEEE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
    if (FAILED(hr)) { printf("gyshader: %s failed: %s\n", entry, err ? (const char *)err->lpVtbl->GetBufferPointer(err) : "?"); exit(2); }
    if (err) err->lpVtbl->Release(err);
    return code;
}
static int g_minmax;                           /* float min / max instructions found in the pixel shader */
static void scan_minmax(ID3DBlob *b, const char *name) {
    ID3DBlob *d = NULL; char *s, *line;
    if (FAILED(g_disasm(b->lpVtbl->GetBufferPointer(b), b->lpVtbl->GetBufferSize(b), 0, NULL, &d))) { printf("gyshader: disassembly failed\n"); exit(2); }
    s = _strdup((const char *)d->lpVtbl->GetBufferPointer(d));
    for (line = strtok(s, "\n"); line; line = strtok(NULL, "\n")) {
        while (*line == ' ') line++;
        while (*line >= '0' && *line <= '9') line++;   /* "  12: min ..." in some versions */
        if (*line == ':') line++;
        while (*line == ' ') line++;
        if ((!strncmp(line, "min", 3) || !strncmp(line, "max", 3)) && (line[3] == ' ' || line[3] == '_')) {
            printf("gyshader: %s has a float %.3s: %s\n", name, line, line); g_minmax++;
        }
    }
    free(s); d->lpVtbl->Release(d);
}
static void emit(const char *name, ID3DBlob *b) {
    ID3DBlob *s = NULL; const unsigned char *p; size_t i, n;
    if (FAILED(g_strip(b->lpVtbl->GetBufferPointer(b), b->lpVtbl->GetBufferSize(b),
                       D3DCOMPILER_STRIP_REFLECTION_DATA | D3DCOMPILER_STRIP_DEBUG_INFO | D3DCOMPILER_STRIP_TEST_BLOBS, &s))) { printf("gyshader: strip failed\n"); exit(2); }
    p = (const unsigned char *)s->lpVtbl->GetBufferPointer(s); n = s->lpVtbl->GetBufferSize(s);
    put("static const unsigned char %s[%u] = {", name, (unsigned)n);
    for (i = 0; i < n; i++) put("%s%u%s", i % 24 ? "" : "\n    ", p[i], i + 1 < n ? "," : "");
    put("\n};\n");
    s->lpVtbl->Release(s);
}
static void layout(ID3DBlob *ps) {
    static const char *want[12] = { "xy0", "xy1", "uv", "ckp", "col0", "col1", "radius", "border", "soft", "a", "b", "c" };
    static const char *macro[12] = { "XY0", "XY1", "UV", "CKP", "COL0", "COL1", "RADIUS", "BORDER", "SOFT", "A", "B", "C" };
    ID3D11ShaderReflection *r = NULL;
    ID3D11ShaderReflectionConstantBuffer *cb;
    ID3D11ShaderReflectionVariable *v;
    ID3D11ShaderReflectionType *t;
    D3D11_SHADER_VARIABLE_DESC vd; D3D11_SHADER_TYPE_DESC td;
    UINT i, k;
    if (FAILED(g_reflect(ps->lpVtbl->GetBufferPointer(ps), ps->lpVtbl->GetBufferSize(ps), &gy_iid_reflection, (void **)&r))) { printf("gyshader: reflection failed\n"); exit(2); }
    cb = r->lpVtbl->GetConstantBufferByName(r, "inst");
    v = cb->lpVtbl->GetVariableByIndex(cb, 0);
    if (FAILED(v->lpVtbl->GetDesc(v, &vd))) { printf("gyshader: no instance struct in the reflection\n"); exit(2); }
    put("#define GY__G1_INST_STRIDE %u\n", vd.Size);
    t = v->lpVtbl->GetType(v);
    t->lpVtbl->GetDesc(t, &td);
    if (td.Members != 12) { printf("gyshader: the instance struct has %u members, not 12\n", td.Members); exit(2); }
    for (i = 0; i < td.Members; i++) {
        ID3D11ShaderReflectionType *m = t->lpVtbl->GetMemberTypeByIndex(t, i);
        D3D11_SHADER_TYPE_DESC md;
        const char *nm = t->lpVtbl->GetMemberTypeName(t, i);
        m->lpVtbl->GetDesc(m, &md);
        for (k = 0; k < 12 && strcmp(nm, want[k]); k++) {}
        if (k == 12) { printf("gyshader: unknown member %s\n", nm); exit(2); }
        put("#define GY__G1_OFF_%s %u\n", macro[k], md.Offset);
    }
    r->lpVtbl->Release(r);
}

int main(int argc, char **argv) {
    char root[MAX_PATH], path[MAX_PATH], *s, *src, *h, *b, *e;
    size_t n, hn;
    int check = argc > 1 && !strcmp(argv[1], "--check");
    HMODULE dc = LoadLibraryExW(L"d3dcompiler_47.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    ID3DBlob *vs, *ps, *vsf, *psk;
    if (!dc) { printf("gyshader: no d3dcompiler_47.dll\n"); return 2; }
    g_compile = (compile_fn)(void *)GetProcAddress(dc, "D3DCompile");
    g_reflect = (reflect_fn)(void *)GetProcAddress(dc, "D3DReflect");
    g_strip = (strip_fn)(void *)GetProcAddress(dc, "D3DStripShader");
    g_disasm = (disasm_fn)(void *)GetProcAddress(dc, "D3DDisassemble");
    if (!g_compile || !g_reflect || !g_strip || !g_disasm) { printf("gyshader: d3dcompiler_47.dll lacks a function\n"); return 2; }
    GetModuleFileNameA(NULL, root, MAX_PATH);
    if ((s = strrchr(root, '\\'))) *s = 0;
    if ((s = strrchr(root, '\\'))) *s = 0;
    snprintf(path, sizeof path, "%s\\shaders\\guicy.hlsl", root);
    if (!(src = read_all(path, &n))) { printf("gyshader: cannot read %s\n", path); return 2; }
    vs = compile(src, n, "vs", "vs_5_0"); ps = compile(src, n, "ps", "ps_5_0");
    vsf = compile(src, n, "vs_full", "vs_5_0"); psk = compile(src, n, "ps_kit", "ps_5_0");
    scan_minmax(ps, "ps"); scan_minmax(psk, "ps_kit");
    put("/* GY__SHADERS BEGIN (tools/gyshader.c writes this) */\n");
    layout(ps);
    emit("gy__g1_vs", vs); emit("gy__g1_ps", ps); emit("gy__g1_vs_full", vsf); emit("gy__g1_ps_kit", psk);
    put("/* GY__SHADERS END */");
    snprintf(path, sizeof path, "%s\\guicy.h", root);
    if (!(h = read_all(path, &hn))) { printf("gyshader: cannot read %s\n", path); return 2; }
    b = strstr(h, "/* GY__SHADERS BEGIN"); e = b ? strstr(b, "/* GY__SHADERS END */") : NULL;
    if (!b || !e) { printf("gyshader: no GY__SHADERS markers in guicy.h\n"); return 2; }
    e += strlen("/* GY__SHADERS END */");
    if (check) {
        size_t i, j, k = 0, m = 0;   /* compared without CR: git may check guicy.h out with LF or CRLF */
        int same;
        for (i = 0; i < (size_t)(e - b); i++) if (b[i] != 13) b[k++] = b[i];
        for (j = 0; j < g_len; j++) if (g_out[j] != 13) g_out[m++] = g_out[j];
        same = k == m && !memcmp(b, g_out, k);
        printf("gyshader --check: the bytes in guicy.h %s shaders/guicy.hlsl; %d float min/max in the pixel shaders\n",
               same ? "equal" : "DIFFER from", g_minmax);
        return !same || g_minmax;
    }
    {   FILE *f = fopen(path, "wb");
        if (!f) { printf("gyshader: cannot write %s\n", path); return 2; }
        fwrite(h, 1, (size_t)(b - h), f); fwrite(g_out, 1, g_len, f); fwrite(e, 1, hn - (size_t)(e - h), f);
        fclose(f);
    }
    printf("gyshader: wrote %u bytes of shader block into guicy.h (%d float min/max)\n", (unsigned)g_len, g_minmax);
    return g_minmax != 0;
}
