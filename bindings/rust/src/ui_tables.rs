//! Tables, lists and the multi-line text box. `Table` and `TextDoc` own every byte GUICy points into: the raw
//! `gy_table` / `gy_textdoc` point into their `Vec`s, which are only resized through methods that fix the
//! pointers; GUICy keeps `gy_table`'s pointers only from `gy_table_begin` to `gy_table_end` (inside `Ui::table`).
use crate::sys;
use crate::text::Label;
use crate::Ui;
use core::ffi::{c_char, c_int};
use core::marker::PhantomData;
use std::ffi::CString;

/// one column of a [`Table`]
#[derive(Debug, Clone, PartialEq)]
pub struct Column {
    /// the header text ("##" ids as for widgets; unique in its table)
    pub label: String,
    /// DIPs: the width the user wants (resizing writes the table's copy: read it with `Table::width`)
    pub w: f32,
    /// DIPs: never narrower (0: 4 em)
    pub min: f32,
    /// DIPs: Shift+Home puts w back to this (0: no reset)
    pub def: f32,
    /// `GY_COLUMN_*`
    pub flags: i32,
}
impl Column {
    pub fn new(label: &str, w: f32) -> Column {
        Column { label: label.to_string(), w, min: 0.0, def: 0.0, flags: 0 }
    }
    pub fn flags(mut self, f: i32) -> Column {
        self.flags = f;
        self
    }
}

