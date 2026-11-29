"""speed_gate.py - the per-frame cost gate of plans/speed.md 4.5.

    python -I tools/low.py python -I tools/speed_gate.py [ROUNDS]

Runs build\\gystress.exe input and build\\gystress_out.exe input (the twin built with GY__SPEED_OUT,
speed's per-frame code compiled out) one after the other, ROUNDS times (default 5), and compares the
SPEEDGATE lines: UI pass and gy_end median per scene and frame kind. The gate: under 3 % more per
frame (UI + gy_end) in every scene. It prints the table and exits 0 either way (a number, not a stop).
"""
import os, statistics, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAMES = {1: "1,000 buttons", 2: "1,000 stateful widgets + gy_hovered", 3: "8 tiles, 2 tab stacks, one zoomed",
         4: "demo scene, hover on/off (no same lists: the S1 compare)"}


def run(exe):
    p = subprocess.run([os.path.join(ROOT, "build", exe), "input"], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       creationflags=0x08000000)
    out = {}
    for ln in p.stdout.decode("utf-8", "replace").splitlines():
        if ln.startswith("SPEEDGATE "):
            _, k, m, ui, end = ln.split()
            out[(int(k), int(m))] = (float(ui), float(end))
    return out


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    full, out = {}, {}
    for r in range(rounds):
        for exe, acc in (("gystress.exe", full), ("gystress_out.exe", out)) if r % 2 == 0 else (("gystress_out.exe", out), ("gystress.exe", full)):
            for key, v in run(exe).items():
                acc.setdefault(key, []).append(v)
    print("| scene | frames | full UI / gy_end ms | compiled out UI / gy_end ms | more per frame |")
    print("|---|---|---|---|---|")
    worst = -1e9
    for key in sorted(full):
        f, o = full[key], out.get(key, [])
        if not o:
            continue
        fu, fe = statistics.median(v[0] for v in f), statistics.median(v[1] for v in f)
        ou, oe = statistics.median(v[0] for v in o), statistics.median(v[1] for v in o)
        more = 100.0 * ((fu + fe) - (ou + oe)) / max(1e-9, ou + oe)
        worst = max(worst, more)
        print("| %s | %s | %.4f / %.4f | %.4f / %.4f | %+.1f %% |" % (NAMES[key[0]], "move" if key[1] else "plain", fu, fe, ou, oe, more))
    print("\ngate (under 3 %% more in every scene): %s (worst %+.1f %%, %d rounds each)" % ("pass" if worst < 3 else "MISS", worst, rounds))
    return 0


if __name__ == "__main__":
    sys.exit(main())
