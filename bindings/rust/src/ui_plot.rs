//! Charts (new in 1.0, feature "plot"): lines, areas, bars and scatter, two y axes, a legend, a hover readout,
//! zoom and pan. `ui.plot(..)` gives a `Plot` that borrows the data until it is dropped (that is when the
//! C side reads it: `gy_plot_end`), so a series can never outlive its slice.
use crate::sys;
use crate::text::Label;
use crate::ui_widgets::cstring;
use crate::{Color, Ui};
use core::ffi::c_int;
use core::marker::PhantomData;
use std::ffi::CString;

/// live data: the newest `cap` points, oldest first (`gy_plot_ring`); the buffers belong to the ring
pub struct PlotRing {
    x: Option<Box<[f32]>>,
    y: Box<[f32]>,
    r: sys::gy_plot_ring,
}
impl PlotRing {
    /// an empty ring of cap points; with_x false: x is the index
    pub fn new(cap: usize, with_x: bool) -> Self {
        let cap = cap.clamp(1, i32::MAX as usize);
        let mut x = if with_x { Some(vec![0.0f32; cap].into_boxed_slice()) } else { None };
        let mut y = vec![0.0f32; cap].into_boxed_slice();
        let mut r = sys::gy_plot_ring::default();
        let xp = x.as_mut().map_or(core::ptr::null_mut(), |b| b.as_mut_ptr());
        unsafe { sys::gy_plot_ring_init(&mut r, xp, y.as_mut_ptr(), cap as c_int) };
        PlotRing { x, y, r }
    }
    /// add a point; when full the oldest goes
    pub fn push(&mut self, x: f32, y: f32) {
        self.r.x = self.x.as_mut().map_or(core::ptr::null_mut(), |b| b.as_mut_ptr());
        self.r.y = self.y.as_mut_ptr();
        unsafe { sys::gy_plot_ring_push(&mut self.r, x, y) }
    }
    /// the points held
    pub fn len(&self) -> usize {
        self.r.count as usize
    }
    pub fn is_empty(&self) -> bool {
        self.r.count == 0
    }
    /// forget every point
    pub fn clear(&mut self) {
        self.r.count = 0;
        self.r.next = 0;
    }
}

