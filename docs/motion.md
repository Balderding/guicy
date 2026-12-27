# Motion (new in 1.0)

GUICy animates through one motion core. Every animation follows one setting, so a user who wants
less motion gets less motion everywhere.

## The levels

| `gy_motion(level)` | Moves and size changes | Fades and colour changes |
|---|---|---|
| `GY_MOTION_FULL` (default) | run | run |
| `GY_MOTION_REDUCED` | instant | run |
| `GY_MOTION_OFF` | instant | instant |

Windows' "Animation effects" switch off counts as `GY_MOTION_OFF`. `gy_motion_level()` says what is in
force. With motion off, every picture is exactly what GUICy 0.9 drew.

## What moves by itself

- Tiles: a dragged tile follows the cursor and flies into its slot; Esc flies it home; a key swap slides.
- Menus, combo lists, popups, windows and modals open with a reveal and fade; toasts slide in.
- The focus ring glides; a tab strip's fill slides and the new page fades in; light/dark fades.
- Scrolling is smooth; lists move rows to their new places (`gy_list_key`); headers fold open.
- Controls: hover and press colours, switch knobs, check marks, progress bars.

## Your own motion

| Call | Use |
|---|---|
| `gy_tween(id, target, ms, GY_EASE_*, &done)` | a value eases to a target (or `GY_EASE_FADE` for opacity) |
| `gy_tween_rect`, `gy_tween_color` | a rect; a colour |
| `gy_spring(id, target, period_ms, zeta, &done)` | a damped spring (zeta 1: no overshoot) |
| `gy_connect(key, rect)` | a shared move: the thing flies from where it was drawn last |
| `gy_count`, `gy_shake` | a number that counts; a shake for bad input |
| `gy_anim_busy()` | for tests: 1 while anything moves |

Always draw what the helper returns. At rest it returns the target exactly, and frames run only while
something moves, so an idle app still draws nothing. Times: `GY_MS_FAST` 100, `GY_MS_NORMAL` 200,
`GY_MS_SLOW` 300.

Example: [anim.c](../examples/anim.c), the animation tour with a level switch. More: README "Motion:
curves, tweens, springs" and the sections after it.
