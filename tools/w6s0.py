"""w6s0.py - W6's S0 measurement (plans/w6.md "S0 (2026-11-30)"). Spike branch spike/w6-s0 only.

STATUS: one-off (the W6 S0 spike; its results are in bench/w6s0-results.txt). Not run by tools/gate.py; kept for the record.

    python -I tools/low.py tools\\w6s0_build.cmd           build (work\\s0\\*.exe, the size table)
    python -I tools/low.py python -I tools/w6s0.py [ROUNDS]   run (default 9 rounds), hidden, below normal
    ... w6s0.py ROUNDS _a                                  only the gystress pairs, the aligned layout control

Every exe is off screen (gy_offscreen), with no window and no console (CREATE_NO_WINDOW); low.py makes this
script and every child below normal priority. Each round runs, in an order rotated per round:
  - w6s0_S / w6s0_P (default and full): the switch cost, the frame pair with two switches, the single frame;
    each exe prints 15 run medians of 200 repetitions; a round's value is the median of its 15.
  - gystress_base / gystress_P (default and full), scenes typical, buttons and input: the per-frame judges
    (hover, typing, full redraw at 1920x1080; 1,000 buttons; speed's SPEEDGATE scenes).
Prints, per case: the median of the rounds and their spread (min-max), and P against base in percent.
"""
import os, statistics, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "work", "s0")
NO_WINDOW = 0x08000000
ROWS = [  # (section start, row start, short name)
    ("### 1. Typical app screen, 1920x1080", "| hover over one button", "typical 1080p: hover"),
    ("### 1. Typical app screen, 1920x1080", "| typing one char", "typical 1080p: typing"),
    ("### 1. Typical app screen, 1920x1080", "| full redraw, warm", "typical 1080p: full redraw"),
    ("### 1. Typical app screen, 1920x1080", "| unchanged frame", "typical 1080p: unchanged"),
    ("### 3b.", "| 1,000 visible, unchanged", "1,000 buttons: unchanged"),
    ("### 3b.", "| 1,000 visible, hover", "1,000 buttons: hover"),
    ("### 3b.", "| 1,000 visible, full redraw", "1,000 buttons: full redraw"),
]
GATE = {1: "1,000 buttons", 2: "1,000 stateful + gy_hovered", 3: "8 tiles, 2 stacks, zoomed", 4: "demo hover on/off"}


def run(exe, args=()):
    p = subprocess.run([os.path.join(OUT, exe)] + list(args), cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       creationflags=NO_WINDOW)
    return p.stdout.decode("utf-8", "replace").splitlines()


def parse_s0(lines, acc):
    for ln in lines:
        f = ln.split()
        if len(f) < 4 or f[0] != "W6S0":
            continue
        if f[1] == "info":
            acc.setdefault("info", set()).add(" ".join(f[2:]))
            continue
        cas, var = f[1], f[2]
        i = f.index("cyc")
        ns = [float(x) for x in f[4:i]]
        cy = [float(x) for x in f[i + 1:]]
        acc.setdefault((cas, var), []).append((statistics.median(ns), statistics.median(cy)))


def parse_stress(lines, acc):
    sec = ""
    for ln in lines:
        if ln.startswith("### "):
            sec = ln
        for s, r, name in ROWS:
            if sec.startswith(s) and ln.startswith(r):
                acc.setdefault(name, []).append(float(ln.split("|")[3]))   # median ms, the whole frame
        if ln.startswith("SPEEDGATE "):
            _, k, m, ui, end = ln.split()
            acc.setdefault("gate %d %s: %s" % (int(k), "move" if int(m) else "plain", GATE[int(k)]), []).append(float(ui) + float(end))


