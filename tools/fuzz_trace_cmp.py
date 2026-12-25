"""Compare two l1_fuzz traces (gytest --no-more --trace l1_fuzz), g2.md 4.1.

STATUS: one-off (G2 milestone, with l1_trace.patch; done). Not run by tools/gate.py; kept for the record.

    python tools/fuzz_trace_cmp.py OLD_TRACE NEW_TRACE

Each trace line is "<event> <generator state before it> <the saved line before it>". The saver writes
gy2:v<n>: in front of the line since G2, so that prefix is stripped from both traces before comparing.
The rule: the first difference, if any, is in the line after an event that loaded "garbage(" (the one
line the old loader emptied the layout for and G2 keeps it), and there is none before the first such
event. The generator states must agree everywhere (the draws never depend on the layout).
Exit code 0 when the rule holds.
"""
import re, sys

LINES = ["H0.300([Side],[Main|Log])", "V0.500([Log],H0.700([Main],[Side]))", "[Side|Main|Log]", "H0.9([Main],[Log])", "garbage("]


def rand(s):
    s = (s * 1103515245 + 12345) & 0xFFFFFFFF
    return s, s >> 16


def event(rng):
    """what l1_fuzz's event does, replayed from the generator state before it"""
    s, v = rand(rng)
    r = v % 100
    if r < 50: return "key"
    if r < 75: return "drag"
    if r < 82:
        s, v = rand(s)
        return "load " + LINES[v % 5]
    if r < 86: return "reset key"
    if r < 94: return "resize"
    return "open"


def read(path):
    out = []
    for ln in open(path, encoding="utf-8", errors="replace"):
        ln = ln.rstrip("\r\n")
        parts = ln.split(" ", 2)
        if len(parts) < 2: continue
        line = parts[2] if len(parts) > 2 else ""
        out.append((int(parts[0]), int(parts[1]), re.sub(r"^gy2:v\d+:", "", line)))
    return out


def main():
    if len(sys.argv) != 3:
        print(__doc__); return 2
    a, b = read(sys.argv[1]), read(sys.argv[2])
    if len(a) != len(b) or not a:
        print("FAIL the traces have %d and %d events" % (len(a), len(b))); return 1
    for (ia, ra, _), (ib, rb, _) in zip(a, b):
        if ia != ib or ra != rb:
            print("FAIL event %d: the generator states differ (%d, %d)" % (ia, ra, rb)); return 1
    garbage = [i for i, (_, rng, _) in enumerate(a) if event(rng) == "load garbage("]
    first = next((k for k in range(len(a)) if a[k][2] != b[k][2]), None)
    print("%d events, %d loads of garbage( (the first at event %s)" % (len(a), len(garbage), garbage[0] if garbage else "-"))
    if first is None:
        print("PASS no difference: the two runs saved the same line after every event")
        return 0
    cause = first - 1                          # record k holds the line before event k, so event k - 1 made it
    what = event(a[cause][1]) if cause >= 0 else "the start"
    print("the first difference is in the line before event %d, made by event %d (%s)" % (first, cause, what))
    print("  old: %s\n  new: %s" % (a[first][2], b[first][2]))
    if what != "load garbage(" or (garbage and cause < garbage[0]):
        print("FAIL the first difference does not come from a garbage( load"); return 1
    print("PASS the first difference comes from loading garbage( (event %d)" % cause)
    return 0


if __name__ == "__main__":
    sys.exit(main())