/// an open chart: add series, then drop it (or call `end`) to draw. 'd: the data it reads at the end
pub struct Plot<'u, 'g, 'd> {
    ui: &'u mut Ui<'g>,
    names: Vec<CString>,
    open: bool,
    _d: PhantomData<&'d [f32]>,
}
impl<'g> Ui<'g> {
    /// a chart h DIPs high (0: the rest of the area) across the row; flags `GY_PLOT_NO_LEGEND`, `GY_PLOT_NO_HOVER`,
    /// `GY_PLOT_NO_ZOOM`, `GY_PLOT_LOCK_Y`
    pub fn plot<'u, 'd, L: Label + ?Sized>(&'u mut self, id: &L, h: f32, flags: i32) -> Plot<'u, 'g, 'd> {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_plot_begin(p, h, flags) };
        Plot { ui: self, names: Vec::new(), open: true, _d: PhantomData }
    }
    /// the last chart's view as drawn: (x0, x1, y0, y1)
    pub fn plot_view(&self) -> (f64, f64, f64, f64) {
        let (mut a, mut b, mut c, mut d) = (0.0, 0.0, 0.0, 0.0);
        unsafe { sys::gy_plot_view(&mut a, &mut b, &mut c, &mut d) };
        (a, b, c, d)
    }
    /// where the mouse was over the last chart, in data units
    pub fn plot_hover(&self) -> Option<(f64, f64)> {
        let (mut x, mut y) = (0.0, 0.0);
        if unsafe { sys::gy_plot_hover(&mut x, &mut y) } != 0 { Some((x, y)) } else { None }
    }
}
impl<'d> Plot<'_, '_, 'd> {
    fn keep(&mut self, s: &str) -> *const core::ffi::c_char {
        let c = cstring(s);
        let p = c.as_ptr();
        self.names.push(c); // the CString's buffer does not move when the Vec grows
        p
    }
    /// axis names (None: none)
    pub fn axes(&mut self, x: Option<&str>, y: Option<&str>, y2: Option<&str>) -> &mut Self {
        let xp = x.map_or(core::ptr::null(), |s| self.keep(s));
        let yp = y.map_or(core::ptr::null(), |s| self.keep(s));
        let zp = y2.map_or(core::ptr::null(), |s| self.keep(s));
        unsafe { sys::gy_plot_axes(xp, yp, zp) };
        self
    }
    /// the whole view (a double-click's goal); a pair with lo >= hi is fitted to the data
    pub fn limits(&mut self, x0: f64, x1: f64, y0: f64, y1: f64) -> &mut Self {
        unsafe { sys::gy_plot_limits(x0, x1, y0, y1) };
        self
    }
    /// the right-hand axis' whole view
    pub fn y2_limits(&mut self, y0: f64, y1: f64) -> &mut Self {
        unsafe { sys::gy_plot_y2_limits(y0, y1) };
        self
    }
    /// the next series' colour (0: the theme palette)
    pub fn color(&mut self, c: Color) -> &mut Self {
        unsafe { sys::gy_plot_color(c) };
        self
    }
    /// a series of kind `GY_PLOT_LINE` / `AREA` / `SCATTER` / `BARS`; x None: x is the index; flags `GY_PLOT_Y2`.
    /// The shorter of x and y sets the count
    pub fn series(&mut self, name: &str, kind: i32, x: Option<&'d [f32]>, y: &'d [f32], flags: i32) -> &mut Self {
        let n = x.map_or(y.len(), |x| x.len().min(y.len())).min(i32::MAX as usize) as c_int;
        let np = self.keep(name);
        let xp = x.map_or(core::ptr::null(), |x| x.as_ptr());
        match kind {
            sys::GY_PLOT_AREA => unsafe { sys::gy_plot_area(np, xp, y.as_ptr(), n, flags) },
            sys::GY_PLOT_SCATTER => unsafe { sys::gy_plot_scatter(np, xp, y.as_ptr(), n, flags) },
            sys::GY_PLOT_BARS => unsafe { sys::gy_plot_bars(np, xp, y.as_ptr(), n, flags) },
            sys::GY_PLOT_LINE => unsafe { sys::gy_plot_line(np, xp, y.as_ptr(), n, flags) },
            _ => unsafe { sys::gy_plot_series(np, kind, xp, y.as_ptr(), n, flags) },
        }
        self
    }
    pub fn line(&mut self, name: &str, x: Option<&'d [f32]>, y: &'d [f32], flags: i32) -> &mut Self {
        self.series(name, sys::GY_PLOT_LINE, x, y, flags)
    }
    pub fn area(&mut self, name: &str, x: Option<&'d [f32]>, y: &'d [f32], flags: i32) -> &mut Self {
        self.series(name, sys::GY_PLOT_AREA, x, y, flags)
    }
    pub fn scatter(&mut self, name: &str, x: Option<&'d [f32]>, y: &'d [f32], flags: i32) -> &mut Self {
        self.series(name, sys::GY_PLOT_SCATTER, x, y, flags)
    }
    pub fn bars(&mut self, name: &str, x: Option<&'d [f32]>, y: &'d [f32], flags: i32) -> &mut Self {
        self.series(name, sys::GY_PLOT_BARS, x, y, flags)
    }
    /// a ring as a series
    pub fn ring(&mut self, name: &str, kind: i32, r: &'d PlotRing, flags: i32) -> &mut Self {
        let np = self.keep(name);
        unsafe { sys::gy_plot_ring_series(np, kind, &r.r, flags) };
        self
    }
    /// draw it now (the same as dropping it)
    pub fn end(self) {}
}
impl Drop for Plot<'_, '_, '_> {
    fn drop(&mut self) {
        if self.open {
            self.open = false;
            let _ = &self.ui;
            unsafe { sys::gy_plot_end() };
        }
    }
}
