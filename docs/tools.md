# Tools (new in 1.0)

All tools are made with GUICy and built by `build.cmd`. Each has a hidden self test and an off-screen
picture run, so the gate checks them without a window.

## gylayout

A layout designer: put rows, splits, docks, tiles, tables and widgets on a canvas, then generate the
C code. New in 1.0: nodes for the 0.10 widgets (`spinner`, `skeleton`, `toast`, `connect`, `header`,
`listkey`) and a preview grid: F8, or `gylayout --grid OUT.png file.gyl`, draws the layout at 100, 150
and 225 %, dark and light. File format: [gyl-format.md](gyl-format.md). More: README "gylayout".

## gystyler

A style editor for `.gys` files, with a contrast check and fixes. New in 1.0:
- the 0.10 widgets in its gallery (spinner, skeleton, toast, header, keyed rows, a shared move);
- a colour-blind preview (protan, deutan, tritan; Machado 2009 at full strength). `gystyler --cvd
  style...` prints a FLAG line for each colour pair that merges for such a viewer, and
  `--cvd-shot OUT.png W H style protan|deutan|tritan` draws the page as they see it;
- `gystyler --diff A.gys B.gys` prints each key that differs (`key: old -> new`); exit 0 same, 1 differ.
More: README "gystyler".

## gyicons

A pixel icon editor. New in 1.0:
- undo and redo (Ctrl+Z, Ctrl+Y) cover every edit, at every size;
- 16, 20 and 24 px (F5, F6, F7): 20 and 24 start as the 16 px icon scaled; drawing there makes a hand
  fix for that size, saved beside the icon file in `FILE.gyi.sizes` (the `.gyi` format is unchanged);
  `--export-sizes [IN.gyi] OUT.h` writes all three sizes as C tables;
- `gyicons --used DIR` lists the pixel icons your `.c` and `.h` files use, and the ones they do not.
More: README "Icons" and "gyicons keys".

## gyshader

Compiles the GPU renderer's shaders and checks the bytes built into `guicy.h` match. `gyshader
--self-test` and `--check` run in the gate. More: README "Changing the shaders".
