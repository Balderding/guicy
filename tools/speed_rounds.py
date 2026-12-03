"""speed_rounds.py - the timing rounds of plans/speed.md 4.5: GUICy's bench scene against the Win32 controls app.

    python -I tools/low.py python -I tools/speed_rounds.py [--rounds N] [--extra NAME=EXE ...]
    python -I tools/speed_rounds.py --leaves          only the leave question: one 600-move count run of build\\benchscene.exe

Each round runs <gui-compare>\\build\\win32_native.exe, work\\speed\\demo-0.5.0.exe and build\\benchscene.exe
(plus any --extra exe), one at a time, in an order rotated each round, through tools/baseline.py with
GY_IDLE_S=10 and GY_MOVES=6000, all on baseline.py's own hidden desktop. No priority or affinity changes.

Then, per GUICy exe:
  - one 60 s idle-only run (GY_MOVES=0, GY_IDLE_S=60) with GY_STATS_FILE: no stats line may have a t inside
    [idle_from, idle_to], and the exit line must equal the last line before idle_from in frames, drawn and
    presents (the 0.5.0 exe has no stats hook and gets the CPU figure only);
  - one untimed 6,000-move run with GY_STATS_FILE: frames, presents, moves, skipped and leaves for the same
    moves (the reason beside the time).
Writes bench/speed/results.jsonl and prints median [min-max] of ms and cycles per move.
The exit code is non-zero only when an idle check fails; times never fail it.
"""
import json, os, subprocess, sys, statistics, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = os.path.join(ROOT, "tools", "baseline.py")
NO_WINDOW = 0x08000000


