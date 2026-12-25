"""gen_srgb.py - T5's sRGB byte -> linear table for guicy.h (gy__srgb_lin), 0..65535, the exact sRGB formula, rounded.

STATUS: one-off (its table is already in guicy.h (gy__srgb_lin); rerun only to rebuild it). Not run by tools/gate.py; kept for the record.

    python -I tools/gen_srgb.py     prints the C initialiser (16 values a line)
"""
def lin(i):
    c = i / 255.0
    v = c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return int(v * 65535 + 0.5)

vals = [lin(i) for i in range(256)]
for k in range(0, 256, 16):
    print('    ' + ', '.join('%d' % v for v in vals[k:k + 16]) + (',' if k < 240 else ''))
