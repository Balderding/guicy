// guicy.hlsl - the shaders of GUICy's GPU renderer (G1, plans/g1.md 2.3).
//
// tools/gyshader.c compiles this file (vs_5_0 / ps_5_0, IEEE strictness, optimisation level 3),
// reads the instance struct's layout from the reflection, strips it, and writes the bytes into
// guicy.h between the GY__SHADERS markers. guicy.h never compiles HLSL itself.
//
// The rule: every pixel is the CPU's pixel. So the pixel shader redoes exactly the CPU's maths of
// guicy.h (gy__box_cov, gy__box_px, gy__box_mix, gy__draw_box_cpu's regions, gy__seg_dist2,
// gy__line_px, gy__draw_image_cpu, gy__scale, gy__over by the blend state), with every float
// `precise` and min/max/clamp written as the CPU writes them, with compares (the HLSL intrinsics
// return the non-NaN operand; the CPU's compares let a NaN through). Division and square root go
// through the exact kit below, which turns the hardware's result (D3D11 allows 2.5 ULP for a
// division and an rsq-based square root) into the correctly rounded one the CPU's divss / sqrtss give.

struct I {                       // gy__inst, 48 bytes, field for field
    uint xy0;                    // x0 (int16, low half), y0 (int16, high half)
    uint xy1;                    // x1, y1
    uint uv;                     // u (low), v (high)
    uint ckp;                    // clip (low 16), kind (byte 2), page (byte 3)
    uint col0;
    uint col1;
    float radius;
    float border;
    float soft;
    uint a;
    uint b;
    uint c;
};

StructuredBuffer<I> inst : register(t0);
StructuredBuffer<int4> clips : register(t1);
Texture2DArray<uint> atlas : register(t2);   // the glyph atlas, R8_UINT, one slice per page
ByteAddressBuffer fdata : register(t3);      // this frame: image maps and polygon masks
ByteAddressBuffer imgs : register(t4);       // the images' pixels (premultiplied BGRA words)
StructuredBuffer<uint2> kitin : register(t5);   // the exact kit's test inputs (a, b bits)

cbuffer F : register(b0) {
    float2 ndc;                  // 2 / w, 2 / h
    uint2 fsize;                 // w, h
    int4 test;                   // x: the kit's start bias in ULP (tests); y: the kit target's width
};

#define K_BOX 1
#define K_GLYPH 2
#define K_LINE 3
#define K_IMAGE 4
#define K_MASK 5
#define K_CLEAR 6                // internal: theme.bg over the zero clear (2.4 step 7)
#define K_TBLEND 7               // internal: the start-up blend check (2.3 part 2)

struct V {
    float4 pos : SV_Position;
    nointerpolation uint id : ID;
};

// sign-extending unpack of the int16 pairs
int lo16(uint r) { return asint(r << 16) >> 16; }
int hi16(uint r) { return asint(r) >> 16; }

V vs(uint v : SV_VertexID, uint i : SV_InstanceID) {
    I k = inst[i];
    V o;
    int x0 = lo16(k.xy0), y0 = hi16(k.xy0), x1 = lo16(k.xy1), y1 = hi16(k.xy1);
    uint kind = (k.ckp >> 16) & 255;
    if (kind < K_CLEAR) {
        int4 c = clips[k.ckp & 0xFFFF];
        x0 = max(x0, c.x); y0 = max(y0, c.y); x1 = min(x1, c.x + c.z); y1 = min(y1, c.y + c.w);
    }
    x0 = max(x0, 0); y0 = max(y0, 0); x1 = min(x1, (int)fsize.x); y1 = min(y1, (int)fsize.y);
    if (x1 <= x0 || y1 <= y0) { x1 = x0; y1 = y0; }
    float px = (float)((v & 1) ? x1 : x0), py = (float)((v & 2) ? y1 : y0);
    o.pos = float4(px * ndc.x - 1.0f, 1.0f - py * ndc.y, 0.0f, 1.0f);
    o.id = i;
    return o;
}

