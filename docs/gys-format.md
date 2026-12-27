# The .gys style file (version 1, frozen at GUICy 1.0)

A style file is UTF-8 text, at most 64 KB, at most 256 bytes a line. `gy_style_save` and
`gy_style_save_mem` write it; `gy_style_load` and `gy_style_load_mem` read it.

## Version header

The first line that is not empty or a comment is `gys N`, with N a whole number of 1 or more.
1.0 writes `gys 1`. A later number is read as far as it goes: its keys that 1.0 knows load, the
others are skipped (named in `gy_last_error`). This rule has held since 0.8, so the format can grow
without breaking old readers. `gys 0`, no header, or a broken header is refused. GUICy 0.7, 0.8, 0.9 and 0.10
all wrote `gys 1`, so every older file loads. A UTF-8 byte-order mark is skipped.

## Lines

`key = value`; `#` starts a comment (a `#` right after `=` is a colour). Keys:

    name = Amber terminal
    font = Cascadia Mono, 15                 face, and size in DIPs (6..72)
    theme.<field> = #RRGGBB or #RRGGBBAA     a gy_theme colour by name
    theme.<size> = 0.25                      a gy_theme size in em
    <control>.<border|base|text>.<normal|hot|down|off|focus> = #RRGGBB
    <control>.<border_w|radius|pad|align|on> = 1 | 0.15 | left, centre, right | #RRGGBB

`<control>`: default button accent toggle check slider progress combo field list tabs scroll menu
tip tile status. The last line of a key wins; numbers are clamped; unknown keys are skipped (the
first is named in `gy_last_error`) so a file from a later 1.x with new keys still loads.

## All or nothing

A file that cannot be read, or a line that cannot be (no `gys` line first, no `=`, a bad value, a
line over 256 bytes), changes nothing; `gy_last_error` names the line.

## Same style, same bytes

The writer uses a fixed order, so a style always gives the same bytes.

## Tests

`rel_fmt_gys`: also checks that a `gys 2` file loads what it can and `gys 0` is refused. It loads the 0.9 fixtures in tests/rel_tests.inc (the five ready styles as 0.9 wrote them) and fuzzes the reader with 5,000
deterministic mutations: each load must return 0 or 1, and a refused load must leave the theme as
it was.
