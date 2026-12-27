# Files and pictures (new in 1.0)

## Dialogs

`gy_file_open(filter, buf, cap)`, `gy_file_save`, `gy_file_folder` show Windows' own dialogs. Each blocks
until it closes and returns 1 with the path (UTF-8), 0 when cancelled, -1 on an error (`gy_last_error`).
A filter is `"Pictures|*.png;*.jpg|All files|*.*"`. ole32 is loaded only when the first dialog opens.

## Dropped files

`gy_dropped_files()` returns how many files were dropped on the window this frame, `gy_dropped_file(i)`
each path. The first call turns dropping on.

## Pictures

`gy_image_load(path)` reads PNG, JPEG, BMP, GIF and more through Windows Imaging Component and returns
an image id; `gy_image(img, w, h)` shows it, `gy_canvas_image` draws it anywhere, `gy_image_make` makes
one from your pixels.

Example: [files.c](../examples/files.c). More: README "File dialogs and dropped files".