/// A table (or a list) GUICy draws on its clipper. Not `Clone`; `!Send`.
pub struct Table {
    raw: sys::gy_table,
    cols: Vec<sys::gy_column>,
    labels: Vec<CString>,
    sel: Vec<u8>,
    order: Vec<c_int>,
    _not_send: PhantomData<*const ()>,
}
impl Table {
    /// a table of `cols` (1..64), `nrows` rows, `GY_TABLE_*` flags (MULTI keeps a selection byte per data row)
    pub fn new(cols: &[Column], nrows: i32, flags: i32) -> Table {
        let labels: Vec<CString> = cols.iter().map(|c| crate::ui_widgets::cstring(&c.label)).collect();
        let raw_cols: Vec<sys::gy_column> = cols
            .iter()
            .zip(&labels)
            .map(|(c, l)| sys::gy_column { label: l.as_ptr(), w: c.w, min: c.min, def: c.def, flags: c.flags })
            .collect();
        let mut t = Table { raw: sys::gy_table::default(), cols: raw_cols, labels, sel: Vec::new(), order: Vec::new(), _not_send: PhantomData };
        let n = t.cols.len() as c_int;
        let p = if n > 0 { t.cols.as_mut_ptr() } else { core::ptr::null_mut() };
        unsafe { sys::gy_table_init(&mut t.raw, p, n, nrows.max(0), flags) };
        t.set_rows(nrows);
        t
    }
    /// new columns (none: a list for `Ui::list`); the rest of the table's state stays
    pub fn set_columns(&mut self, cols: &[Column]) {
        self.labels = cols.iter().map(|c| crate::ui_widgets::cstring(&c.label)).collect();
        self.cols = cols
            .iter()
            .zip(&self.labels)
            .map(|(c, l)| sys::gy_column { label: l.as_ptr(), w: c.w, min: c.min, def: c.def, flags: c.flags })
            .collect();
        if !self.cols.is_empty() {
            self.raw.frozen = self.raw.frozen.clamp(0, self.cols.len() as c_int);
        }
        self.fix();
    }
    /// `GY_TABLE_*`
    pub fn set_flags(&mut self, flags: i32) {
        self.raw.flags = flags;
        self.fix();
    }
    pub fn flags(&self) -> i32 {
        self.raw.flags
    }
    /// a list: no columns, no header (for `Ui::list`)
    pub fn list(nrows: i32, flags: i32) -> Table {
        Table::new(&[], nrows, flags | sys::GY_TABLE_NOHEADER)
    }
    /// the pointers into our own memory, fixed (called before every C call that takes the table)
    pub(crate) fn fix(&mut self) -> *mut sys::gy_table {
        let n = self.cols.len();
        self.raw.cols = if n > 0 { self.cols.as_mut_ptr() } else { core::ptr::null_mut() };
        self.raw.ncols = n as c_int;
        let rows = self.raw.nrows.max(0) as usize;
        if self.raw.flags & sys::GY_TABLE_MULTI != 0 {
            self.sel.resize(rows, 0);
            self.raw.sel = if rows > 0 { self.sel.as_mut_ptr() } else { core::ptr::null_mut() };
        } else {
            self.raw.sel = core::ptr::null_mut();
        }
        self.raw.order = if !self.order.is_empty() && self.order.len() == rows { self.order.as_ptr() } else { core::ptr::null() };
        let _ = &self.labels; // the labels the columns point at live as long as the table
        &mut self.raw
    }
    /// the row count (0..50,000,000); the selection follows, the order is dropped if its length no longer fits
    pub fn set_rows(&mut self, n: i32) {
        self.raw.nrows = n.clamp(0, 50_000_000);
        if self.order.len() != self.raw.nrows as usize {
            self.order.clear();
        }
        self.fix();
    }
    pub fn rows(&self) -> i32 {
        self.raw.nrows
    }
    /// display row -> data row (`nrows` entries; empty: the same). Rebuild it on `GY_TABLE_SORT`
    pub fn set_order(&mut self, order: Vec<i32>) -> bool {
        if !order.is_empty() && order.len() != self.raw.nrows as usize {
            return false;
        }
        if order.iter().any(|&r| r < 0 || r >= self.raw.nrows) {
            return false;
        }
        self.order = order;
        self.fix();
        true
    }
    pub fn order(&self) -> &[i32] {
        &self.order
    }
    /// the first `n` columns always show at the left
    pub fn set_frozen(&mut self, n: i32) {
        self.raw.frozen = n.clamp(0, self.cols.len() as i32);
    }
    /// GY_TABLE_MULTI: the selection, one byte per data row
    pub fn selection(&self) -> &[u8] {
        &self.sel
    }
    pub fn selection_mut(&mut self) -> &mut [u8] {
        self.fix();
        &mut self.sel
    }
    /// the keyboard row (display), -1: none
    pub fn cursor(&self) -> i32 {
        self.raw.cursor
    }
    pub fn set_cursor(&mut self, c: i32) {
        self.raw.cursor = c;
    }
    /// (column, descending); column -1: not sorted
    pub fn sort(&self) -> (i32, bool) {
        (self.raw.sort_col, self.raw.sort_desc != 0)
    }
    /// the display rows on screen after the last frame
    pub fn first(&self) -> i32 {
        self.raw.first
    }
    pub fn last(&self) -> i32 {
        self.raw.last
    }
    /// column k's width (DIPs), as the user left it
    pub fn width(&self, k: usize) -> Option<f32> {
        self.cols.get(k).map(|c| c.w)
    }
    /// the user's part as one ini line
    pub fn save(&mut self) -> Option<String> {
        let t = self.fix() as *const sys::gy_table;
        crate::text::read_line(256, 1 << 16, |b, cap| unsafe { sys::gy_table_save(t, b, cap) })
    }
    /// `true` loaded; `false` refused (the table as before)
    pub fn load(&mut self, line: &str) -> bool {
        let l = crate::ui_widgets::cstring(line);
        let t = self.fix();
        unsafe { sys::gy_table_load(t, l.as_ptr()) != 0 }
    }
    /// the raw struct (its pointers point into this `Table`)
    pub fn as_raw(&mut self) -> *mut sys::gy_table {
        self.fix()
    }
}