// --- the CPU's float helpers, with compares ----------------------------------------------------
// fxc turns a compare-select of floats into min / max even under `precise` (gyshader's scan found
// 29), and those return the non-NaN operand. So the compare's mask picks the bits: and / or of uints,
// which nothing turns into min / max. The result is the CPU's, NaN included.
float gy_sel(bool c, precise float a, precise float b) { uint m = c ? 0xFFFFFFFFu : 0u; return asfloat((asuint(a) & m) | (asuint(b) & ~m)); }
float gy_minf(precise float a, precise float b) { return gy_sel(a < b, a, b); }
float gy_maxf(precise float a, precise float b) { return gy_sel(a > b, a, b); }
float gy_clampf(precise float v, precise float lo, precise float hi) { return gy_sel(v < lo, lo, gy_sel(v > hi, hi, v)); }
float gy_absf(precise float a) { return gy_sel(a < 0, -a, a); }

// --- the exact kit -----------------------------------------------------------------------------
// two_sum and two_prod (Veltkamp split) are exact under round-to-nearest +, -, *, which D3D11 requires.
void two_sum(precise float a, precise float b, out precise float s, out precise float e) {
    s = a + b;
    precise float bb = s - a;
    e = (a - (s - bb)) + (b - bb);
}
void split(precise float a, out precise float hi, out precise float lo) {
    precise float c = 4097.0f * a;
    hi = c - (c - a);
    lo = a - hi;
}
void two_prod(precise float a, precise float b, out precise float p, out precise float e) {
    precise float ah, al, bh, bl;
    p = a * b;
    split(a, ah, al); split(b, bh, bl);
    e = ((ah * bh - p) + ah * bl + al * bh) + al * bl;
}
// the sign of t0 + t1 + ... exactly: Shewchuk's grow-expansion keeps a non-overlapping expansion in
// increasing magnitude, whose sign is the sign of its largest non-zero term
int sign_of(precise float t[5], uint n) {
    precise float e[5];
    uint m = 1, i, j;
    e[0] = t[0]; e[1] = 0; e[2] = 0; e[3] = 0; e[4] = 0;
    [unroll] for (i = 1; i < 5; i++) {
        if (i < n) {
            precise float q = t[i], h;
            [unroll] for (j = 0; j < 4; j++) {
                if (j < m) { precise float s; two_sum(q, e[j], s, h); e[j] = h; q = s; }
            }
            e[m] = q; m++;
        }
    }
    int sg = 0;
    [unroll] for (i = 0; i < 5; i++) if (i < m && e[i] != 0) sg = e[i] > 0 ? 1 : -1;
    return sg;
}
float next_up(precise float q) { return asfloat(asuint(q) + 1); }
float next_down(precise float q) { return asfloat(asuint(q) - 1); }
bool special(precise float a) { return (asuint(a) & 0x7F800000) == 0x7F800000; }   // NaN or infinity

// a / b rounded to nearest, as divss: up to 3 one-ULP steps from the hardware's result. The result is
// kept as bits: the special cases give the x86 answers bit for bit (the default NaN 0xFFC00000, a NaN
// operand quieted, signed zeros), which a float move on some devices would not keep (WARP drops -0).
uint gy_div_bits(precise float a, precise float b) {
    uint ua = asuint(a), ub = asuint(b), sg = (ua ^ ub) & 0x80000000;
    bool za = (ua & 0x7FFFFFFF) == 0, zb = (ub & 0x7FFFFFFF) == 0;
    if ((ua & 0x7FFFFFFF) > 0x7F800000) return ua | 0x00400000;         // a NaN: a, quieted
    if ((ub & 0x7FFFFFFF) > 0x7F800000) return ub | 0x00400000;
    if (special(a) || special(b) || za || zb) {
        if ((za && zb) || (special(a) && special(b))) return 0xFFC00000;  // 0/0, inf/inf: the default NaN
        if (special(a) || zb) return sg | 0x7F800000;                     // inf / b, a / 0
        return sg;                                                        // 0 / b, a / inf
    }
    precise float A = asfloat(ua & 0x7FFFFFFF), B = asfloat(ub & 0x7FFFFFFF);
    precise float Q = A / B;
    // tests only (test.x != 0): a second pass from the corrected result moved test.x ULP, which proves
    // the 3-step reach on a device whose own start is already off (this 4090's division is)
    [loop] for (uint pk = 0; pk < (test.x != 0 ? 2u : 1u); pk++) {
    if (pk) Q = asfloat(asuint(Q) + test.x);
    [loop] for (uint it = 0; it < 3; it++) {
        precise float p, e, t[5];
        two_prod(Q, B, p, e);
        precise float qn = next_up(Q), hu = (qn - Q) * 0.5f;
        t[0] = A; t[1] = -p; t[2] = -e; t[3] = -(hu * B); t[4] = 0;
        if (sign_of(t, 4) > 0) { Q = qn; continue; }          // above the upper midpoint
        precise float ql = next_down(Q), hl = (ql - Q) * 0.5f;
        t[3] = -(hl * B);
        if (sign_of(t, 4) < 0) { Q = ql; continue; }          // below the lower midpoint
        break;
    }
    }
    return asuint(Q) | sg;
}
float gy_div_rn(precise float a, precise float b) { return asfloat(gy_div_bits(a, b)); }

