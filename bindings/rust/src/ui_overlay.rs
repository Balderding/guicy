//! Inner windows and in-app modal dialogs (not with the `no_overlay` feature).
use crate::sys;
use crate::text::Label;
use crate::{Rect, Ui};
use core::ffi::c_int;

impl<'g> Ui<'g> {
    /// an inner window; `open`: None for no close button, else it shows while `*open` (its close button sets it
    /// false). `r` is the app's (a user move or resize writes it). The closure runs while it is shown
    pub fn window<L: Label + ?Sized>(&mut self, title: &L, open: Option<&mut bool>, r: &mut Rect, flags: i32, f: impl FnOnce(&mut Ui)) -> bool {
        let t = self.gui.s.p(0, title);
        let shown = match open {
            Some(o) => {
                let mut i = *o as c_int;
                let s = unsafe { sys::gy_window_begin(t, &mut i, r, flags) };
                *o = i != 0;
                s
            }
            None => unsafe { sys::gy_window_begin(t, core::ptr::null_mut(), r, flags) },
        };
        if shown == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_window_end() };
        true
    }
    /// bring it to the front (next frame)
    pub fn window_raise<L: Label + ?Sized>(&mut self, title: &L) {
        let t = self.gui.s.p(0, title);
        unsafe { sys::gy_window_raise(t) }
    }
    /// open a modal (they stack, 4 deep)
    pub fn modal_open<L: Label + ?Sized>(&mut self, id: &L) {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_modal_open(p) }
    }
    /// the modal's body while it is open; `false` when closed (treat a user close as Cancel)
    pub fn modal<L: Label + ?Sized, T: Label + ?Sized>(&mut self, id: &L, title: &T, w: f32, flags: i32, f: impl FnOnce(&mut Ui)) -> bool {
        let p = self.gui.s.p(0, id);
        let t = self.gui.s.p(1, title);
        if unsafe { sys::gy_modal_begin(p, t, w, flags) } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_modal_end() };
        true
    }
    /// close the top modal (your OK / Cancel)
    pub fn modal_close(&mut self) {
        unsafe { sys::gy_modal_close() }
    }
}
