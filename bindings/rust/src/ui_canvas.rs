//! Images and the canvas (DIPs from the window's top-left; draw into `last_rect()` or a tile's rect).
use crate::sys;
use crate::text::Label;
use crate::{Color, Image, Rect, Ui};
use core::ffi::c_int;

impl<'g> Ui<'g> {
    /// an image widget, w x h DIPs, nearest (None: the image's own pixels, 1:1)
    pub fn image(&mut self, img: &Image, size: Option<(i32, i32)>) {
        let id = if self.live(img) { img.id() } else { 0 };
        let (w, h) = size.unwrap_or((sys::GY_IMG_DEVICE_PX, sys::GY_IMG_DEVICE_PX));
        unsafe { sys::gy_image(id, w, h) }
    }
    /// an image into r; smooth: bilinear
    pub fn canvas_image(&mut self, img: &Image, r: Rect, smooth: bool) {
        if !self.live(img) {
            return;
        }
        unsafe { sys::gy_canvas_image(img.id(), r, smooth as c_int) }
    }
    pub fn canvas_rect(&mut self, r: Rect, fill: Color, radius: f32) {
        unsafe { sys::gy_canvas_rect(r, fill, radius) }
    }
    pub fn canvas_box(&mut self, r: Rect, fill: Color, border: Color, radius: f32, border_w: f32) {
        unsafe { sys::gy_canvas_box(r, fill, border, radius, border_w) }
    }
    pub fn canvas_circle(&mut self, cx: i32, cy: i32, r: i32, c: Color) {
        unsafe { sys::gy_canvas_circle(cx, cy, r, c) }
    }
    pub fn canvas_line(&mut self, x0: f32, y0: f32, x1: f32, y1: f32, width: f32, c: Color) {
        unsafe { sys::gy_canvas_line(x0, y0, x1, y1, width, c) }
    }
    pub fn canvas_dash(&mut self, x0: f32, y0: f32, x1: f32, y1: f32, width: f32, dash: f32, c: Color) {
        unsafe { sys::gy_canvas_dash(x0, y0, x1, y1, width, dash, c) }
    }
    /// x, y = the top-left of the line
    pub fn canvas_text<L: Label + ?Sized>(&mut self, x: i32, y: i32, s: &L, c: Color) {
        let p = self.gui.s.p(0, s);
        unsafe { sys::gy_canvas_text(x, y, p, c) }
    }
    /// a filled polygon: points (x, y), any shape, non-zero winding
    pub fn canvas_poly(&mut self, xy: &[(f32, f32)], fill: Color) {
        let flat: Vec<f32> = xy.iter().flat_map(|&(x, y)| [x, y]).collect();
        unsafe { sys::gy_canvas_poly(flat.as_ptr(), xy.len() as c_int, fill) }
    }
    /// an ellipse: fill (0: none), a border inside its edge, dashed with dash > 0
    pub fn canvas_ellipse(&mut self, cx: f32, cy: f32, rx: f32, ry: f32, fill: Color, border: Color, border_w: f32, dash: f32) {
        unsafe { sys::gy_canvas_ellipse(cx, cy, rx, ry, fill, border, border_w, dash) }
    }
}
