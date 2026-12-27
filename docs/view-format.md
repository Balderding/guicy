# The view line (gyv1, versioned at GUICy 1.0)

`gy_view_save` writes the zoom and the font size as one ini line; `gy_view_load` reads it.

## Version header

1.0 writes `gyv1;zoom=1.10;font=15`. The reader:
- `gyv1;` first: read as below.
- `gyv<n>;` with n above 1 (a later format): refused, 0, nothing changes.
- no `gyv` part: the 0.9/0.10 line (`zoom=1.10;font=15`), read the same way.

A 0.9 or 0.10 GUICy reading a 1.0 line skips the `gyv1` part (it skips unknown parts), so the
line goes both ways.

## Body

Parts between `;`, a key only at a part's start: `zoom=<0.75..3.0>`, `font=<6..96>` (DIPs).
Unknown parts are skipped; out-of-range values are clamped (zoom) or skipped (font).

## Tests

`rel_fmt_view`: the 0.9 line, the 1.0 line, a refused `gyv2;` line, and 5,000 mutations.