// sqrt(a) rounded to nearest, as sqrtss
uint gy_sqrt_bits(precise float a) {
    uint ua = asuint(a);
    if ((ua & 0x7FFFFFFF) > 0x7F800000) return ua | 0x00400000;         // NaN, quieted
    if ((ua & 0x7FFFFFFF) == 0 || ua == 0x7F800000) return ua;           // +-0, +inf
    if (ua & 0x80000000) return 0xFFC00000;                               // negative: the default NaN
    precise float Q = sqrt(a);
    [loop] for (uint pk = 0; pk < (test.x != 0 ? 2u : 1u); pk++) {
    if (pk) Q = asfloat(asuint(Q) + test.x);
    [loop] for (uint it = 0; it < 3; it++) {
        precise float p, e, t[5];
        two_prod(Q, Q, p, e);
        precise float qn = next_up(Q), hu = (qn - Q) * 0.5f;   // A - (Q + h)^2 = A - Q^2 - 2Qh - h^2
        t[0] = a; t[1] = -p; t[2] = -e; t[3] = -(Q * (qn - Q)); t[4] = -(hu * hu);
        if (sign_of(t, 5) > 0) { Q = qn; continue; }
        precise float ql = next_down(Q), hl = (ql - Q) * 0.5f;
        t[3] = -(Q * (ql - Q)); t[4] = -(hl * hl);
        if (sign_of(t, 5) < 0) { Q = ql; continue; }
        break;
    }
    }
    return asuint(Q);
}
float gy_sqrt_rn(precise float a) { return asfloat(gy_sqrt_bits(a)); }

// --- colour maths, as the CPU's (all uint) -------------------------------------------------------
uint div255(uint x) { x += 128; return (x + (x >> 8)) >> 8; }
uint gy_scale(uint c, uint k) {
    return div255((c & 255) * k) | div255(((c >> 8) & 255) * k) << 8
         | div255(((c >> 16) & 255) * k) << 16 | div255((c >> 24) * k) << 24;
}

