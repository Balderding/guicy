# Looks: themes, styles, icons (new in 1.0)

## Dark and light

`gy_theme_mode(GY_THEME_DARK | GY_THEME_LIGHT | GY_THEME_SYSTEM)` picks the built-in colours. SYSTEM
follows Windows' app mode live. `gy_theme_get()` reads the colours, `gy_theme_set` sets your own.

## Styles

A style (`.gys` file) sets colours, edges, radius and padding per kind of control. Load one with
`gy_style_load(path)` or `gy_style_load_mem(text, -1)`, or use a ready one with `gy_style_ready(GY_STYLE_*)`.
Set single props with `gy_style_set(control, prop, value)`. Make and check styles in
[gystyler](tools.md#gystyler): it tests contrast, simulates colour blindness and diffs two styles.

## Sizes

`gy_push_size` ... `gy_pop_size` changes padding, gaps, row height and radius for a part of the UI.
`gy_scale_*` sets the zoom; everything is in DIPs, so it is sharp at 100, 150 and 225 %.

## Icons

`GY_ICON_*` glyphs come from Windows' icon fonts; `GY_PIX_*` pixel icons are drawn with
`gy_canvas_icon`. Make your own pixel icons in [gyicons](tools.md#gyicons).

More: README "Styles", "Light and dark", "Sizes for a few widgets", "Icons".
