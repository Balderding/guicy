# The .gyi icon file (version 1, frozen at GUICy 1.0)

Pixel icons: one-bit 16 x 16 pictures. `gy_icons_save` writes it, `gy_icons_load` and
`gy_icons_load_mem` read it.

## Version header

The first line that is not empty or a comment is `gyi 1` (a `#` comment may follow). Another
number is refused: -1, and nothing changes. 0.8, 0.9 and 0.10 wrote `gyi 1`.

## Body

    icon NAME ORIGIN        NAME: a GY_PIX_ name without the prefix; ORIGIN: raygui, raygui-changed or own
    1 to 4 hex digits       16 rows, the top bit is the left pixel

An icon name this GUICy does not know is read and skipped (a file from a later version with more
icons still loads). `#` lines and empty lines are skipped; a UTF-8 mark is skipped.

## All or nothing

Any bad line: -1, nothing changes, `gy_last_error` names the line. On success: the number of
icons set.

## Tests

`rel_fmt_gyi`: a 0.9 fixture and 5,000 deterministic mutations (each returns -1 or a count of 0..
GY_PIX_COUNT, and -1 leaves every icon as it was).