// --- BOX -------------------------------------------------------------------------------------------
uint box_cov(precise float px, precise float py, precise float cx, precise float cy, precise float hx, precise float hy, precise float r) {
    if (hx <= 0 || hy <= 0) return 0;
    r = gy_minf(r, gy_minf(hx, hy));
    precise float qx = gy_absf(px - cx) - (hx - r);
    precise float qy = gy_absf(py - cy) - (hy - r);
    precise float ox = gy_maxf(qx, 0), oy = gy_maxf(qy, 0);
    precise float d = gy_sqrt_rn(ox * ox + oy * oy) + gy_minf(gy_maxf(qx, qy), 0) - r;
    d = 0.5f - d;
    return d <= 0 ? 0 : d >= 1 ? 255 : (uint)(d * 255.0f + 0.5f);
}
uint box_mix(I k, uint co, uint ci) {
    if (k.border <= 0) return gy_scale(k.col0, co);
    uint s = gy_scale(k.col0, ci);
    if (co > ci) {
        uint b = gy_scale(k.col1, co - ci), o = 0;
        [unroll] for (uint sh = 0; sh < 32; sh += 8) o |= (uint)min((int)(((s >> sh) & 255) + ((b >> sh) & 255)), 255) << sh;
        s = o;
    }
    return s;
}
uint box_px(I k, precise float px, precise float py, precise float cx, precise float cy, precise float hx, precise float hy) {
    uint cov[2] = { 0, 0 };                    // the box (co), then the inside of its border (ci): one inlined kit
    [loop] for (uint j = 0; j < (k.border > 0 ? 2u : 1u); j++) {
        precise float bh = j ? k.border : 0, r = j ? gy_maxf(k.radius - k.border, 0) : k.radius;
        cov[j] = box_cov(px, py, cx, cy, hx - bh, hy - bh, r);
    }
    return box_mix(k, cov[0], cov[1]);
}
// gy__draw_box_cpu's points: middle rows reuse one row at the centre line, band rows' middle span is
// one value at the centre column, the middle rows' span is col0
uint box(I k, int x, int y) {
    int x0 = lo16(k.xy0), y0 = hi16(k.xy0), x1 = lo16(k.xy1), y1 = hi16(k.xy1);
    if (k.radius <= 0 && k.border <= 0) return k.col0;
    precise float cx = (float)(x0 + x1) * 0.5f, cy = (float)(y0 + y1) * 0.5f;
    precise float hx = (float)(x1 - x0) * 0.5f, hy = (float)(y1 - y0) * 0.5f;
    int band = (int)(gy_maxf(k.radius, k.border) + 1.0f);
    int cw = (int)(k.radius + k.border) + 3;
    if (2 * cw >= x1 - x0) cw = x1 - x0;
    bool corner = x < x0 + cw || x >= x1 - cw;
    bool middle = y >= y0 + band && y < y1 - band;
    precise float fx = (float)x + 0.5f, fy = (float)y + 0.5f;
    if (middle && !corner) return k.col0;
    // middle rows: (x + 0.5, cy); band rows: (x + 0.5, y + 0.5) in the corner columns, (cx, y + 0.5) between
    return box_px(k, corner ? fx : cx, middle ? cy : fy, cx, cy, hx, hy);
}

// --- LINE: gy__line_px, every pixel of the quad (outside the CPU's band d2 >= R*R anyway) --------
float seg_dist2(precise float px, precise float py, precise float ax, precise float ay, precise float bx, precise float by) {
    precise float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    precise float t = gy_div_rn(wx * vx + wy * vy, vx * vx + vy * vy);
    t = gy_maxf(0, gy_minf(1, t));
    wx -= vx * t; wy -= vy * t;
    return wx * wx + wy * wy;
}
uint line_kind(I k, int x, int y) {
    precise float ax = k.border, ay = k.soft, bx = asfloat(k.a), by = asfloat(k.b), hw = k.radius;
    precise float R = hw + 0.5f, R2 = R * R;
    precise float d2 = seg_dist2((float)x + 0.5f, (float)y + 0.5f, ax, ay, bx, by);
    if (d2 >= R2) return 0;
    precise float cov = gy_clampf(hw + 0.5f - gy_sqrt_rn(d2), 0, 1);
    if (cov > 0) return gy_scale(k.col0, (uint)(cov * 255.0f + 0.5f));
    return 0;
}

