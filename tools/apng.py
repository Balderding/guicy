"""apng.py PREFIX OUT.png [MS]: join demo --shot +move frames (PREFIX-NNN.png, PREFIX.txt) into one animated PNG.

Standard library only. Each frame gets the mouse pointer drawn where PREFIX.txt says it was (an arrow; filled
while a button is held). Identical frames in a row become one longer frame; every other frame stores only the
rectangle that changed (APNG sub-frames), so the file stays small. MS is the time per frame (default 40 ms).
"""
import struct, sys, zlib

ARROW = [  # 12 x 19: '#' outline, '.' fill
    "#           ", "##          ", "#.#         ", "#..#        ", "#...#       ", "#....#      ",
    "#.....#     ", "#......#    ", "#.......#   ", "#........#  ", "#.........# ", "#......#####",
    "#...#..#    ", "#..# #..#   ", "#.#  #..#   ", "##    #..#  ", "#     #..#  ", "       #..# ", "       ###  ",
]


def chunks(b):
    i = 8
    while i < len(b):
        n, = struct.unpack('>I', b[i:i + 4])
        yield b[i + 4:i + 8], b[i + 8:i + 8 + n]
        i += 12 + n


def read_png(path):
    """RGBA8 or RGB8, non-interlaced: returns (w, h, rows of bytes as RGB)."""
    b = open(path, 'rb').read()
    idat, head = b'', None
    for t, d in chunks(b):
        if t == b'IHDR':
            head = d
        elif t == b'IDAT':
            idat += d
    w, h, depth, ctype = struct.unpack('>IIBB', head[:10])
    if depth != 8 or ctype not in (2, 6) or head[12] != 0:
        sys.exit('apng: %s: only 8-bit RGB/RGBA, not interlaced' % path)
    bpp = 3 if ctype == 2 else 4
    raw = zlib.decompress(idat)
    stride = w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        cur = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in (range(stride) if f else ()):
            a = cur[x - bpp] if x >= bpp else 0
            up = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1:
                cur[x] = (cur[x] + a) & 255
            elif f == 2:
                cur[x] = (cur[x] + up) & 255
            elif f == 3:
                cur[x] = (cur[x] + ((a + up) >> 1)) & 255
            elif f == 4:
                p = a + up - c
                pa, pb, pc = abs(p - a), abs(p - up), abs(p - c)
                cur[x] = (cur[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        prev = cur
        if bpp == 4:
            del cur[3::4]
        rows.append(cur)
    return w, h, rows


def draw_arrow(rows, w, h, mx, my, held):
    if mx < 0 or my < 0:
        return
    for dy, line in enumerate(ARROW):
        y = my + dy
        if y >= h:
            break
        for dx, ch in enumerate(line):
            x = mx + dx
            if ch == ' ' or x >= w:
                continue
            col = (0, 0, 0) if ch == '#' else ((255, 214, 64) if held else (255, 255, 255))
            rows[y][x * 3:x * 3 + 3] = bytes(col)


def ch(t, d):
    return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    prefix, out = sys.argv[1], sys.argv[2]
    ms = int(sys.argv[3]) if len(sys.argv) > 3 else 40
    ptr = [tuple(int(v) for v in ln.split()) for ln in open(prefix + '.txt') if ln.strip()]
    frames = []  # [rows, n_ticks]
    w = h = None
    for i, (mx, my, held) in enumerate(ptr):
        fw, fh, rows = read_png('%s-%03d.png' % (prefix, i))
        if w is None:
            w, h = fw, fh
        draw_arrow(rows, w, h, mx, my, held)
        if frames and frames[-1][0] == rows:
            frames[-1][1] += 1
        else:
            frames.append([rows, 1])
    frames[-1][1] += 40  # rest on the last picture before the loop starts again
    out_b = [b'\x89PNG\r\n\x1a\n', ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)),
             ch(b'acTL', struct.pack('>II', len(frames), 0))]
    seq, prev = 0, None
    for k, (rows, n) in enumerate(frames):
        if prev is None:
            x0, y0, x1, y1 = 0, 0, w, h
        else:
            ys = [y for y in range(h) if rows[y] != prev[y]] or [0]
            y0, y1 = ys[0], ys[-1] + 1
            x0, x1 = w, 0
            for y in range(y0, y1):
                a, b = rows[y], prev[y]
                if a == b:
                    continue
                l = 0
                while a[l] == b[l]:
                    l += 1
                r = len(a) - 1
                while a[r] == b[r]:
                    r -= 1
                x0, x1 = min(x0, l // 3), max(x1, r // 3 + 1)
            if x1 <= x0:
                x0, x1 = 0, 1
        data = zlib.compress(b''.join(b'\x00' + bytes(rows[y][x0 * 3:x1 * 3]) for y in range(y0, y1)), 9)
        num, den = n * ms, 1000
        while num > 65535:                     # a long still stretch: the delay is a 16-bit fraction, so coarser units
            num, den = (num + 5) // 10, den // 10
        out_b.append(ch(b'fcTL', struct.pack('>IIIIIHHBB', seq, x1 - x0, y1 - y0, x0, y0, num, max(den, 1), 0, 0)))
        seq += 1
        if k == 0:
            out_b.append(ch(b'IDAT', data))
        else:
            out_b.append(ch(b'fdAT', struct.pack('>I', seq) + data))
            seq += 1
        prev = rows
    out_b.append(ch(b'IEND', b''))
    open(out, 'wb').write(b''.join(out_b))
    print('apng: %d frames (%d shots), %d x %d, %.0f kB' % (len(frames), len(ptr), w, h, sum(map(len, out_b)) / 1000))


if __name__ == '__main__':
    main()
