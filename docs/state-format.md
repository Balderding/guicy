# The state text (gystate 1, new in GUICy 1.0)

`gy_state_save` writes everything the user can change in GUICy as one text, for the app's settings
file; `gy_state_load` reads it back. One call each, instead of five.

    int gy_state_save(char *buf, int cap, gy_table *const *tables, int ntables);
    int gy_state_load(const char *text, gy_table *const *tables, int ntables);

`tables` are the app's tables, in a fixed order (NULL and 0: none).

## The text

    gystate 1
    view gyv1;zoom=1.10;font=15
    tiles gy2:v1:H0.500([A],[B])
    keys gyk1;focus_left=Alt+Left;...
    table 0 gyt1:1,0,0,0:120.0,80.0
    style
    gys 1
    name = Dark
    ...

The first line is `gystate 1`. Then one line a part, `<part> <line>`, each part's own frozen line
(view-format.md, tiles-format.md, keys-format.md, table-format.md). `tiles` is left out with no
layout. `style` comes last: every line after it is the .gys text (gys-format.md).

## Reading

- `gystate 1` first, else 0 and nothing changes. `gystate 2` or later: 0, nothing changes.
- A part this GUICy does not know is skipped (a later 1.x may add parts); a table index at or past
  ntables is skipped.
- Each part is loaded with its own reader, in the text's order. Returns 1 when every part loaded, 0 when one was
  refused (the others still load; `gy_last_error` names the first refused part).

## Size

The save returns the length written (the NUL not counted), or the length needed when cap is too
small (buf then holds ""): call again with more room. buf NULL and cap 0 gives the length.

## Tests

`rel_state` round-trips a state (view, tiles, keys, two tables, a style) and checks every part comes
back byte for byte, then fuzzes the reader with 1,000 mutations.