// --- IMAGE: the CPU's source indexes and weights come in the frame's image map ---------------------
// GPU copy of an IMAGE instance: a = first word of the image in imgs, b = map offset (words) in fdata,
// radius = the image's width (uint bits), border = the map's column count (uint bits), u, v = the map's
// first column and row; c bit 0 = smooth
uint image(I k, int x, int y) {
    uint imw = asuint(k.radius), ncol = asuint(k.border);
    uint xs = k.uv & 0xFFFF, ys = k.uv >> 16;
    uint cm = k.b + 2 * ((uint)x - xs), rm = k.b + 2 * ncol + 2 * ((uint)y - ys);
    uint c0 = fdata.Load(cm * 4), c1 = fdata.Load(cm * 4 + 4), r0 = fdata.Load(rm * 4), r1 = fdata.Load(rm * 4 + 4);
    if (!(k.c & 1)) return imgs.Load((k.a + r0 * imw + c0) * 4);
    uint sx0 = c0 & 0xFFFF, sx1 = c0 >> 16, wx = c1, sy0 = r0 & 0xFFFF, sy1 = r0 >> 16, wy = r1;
    uint a = imgs.Load((k.a + sy0 * imw + sx0) * 4), b = imgs.Load((k.a + sy0 * imw + sx1) * 4);
    uint c = imgs.Load((k.a + sy1 * imw + sx0) * 4), d = imgs.Load((k.a + sy1 * imw + sx1) * 4);
    uint ix = 256 - wx, iy = 256 - wy, o = 0;
    [unroll] for (uint sh = 0; sh < 32; sh += 8) {
        uint t = ((a >> sh) & 255) * ix + ((b >> sh) & 255) * wx, u = ((c >> sh) & 255) * ix + ((d >> sh) & 255) * wx;
        o |= (((t * iy + u * wy + 0x8000) >> 16) & 255) << sh;
    }
    return o;
}

// --- the start-up blend check's source (gy__g1_selftest part 2): the same hash on the CPU ---------
uint tb_hash(uint x, uint y, uint ch) {
    uint h = x * 0x9E3779B1u ^ y * 0x85EBCA77u ^ ch * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h;
}
uint tblend(int x, int y) {
    if (y < 256) {
        uint a = (uint)y, blk = (uint)x >> 8, o = a << 24;
        [unroll] for (uint ch = 0; ch < 3; ch++) {
            uint c = blk == 0 ? a : blk == 1 ? a >> 1 : blk == 2 ? 0 : tb_hash((uint)x, (uint)y, ch) % (a + 1);
            o |= c << (8 * ch);
        }
        return o;
    }
    if (x < 256) return 0xFF000000u | (uint)x | (((uint)x + 64) & 255) << 8 | (((uint)x + 128) & 255) << 16;
    return 0;
}

float4 ps(V i) : SV_Target {
    I k = inst[i.id];
    int x = (int)i.pos.x, y = (int)i.pos.y;
    uint kind = (k.ckp >> 16) & 255, c = 0;
    if (kind == K_BOX) c = box(k, x, y);
    else if (kind == K_GLYPH) {
        uint cov = atlas.Load(int4((int)(k.uv & 0xFFFF) + x - lo16(k.xy0), (int)(k.uv >> 16) + y - hi16(k.xy0), (int)(k.ckp >> 24), 0));
        c = gy_scale(k.col0, cov);
    } else if (kind == K_LINE) c = line_kind(k, x, y);
    else if (kind == K_IMAGE) c = image(k, x, y);
    else if (kind == K_MASK) {
        uint at = k.a + (uint)((y - hi16(k.xy0)) * (lo16(k.xy1) - lo16(k.xy0)) + (x - lo16(k.xy0)));
        uint cov = (fdata.Load(at & ~3u) >> ((at & 3) * 8)) & 255;
        c = gy_scale(k.col0, cov);
    } else if (kind == K_CLEAR) c = k.col0;
    else if (kind == K_TBLEND) c = tblend(x, y);
    // premultiplied BGRA word -> RGBA; blended ONE, INV_SRC_ALPHA as gy__over
    return float4((float)((c >> 16) & 255), (float)((c >> 8) & 255), (float)(c & 255), (float)(c >> 24)) * (1.0f / 255.0f);
}

// the exact kit on its own (the start-up check, part 1, and the g1_exact_kit test): pixel n reads
// input n and writes the bits of a / b and sqrt(a)
uint2 ps_kit(float4 pos : SV_Position) : SV_Target {
    uint n = (uint)pos.y * (uint)test.y + (uint)pos.x;
    uint2 ab = kitin[n];
    return uint2(gy_div_bits(asfloat(ab.x), asfloat(ab.y)), gy_sqrt_bits(asfloat(ab.x)));
}

// the kit pass's vertex shader: one quad over the whole target, no instance
float4 vs_full(uint v : SV_VertexID) : SV_Position {
    return float4((v & 1) ? 1.0f : -1.0f, (v & 2) ? -1.0f : 1.0f, 0.0f, 1.0f);
}