def baseline(name, exe, idle_s, moves, stats=None):
    env = dict(os.environ, GY_IDLE_S=str(idle_s), GY_MOVES=str(moves))
    env.pop("GY_STATS_FILE", None)
    if stats:
        if os.path.exists(stats):
            os.remove(stats)
        env["GY_STATS_FILE"] = stats
    p = subprocess.run([sys.executable, "-I", BASE, name, exe], cwd=ROOT, env=env, creationflags=NO_WINDOW,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out = p.stdout.decode("utf-8", "replace").strip().splitlines()
    try:
        return json.loads(out[-1])
    except (ValueError, IndexError):
        return {"app": name, "error": "no JSON line: " + " | ".join(out[-3:])}


def stats_lines(path):
    rows = []
    if not os.path.exists(path):
        return rows
    for ln in open(path, encoding="ascii", errors="replace"):
        d = {}
        for kv in ln.split():
            if "=" in kv:
                k, v = kv.split("=", 1)
                if v.isdigit():
                    d[k] = int(v)
        if "t" in d:
            rows.append(d)
    return rows


def idle_check(name, exe, log):
    stats = os.path.join(ROOT, "work", "speed", "stats-idle-%s.txt" % name)
    r = baseline(name, exe, 60, 0, stats)
    r["kind"] = "idle60"
    lines = stats_lines(stats)
    ok, why = True, []
    if not r.get("closed_clean"):
        ok = False
        why.append("no exit line: the app did not close within 10 s")
    a, b = r.get("idle_from", 0), r.get("idle_to", 0)
    frame_lines = lines[:-1] if r.get("closed_clean") else lines   # the last line is the exit line, written after the close
    inside = [d for d in frame_lines if a <= d["t"] <= b]
    if inside:
        ok = False
        for d in inside:
            why.append("a frame inside the idle window: %s" % d)
    pre = [d for d in lines if d["t"] < a]
    if pre and r.get("closed_clean") and lines:
        ex, p = lines[-1], pre[-1]
        diff = {k: ex.get(k, 0) - p.get(k, 0) for k in ("frames", "drawn", "presents")}
        r["exit_minus_pre"] = diff
        if any(diff.values()):
            ok = False
            why.append("exit line - pre-idle line = %s (want all 0)" % diff)
    elif not pre:
        ok = False
        why.append("no stats line before the idle window")
    r["idle_ok"], r["idle_why"], r["stats_lines"] = ok, why, len(lines)
    log(r)
    return ok


def count_run(name, exe, moves, log):
    stats = os.path.join(ROOT, "work", "speed", "stats-moves-%s.txt" % name)
    r = baseline(name, exe, 10, moves, stats)
    r["kind"] = "count%d" % moves
    lines = stats_lines(stats)
    a = r.get("idle_to", 0)
    pre = [d for d in lines if d["t"] <= a]
    last = lines[-1] if lines else {}
    p0 = pre[-1] if pre else {}
    r["counts"] = {k: last.get(k, 0) - p0.get(k, 0) for k in ("frames", "drawn", "presents", "moves", "skipped", "leaves")}
    r["counts_total"] = last
    log(r)
    return r


def main():
    args = sys.argv[1:]
    os.makedirs(os.path.join(ROOT, "work", "speed"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "bench", "speed"), exist_ok=True)
    res_path = os.path.join(ROOT, "bench", "speed", "results.jsonl")
    stamp = time.strftime("%Y-%m-%d %H:%M:%S")

    def log(r):
        r["stamp"] = stamp
        with open(res_path, "a", encoding="utf-8") as f:
            f.write(json.dumps(r) + "\n")
        print(json.dumps(r))
        sys.stdout.flush()

    demo = os.path.join(ROOT, "build", "benchscene.exe")
    if "--idle-only" in args:                  # only the counted idle checks of the GUICy exes (--extra NAME=EXE adds one)
        ok = idle_check("demo", demo, log)
        for i, x in enumerate(args):
            if x == "--extra":
                n, e = args[i + 1].split("=", 1); ok &= idle_check(n, e, log)
        print("idle check: %s" % ("pass" if ok else "FAILED"))
        return 0 if ok else 1
    if "--leaves" in args:
        r = count_run("demo", demo, 600, log)
        c = r["counts"]
        print("leaves / posted moves on the hidden desktop: %d / %d = %.3f (GUICy's own move count: %d)"
              % (c["leaves"], r.get("moves", 600), c["leaves"] / max(1, r.get("moves", 600)), c["moves"]))
        return 0
    rounds = 9
    exes = [("win32", os.path.join(os.environ.get("GUI_COMPARE", os.path.join(os.path.dirname(ROOT), "gui-compare")), "build", "win32_native.exe")),
            ("demo050", os.path.join(ROOT, "work", "speed", "demo-0.5.0.exe")),
            ("demo", demo)]
    i = 0
    while i < len(args):
        if args[i] == "--rounds":
            rounds = int(args[i + 1]); i += 1
        elif args[i] == "--extra":
            n, e = args[i + 1].split("=", 1); exes.append((n, e)); i += 1
        i += 1
    for n, e in exes:
        if not os.path.exists(e):
            print("missing exe %s: %s" % (n, e))
            return 2
    t0 = time.time()
    timed = {n: [] for n, _ in exes}
    for rnd in range(rounds):
        order = exes[rnd % len(exes):] + exes[:rnd % len(exes)]
        for n, e in order:
            r = baseline(n, e, 10, 6000)
            r["kind"], r["round"] = "timed", rnd + 1
            log(r)
            if "move_cpu_ms_each" in r:
                timed[n].append(r)
    idle_ok = True
    counts = {}
    for n, e in exes:
        if n == "win32":
            continue
        if n == "demo050":
            r = baseline(n, e, 60, 0)
            r["kind"] = "idle60_cpu_only"
            log(r)
            continue
        idle_ok &= idle_check(n, e, log)
        counts[n] = count_run(n, e, 6000, log)["counts"]
    print("\n| exe | rounds | ms per move, median [min-max] | cycles per move, median [min-max] | frames | moves | skipped | leaves |")
    print("|---|---|---|---|---|---|---|---|")
    for n, _ in exes:
        v = timed[n]
        if not v:
            print("| %s | 0 | - | - | | | | |" % n)
            continue
        ms = [r["move_cpu_ms_each"] for r in v]
        cy = [r["move_cycles_each"] for r in v]
        c = counts.get(n, {})
        print("| %s | %d | %.4f [%.4f-%.4f] | %d [%d-%d] | %s | %s | %s | %s |" % (
            n, len(v), statistics.median(ms), min(ms), max(ms), statistics.median(cy), min(cy), max(cy),
            c.get("frames", ""), c.get("moves", ""), c.get("skipped", ""), c.get("leaves", "")))
    print("\nidle check: %s; run time %.1f min" % ("pass" if idle_ok else "FAILED", (time.time() - t0) / 60))
    return 0 if idle_ok else 1


if __name__ == "__main__":
    sys.exit(main())
