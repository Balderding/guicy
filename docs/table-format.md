# The table line (gyt1, frozen at GUICy 1.0)

`gy_table_save` writes the user's part of a table (sort, column widths) as one ini line;
`gy_table_load` reads it.

## Version header

`gyt1:` (format 1). 0.6 to 0.10 wrote it; 1.0 reads it. Another prefix is refused.

## Body

    gyt1:<sort_col>,<desc>,<coloff>,<sized hex>:<w0>,<w1>,...

Widths in DIPs with one decimal. The column count must match the table's.

## All or nothing

A wrong prefix or column count, a bad or out-of-range number, or a sized bit on a column that does
not stretch: 0, and the table stays exactly as it was. A locked column keeps its width; a width
under the column's min loads as the min.

## Tests

`rel_fmt_table`: a 0.9 fixture line and 5,000 deterministic mutations (a refusal leaves the table
byte-equal).
