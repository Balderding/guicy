# The tile layout line (gy2, frozen at GUICy 1.0)

`gy_tiles_save` writes the tile layout as one line for the app's ini; `gy_tiles_load` reads it.

## Version header

`gy2:v<n>:` where `gy2` is the format (2) and `<n>` is the app's own layout version
(`gy_tiles_version`, 1..999999, default 1). A line with another app version is refused, so an app
that changes its tiles can drop old layouts. A line without `gy2:` is the 0.3 to 0.5 form (H/V/[
lines) and reads as app version 1. 0.6 to 0.10 wrote `gy2:v<n>:` lines; 1.0 reads all of them.

## Grammar

The full grammar is in plans/g2.md 2.4 (with T4 overlays and T5 slots and regions):

    gy2:v1:H0.500(V0.400([Picker],[Preview|Log]*1),[Settings])
    gy2:v1:W2;PL0.250:[Log];1:...;2:...      workspaces, panels
    gy2:v1:-;...                              an empty tree with floats or closed tiles

At most 8192 bytes (GY__LINE_MAX); names 1..63 bytes with escapes.

## All or nothing

The loader checks the whole line before it builds anything. A refused line leaves the layout,
focus and zoom as they were, and `gy_last_error` says why.

## Tests

`rel_fmt_tiles`: 0.9 and 0.5 fixture lines load, and 5,000 deterministic mutations of a saved
line each load or are refused with the layout unchanged (the saved line before and after match).