/// The multi-line text box's document: owns its buffer (`cap` bytes, the NUL included).
pub struct TextDoc {
    raw: sys::gy_textdoc,
    buf: Vec<u8>,
    _not_send: PhantomData<*const ()>,
}
impl TextDoc {
    /// an empty document that holds up to `cap - 1` bytes
    pub fn new(cap: usize) -> TextDoc {
        let mut d = TextDoc { raw: sys::gy_textdoc::default(), buf: vec![0; cap.clamp(1, i32::MAX as usize)], _not_send: PhantomData };
        d.fix();
        d
    }
    fn fix(&mut self) -> *mut sys::gy_textdoc {
        self.raw.buf = self.buf.as_mut_ptr() as *mut c_char;
        self.raw.cap = self.buf.len() as c_int;
        if self.raw.len < 0 || self.raw.len >= self.raw.cap {
            self.raw.len = -1;
        }
        let last = self.buf.len() - 1;
        self.buf[last] = 0;
        &mut self.raw
    }
    /// copy text in (cut at cap, never inside a character); caret, selection and scroll to 0
    pub fn set(&mut self, text: &str) {
        let t = crate::ui_widgets::cstring(text);
        let d = self.fix();
        unsafe { sys::gy_textdoc_set(d, t.as_ptr()) }
    }
    /// the text
    pub fn as_str(&self) -> &str {
        let n = if self.raw.len >= 0 && (self.raw.len as usize) < self.buf.len() {
            self.raw.len as usize
        } else {
            self.buf.iter().position(|&c| c == 0).unwrap_or(0)
        };
        match core::str::from_utf8(&self.buf[..n]) {
            Ok(s) => s,
            Err(e) => core::str::from_utf8(&self.buf[..e.valid_up_to()]).unwrap_or(""),
        }
    }
    /// changes when the text changes
    pub fn rev(&self) -> u32 {
        self.raw.rev
    }
    /// (caret, anchor) byte offsets
    pub fn caret(&self) -> (i32, i32) {
        (self.raw.caret, self.raw.anchor)
    }
    /// the caret's visual line and column
    pub fn line_col(&self) -> (i32, i32) {
        (self.raw.line, self.raw.col)
    }
    pub fn as_raw(&mut self) -> *mut sys::gy_textdoc {
        self.fix()
    }
}

impl<'g> Ui<'g> {
    /// a table h DIPs high: the closure draws the rows on screen (`rows`) with `table_row` and a cell call per
    /// column. Returns gy_table_begin's flags or-ed with gy_table_end's (`GY_TABLE_*`)
    pub fn table<L: Label + ?Sized>(&mut self, id: &L, t: &mut Table, h: f32, f: impl FnOnce(&mut Ui, core::ops::Range<i32>)) -> i32 {
        let p = self.gui.s.p(0, id);
        let raw = t.fix();
        let a = unsafe { sys::gy_table_begin(p, raw, h) };
        let rows = unsafe { (*raw).first..((*raw).last + 1).max((*raw).first) };
        f(self, rows);
        let b = unsafe { sys::gy_table_end() };
        a | b
    }
    /// starts display row i inside `table`; `true` when the row is selected
    pub fn table_row(&mut self, i: i32) -> bool {
        unsafe { sys::gy_table_row(i) != 0 }
    }
    /// the next column's cell: `true` when it shows (the next widget fills it)
    pub fn table_cell(&mut self) -> bool {
        unsafe { sys::gy_table_cell() != 0 }
    }
    /// the next cell with one line of text (drawn as it is, never a format)
    pub fn table_text<L: Label + ?Sized>(&mut self, s: &L) {
        let p = self.gui.s.p(0, s);
        unsafe { sys::gy_table_text(b"%s\0".as_ptr() as *const c_char, p) }
    }
    /// the multi-line text box, h DIPs tall (<= 0: the rest); `GY_EDIT_*` flags
    pub fn textbox<L: Label + ?Sized>(&mut self, id: &L, d: &mut TextDoc, h: f32, flags: i32) -> i32 {
        let p = self.gui.s.p(0, id);
        let raw = d.fix();
        unsafe { sys::gy_textbox(p, raw, h, flags) }
    }
}
