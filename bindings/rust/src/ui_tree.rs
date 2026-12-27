//! (new in 1.0) The tree view, drag and drop inside the app, box select and the property grid.
use crate::sys;
use crate::text::{Label, TextBuf};
use crate::{Rect, Ui};
use core::ffi::{c_char, c_int, c_void};

/// one node of a `treeview`: the nodes go in order, each node's children after it one depth deeper
#[derive(Clone, Debug, Default)]
pub struct TreeNode {
    pub label: String,
    pub depth: i32,
    /// `GY_TNODE_*`: GUICy sets and clears OPEN and SEL
    pub flags: i32,
    /// the node's own number for the slides (0: its index + 1)
    pub key: i32,
}

/// the app's side of a `treeview` (`gy_treestate`): flags in, cursor and the frame's events out
pub type TreeState = sys::gy_treestate;

impl<'g> Ui<'g> {
    /// a whole tree in one call (`GY_TREEVIEW_*` result flags); h DIPs (<= 0: the rest). Only the rows on
    /// screen draw. The labels are copied for the call
    pub fn treeview<L: Label + ?Sized>(&mut self, id: &L, nodes: &mut [TreeNode], h: f32, st: &mut TreeState) -> i32 {
        let p = self.gui.s.p(0, id);
        let mut text: Vec<u8> = Vec::new();
        let mut at: Vec<usize> = Vec::with_capacity(nodes.len());
        for n in nodes.iter() {
            at.push(text.len());
            text.extend(n.label.bytes().filter(|b| *b != 0));
            text.push(0);
        }
        let mut raw: Vec<sys::gy_tnode> = nodes
            .iter()
            .zip(at.iter())
            .map(|(n, a)| sys::gy_tnode { label: text[*a..].as_ptr() as *const c_char, depth: n.depth, flags: n.flags, key: n.key })
            .collect();
        let r = unsafe { sys::gy_tree_view(p, raw.as_mut_ptr(), raw.len() as c_int, h, st) };
        for (n, w) in nodes.iter_mut().zip(raw.iter()) {
            n.flags = w.flags;
        }
        r
    }
    /// after a widget: it can be dragged, carrying `data` (at most 256 bytes are kept) of `kind`; `ghost` is the
    /// floating copy's text. `true` while it is dragged
    pub fn drag_source<L: Label + ?Sized>(&mut self, kind: &L, data: &[u8], ghost: Option<&str>) -> bool {
        let k = self.gui.s.p(0, kind);
        let g = self.gui.s.opt(1, ghost);
        unsafe { sys::gy_drag_source(k, data.as_ptr() as *const c_void, data.len().min(256) as c_int, g) != 0 }
    }
    /// after a widget: it takes drags of `kind` on `sides` (`GY_DROP_*`, 0: INTO). On the drop frame: the data
    /// and the side
    pub fn drop_target<L: Label + ?Sized>(&mut self, kind: &L, sides: i32) -> Option<(Vec<u8>, i32)> {
        let k = self.gui.s.p(0, kind);
        let mut w: c_int = 0;
        let mut n: c_int = 0;
        let d = unsafe { sys::gy_drag_data(&mut n) };
        let got = unsafe { sys::gy_drop_target(k, sides, &mut w) };
        if got.is_null() {
            return None;
        }
        let v = if d.is_null() { Vec::new() } else { unsafe { core::slice::from_raw_parts(got as *const u8, n.max(0) as usize) }.to_vec() };
        Some((v, w))
    }
    /// a drag of `kind` (None: any) is on
    pub fn drag_active(&mut self, kind: Option<&str>) -> bool {
        let k = self.gui.s.opt(0, kind);
        unsafe { sys::gy_drag_active(k) != 0 }
    }
    /// the data of the drag that is on
    pub fn drag_data(&self) -> Option<Vec<u8>> {
        let mut n: c_int = 0;
        let d = unsafe { sys::gy_drag_data(&mut n) };
        (!d.is_null()).then(|| unsafe { core::slice::from_raw_parts(d as *const u8, n.max(0) as usize) }.to_vec())
    }
    /// end the drag as Esc does
    pub fn drag_cancel(&mut self) {
        unsafe { sys::gy_drag_cancel() }
    }
    /// after a region's widgets: a band dragged from no widget. 0 none, 1 drawn, 2 drawn with Ctrl or Shift (add)
    pub fn box_select<L: Label + ?Sized>(&mut self, id: &L) -> (i32, Rect) {
        let p = self.gui.s.p(0, id);
        let mut r = Rect::default();
        let on = unsafe { sys::gy_box_select(p, &mut r) };
        (on, r)
    }
    /// after a widget: Some(true) under the band, Some(false) not, None no band
    pub fn box_hit(&self) -> Option<bool> {
        match unsafe { sys::gy_box_hit() } {
            h if h < 0 => None,
            h => Some(h != 0),
        }
    }
    /// a property grid: the closure's `prop_*` rows get a name column (`name_w` a share or a width; 0: 0.4)
    pub fn propgrid<L: Label + ?Sized, R>(&mut self, id: &L, name_w: f32, f: impl FnOnce(&mut Ui) -> R) -> R {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_prop_grid_begin(p, name_w) };
        let r = f(self);
        unsafe { sys::gy_prop_grid_end() };
        r
    }
    /// a folding group of properties; the closure runs while it is open. `true` then
    pub fn prop_group<L: Label + ?Sized>(&mut self, name: &L, f: impl FnOnce(&mut Ui)) -> bool {
        let p = self.gui.s.p(0, name);
        if unsafe { sys::gy_prop_group(p) } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_prop_group_end() };
        true
    }
    pub fn prop_text<L: Label + ?Sized>(&mut self, name: &L, buf: &mut TextBuf) -> bool {
        let p = self.gui.s.p(0, name);
        let (b, cap) = buf.raw();
        unsafe { sys::gy_prop_text(p, b, cap) != 0 }
    }
    pub fn prop_float<L: Label + ?Sized>(&mut self, name: &L, v: &mut f32, step: f32, lo: f32, hi: f32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_prop_float(p, v, step, lo, hi) != 0 }
    }
    pub fn prop_int<L: Label + ?Sized>(&mut self, name: &L, v: &mut i32, lo: i32, hi: i32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_prop_int(p, v, lo, hi) != 0 }
    }
    pub fn prop_bool<L: Label + ?Sized>(&mut self, name: &L, on: &mut bool) -> bool {
        let p = self.gui.s.p(0, name);
        let mut i = *on as c_int;
        let r = unsafe { sys::gy_prop_bool(p, &mut i) };
        *on = i != 0;
        r != 0
    }
    /// `argb` straight 0xAARRGGBB
    pub fn prop_color<L: Label + ?Sized>(&mut self, name: &L, argb: &mut u32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_prop_color(p, argb) != 0 }
    }
    pub fn prop_enum<L: Label + ?Sized>(&mut self, name: &L, sel: &mut i32, items: &[&str]) -> bool {
        let p = self.gui.s.p(0, name);
        let it = self.gui.s.list(1, items);
        unsafe { sys::gy_prop_enum(p, sel, it) != 0 }
    }
}