def spread(v):
    return statistics.median(v), min(v), max(v)


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 9
    suf = sys.argv[2] if len(sys.argv) > 2 else ""
    s0 = {"default": {}, "full": {}}
    st = {}
    jobs = [("s0", "default", "w6s0_S.exe"), ("s0", "default", "w6s0_P.exe"), ("s0", "full", "w6s0_S_full.exe"),
            ("s0", "full", "w6s0_P_full.exe"),
            ("st", ("default", "base"), "gystress_base.exe"), ("st", ("default", "P"), "gystress_P.exe"),
            ("st", ("full", "base"), "gystress_base_full.exe"), ("st", ("full", "P"), "gystress_P_full.exe")]
    if suf == "_aa":  # the W6 gate with its A/A noise pair (MCP 2026-12-03)
        import shutil
        for b in ("", "_full"):
            shutil.copyfile(os.path.join(OUT, "gystress_base%s.exe" % b), os.path.join(OUT, "gystress_base2%s.exe" % b))
        jobs = [("st", ("default", "base"), "gystress_base.exe"), ("st", ("default", "base2"), "gystress_base2.exe"),
                ("st", ("default", "P"), "gystress_P.exe"), ("st", ("full", "base"), "gystress_base_full.exe"),
                ("st", ("full", "base2"), "gystress_base2_full.exe"), ("st", ("full", "P"), "gystress_P_full.exe")]
    elif suf == "_g":   # W6 gate: base (unmodified main), same (this tree without P) and P; no switch cases
        jobs = [j for j in jobs if j[0] == "st"] + [("st", ("default", "same"), "gystress_same.exe"), ("st", ("full", "same"), "gystress_same_full.exe")]
    elif suf:
        jobs = [(k, key, exe.replace(".exe", suf + ".exe")) for k, key, exe in jobs if k == "st"]
    for r in range(rounds):
        k = r % len(jobs)
        for kind, key, exe in jobs[k:] + jobs[:k]:
            if kind == "s0":
                parse_s0(run(exe), s0[key])
            else:
                parse_stress(run(exe, ("typical", "buttons", "input")), st.setdefault(key, {}))
        print("round %d of %d done" % (r + 1, rounds), flush=True)
    print("\n## switch and frame pair (QPC ns / thread cycles: median of %d rounds [min-max])\n" % rounds)
    print("| build | sizeof gy__ctx | case | variant | ns | cycles |")
    print("|---|---|---|---|---|---|")
    for b in ("default", "full"):
        if not s0[b]:
            continue
        info = "; ".join(sorted(s0[b].get("info", [])))
        for key in sorted(k for k in s0[b] if k != "info"):
            ns = spread([v[0] for v in s0[b][key]]); cy = spread([v[1] for v in s0[b][key]])
            print("| %s | %s | %s | %s | %.1f [%.1f-%.1f] | %.0f [%.0f-%.0f] |" % ((b, info, key[0], key[1]) + ns + cy))
    if suf == "_aa":
        return aa_table(st, rounds)
    print("\n## per frame, P against base (gystress, ms per frame: median of %d rounds [min-max])\n" % rounds)
    three = any(k[1] == "same" for k in st)
    print("| build | case | base | P | P vs base |" + (" same (no P) | P vs same |" if three else ""))
    print("|---|---|---|---|---|" + ("---|---|" if three else ""))
    for b in ("default", "full"):
        base, p, same = st.get((b, "base"), {}), st.get((b, "P"), {}), st.get((b, "same"), {})
        for name in list(n for _, _, n in ROWS) + sorted(n for n in base if n.startswith("gate")):
            if name not in base or name not in p:
                continue
            mb, lb, hb = spread(base[name]); mp, lp, hp = spread(p[name])
            tail = ""
            if three and name in same:
                ms, ls, hs = spread(same[name])
                tail = " %.5f [%.5f-%.5f] | %+.1f %% |" % (ms, ls, hs, 100.0 * (mp - ms) / ms)
            print("| %s | %s | %.5f [%.5f-%.5f] | %.5f [%.5f-%.5f] | %+.1f %% |" % (b, name, mb, lb, hb, mp, lp, hp, 100.0 * (mp - mb) / mb) + tail)
    return 0


def aa_table(st, rounds):
    print("\n## W6 gate with the A/A noise rule (ms per frame, median of %d rounds; deltas in %%)\n" % rounds)
    print("| build | case | base | P | P vs base | A/A median | A/A spread (per round) | verdict |")
    print("|---|---|---|---|---|---|---|---|")
    bad = 0
    for b in ("default", "full"):
        base, b2, p = st.get((b, "base"), {}), st.get((b, "base2"), {}), st.get((b, "P"), {})
        for name in list(n for _, _, n in ROWS) + sorted(n for n in base if n.startswith("gate")):
            if name not in base or name not in b2 or name not in p:
                continue
            mb, mp, m2 = statistics.median(base[name]), statistics.median(p[name]), statistics.median(b2[name])
            d = 100.0 * (mp - mb) / mb
            aa = [100.0 * (y - x) / x for x, y in zip(base[name], b2[name])]
            lo, hi = min(aa), max(aa)
            ok = d <= 3.0 or d <= hi
            why = "pass (<= 3 %)" if d <= 3.0 else ("pass (inside A/A)" if ok else "**OVER**")
            bad += not ok
            print("| %s | %s | %.5f | %.5f | %+.1f | %+.1f | %+.1f .. %+.1f | %s |" % (b, name, mb, mp, d, 100.0 * (m2 - mb) / mb, lo, hi, why))
    print("\ncells over: %d" % bad)
    return 0


if __name__ == "__main__":
    sys.exit(main())
