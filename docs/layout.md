# Layout and tiles (new in 1.0)

## Rows and cells

Widgets go top to bottom, one per row, full width. `gy_row(n, widths)` puts the next widgets in n
columns: a width above 1 is DIPs, 0 to 1 a share, 0 or less an equal part of what is left.
`gy_row(0, NULL)` goes back to one column. `gy_grid(w)` makes as many columns of about w as fit,
`gy_spacer()` skips a cell, `gy_row_h(h)` sets the row height.

## Containers

| Call | What it is |
|---|---|
| `gy_split`, `gy_splitn` ... `gy_pane_next` ... `gy_split_end` | panes with dividers the user drags (or Tabs to) |
| `gy_dock_begin(id, GY_SIDE_*, ...)` | a strip on one side: tool bar, status bar |
| `gy_items_begin` | a row of items with sizes; extra ones fold into a » menu |
| `gy_scroll_begin` / `gy_scroll_end` | a scroll region |
| `gy_panel_begin`, `gy_header` | a box; a collapsing heading |
| `gy_window_begin` | a window inside the app that the user moves and sizes |
| `gy_modal_open` / `gy_modal_begin` | a modal dialog |

## Tiles

`if (gy_tile("Name")) { ... }` makes a part of the tool. The tiles always fill the window. The user
drags a tile by its title into a new place, tabs tiles together, floats one (Alt+F2), swaps tiles with
Alt+Shift+arrows, and zooms one. `gy_tiles_save` / `gy_tiles_load` keep the layout in one line for your
ini file. With motion on, a dragged tile follows the cursor as a card and flies into its slot, and a
key swap slides the tiles (see [Motion](motion.md)).

Example: [ide.c](../examples/ide.c), [docks.c](../examples/docks.c). Design layouts by hand in
[gylayout](tools.md#gylayout). More: README "How the tiles move", and the tile keys on the cheat sheet.
