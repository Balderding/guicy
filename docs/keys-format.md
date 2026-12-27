# The tile keys line (gyk1, versioned at GUICy 1.0)

`gy_tile_keys_save` writes the tile keys as one ini line; `gy_tile_keys_load` reads it.

## Version header

1.0 writes `gyk1;focus_left=Alt+Left;swap_left=Alt+Shift+Left;...`. The reader:
- `gyk1;` first: read as below.
- `gyk<n>;` with n above 1: refused, 0, nothing changes.
- no `gyk` part: the 0.9/0.10 line, read the same way.

A 0.9 or 0.10 GUICy reading a 1.0 line counts `gyk1` as an unknown part: it applies every other
part and returns 0.

## Body

`<action>=<key>;` for each tile action, `none` for off. Key names are those of `gy_key_name`
(`Alt+Shift+Left`, `Ctrl+Alt+F2`). A line without an action keeps its default. An unknown action
or key name: the other parts are applied and the call returns 0. Give it 1024 bytes.

## Tests

`rel_fmt_keys`: a 0.9 fixture line, the 1.0 line, a refused `gyk2;` line, and 5,000 mutations.
