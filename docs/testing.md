# Testing and the gate (new in 1.0)

## Frames without a window

```c
gy_offscreen(640, 400);                 /* draw into memory */
gy_scale_mode(GY_SCALE_FIXED); gy_scale_set(1);
gy_input_mouse(-100, -100); gy_input_time(1000);
gy_begin(); my_ui(); gy_end();          /* one frame; run a few so layouts settle */
gy_shot("out.bmp");                     /* or read gy_pixels() */
```

Feed input with `gy_input_mouse`, `gy_input_button`, `gy_input_key`, `gy_input_char`, and step the clock
with `gy_input_time`. For motion, step 16 ms until `gy_anim_busy()` is 0. The examples' `--render` run
([example_shot.h](../examples/example_shot.h)) is a ready version of this.

## Goldens

`build\gytest.exe` draws each test's picture with all three pixel kernels, which must agree byte for
byte, and compares its hash with `tests/golden/hashes.txt`. Each example's picture (dark and light,
clang and gcc) is checked against `examples/golden.txt` by `tools/examples_check.py`
(`--update` writes it, `--png docs/img` makes the pictures on these pages).

## The gate

`python -I tools/gate.py` runs every release check, one PASS or FAIL line each. `quick` runs the build,
the two test hosts, gyicons and r1gen. New steps in 1.0:

| Step | Checks |
|---|---|
| `gyshader` | `gyshader --self-test` |
| `examples_render` | every example builds alone with clang and gcc, and its pictures equal their goldens |
| `rust_hello` | the Rust hello example's picture equals `r1_hello` (skipped without cargo) |
| `gate_selftest` | gate.py's own test |

`--list` shows every step, `--keep-going` runs past a failure, `--jobs N` sets parallel compiles.
Logs go to `work/gate/`. More: README "Building and testing".
