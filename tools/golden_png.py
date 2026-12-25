"""golden_png.py [NAME ...] [--sheet]: PNG copies of gytest's pictures, for people to look at.

    python -I tools/golden_png.py              work/out/*.bmp -> tests/golden/*.png
    python -I tools/golden_png.py v1_edit      only work/out/v1_edit.bmp
    python -I tools/golden_png.py --sheet      also one contact sheet, work/out/sheet.png (the pictures one under another)

The hashes in tests/golden/hashes.txt are what the tests check; the PNGs are only for eyes (README pictures and the
cheat sheet, tools/cheatsheet.py, use some of them). Standard library only: it reads the 24- and 32-bit BMPs that
gy_shot writes and writes plain RGB PNGs (the same bytes for the same picture on every run).
"""
import glob, os, struct, sys, zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "work", "out")
DST = os.path.join(ROOT, "tests", "golden")


def read_bmp(path):
    """(w, h, rows): rows top to bottom, each w*3 bytes of R, G, B."""
    b = open(path, "rb").read()
    if b[:2] != b"BM":
        raise ValueError(path + ": not a BMP")
    off, = struct.unpack_from("<I", b, 10)
    w, h, _, bpp, comp = struct.unpack_from("<iiHHI", b, 18)
    if bpp not in (24, 32) or comp not in (0, 3):
        raise ValueError("%s: %d bits a pixel, compression %d (only 24 or 32 bits, uncompressed)" % (path, bpp, comp))
    n = bpp // 8
    stride = (w * n + 3) & ~3
    rows = []
    for y in range(abs(h)):
        s = off + (abs(h) - 1 - y if h > 0 else y) * stride   # h > 0: stored bottom up
        px = b[s:s + w * n]
        row = bytearray(w * 3)
        row[0::3] = px[2::n]
        row[1::3] = px[1::n]
        row[2::3] = px[0::n]
        rows.append(bytes(row))
    return w, abs(h), rows


def write_png(path, w, h, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + r for r in rows)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    names = [a for a in sys.argv[1:] if not a.startswith("--")]
    files = [os.path.join(SRC, n + ".bmp") for n in names] if names else sorted(glob.glob(os.path.join(SRC, "*.bmp")))
    if not files:
        print("golden_png: no pictures in " + SRC + " (run build\\gytest.exe first)")
        return 1
    os.makedirs(DST, exist_ok=True)
    ims = []
    for f in files:
        w, h, rows = read_bmp(f)
        name = os.path.splitext(os.path.basename(f))[0]
        write_png(os.path.join(DST, name + ".png"), w, h, rows)
        ims.append((w, h, rows))
        print("png", name, (w, h))
    if "--sheet" in sys.argv:
        W = max(w for w, _, _ in ims)
        gap = [b"\x5a" * (W * 3)] * 4                      # 4 grey rows between pictures
        out = []
        for w, h, rows in ims:
            out += [r + b"\x5a" * ((W - w) * 3) for r in rows] + gap
        write_png(os.path.join(SRC, "sheet.png"), W, len(out), out)
        print("sheet", (W, len(out)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
