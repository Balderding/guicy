//! The log view (new in 1.0). `Log` owns a `gy_log` and stays on the UI thread; `LogSender` (from
//! `Log::sender`) is `Send + Sync` and adds lines from any thread through `gy_log_add_mt`. The log's memory
//! goes when the `Log` and every sender are gone.
use crate::sys;
use crate::text::Label;
use crate::Ui;
use core::ffi::{c_char, c_int, CStr};
use core::marker::PhantomData;
use std::cell::UnsafeCell;
use std::ffi::CString;
use std::sync::Arc;

struct Inner(UnsafeCell<sys::gy_log>);
// SAFETY: other threads only call gy_log_add_mt, which takes the log's own lock; every other call goes
// through `Log`, which is !Send and so stays on the thread that made it
unsafe impl Send for Inner {}
unsafe impl Sync for Inner {}
impl Drop for Inner {
    fn drop(&mut self) {
        unsafe { sys::gy_log_free(self.0.get()) }
    }
}

static PCT_S: &[u8; 3] = b"%s\0";
fn cs(s: &str) -> CString {
    CString::new(s.replace('\0', " ")).unwrap_or_default()
}

/// lines of text, each of a kind (`GY_LOG_*`), shown by [`Ui::log_view`]
pub struct Log {
    inner: Arc<Inner>,
    _ui: PhantomData<*const ()>,
}
/// adds lines to a [`Log`] from any thread (a frame is asked for with `gy_wake`)
#[derive(Clone)]
pub struct LogSender {
    inner: Arc<Inner>,
}
impl LogSender {
    pub fn add(&self, kind: i32, text: &str) {
        let c = cs(text);
        unsafe { sys::gy_log_add_mt(self.inner.0.get(), kind, c.as_ptr()) }
    }
}
impl Log {
    /// a log of at most max_lines (<= 0: 1,000,000); None: out of memory
    pub fn new(max_lines: i32) -> Option<Log> {
        let inner = Arc::new(Inner(UnsafeCell::new(sys::gy_log::default())));
        if unsafe { sys::gy_log_init(inner.0.get(), max_lines) } == 0 {
            return None;
        }
        Some(Log { inner, _ui: PhantomData })
    }
    fn g(&self) -> *mut sys::gy_log {
        self.inner.0.get()
    }
    /// a handle for other threads
    pub fn sender(&self) -> LogSender {
        LogSender { inner: self.inner.clone() }
    }
    /// one line per piece between line breaks
    pub fn add(&mut self, kind: i32, text: &str) {
        let c = cs(text);
        unsafe { sys::gy_log_addf(self.g(), kind, PCT_S.as_ptr() as *const c_char, c.as_ptr()) }
    }
    /// add without the 1 kB limit of a formatted line
    pub fn add_long(&mut self, kind: i32, text: &str) {
        let c = cs(text);
        unsafe { sys::gy_log_add(self.g(), kind, c.as_ptr()) }
    }
    /// take the other threads' lines now; how many
    pub fn drain(&mut self) -> i32 {
        unsafe { sys::gy_log_drain(self.g()) }
    }
    pub fn clear(&mut self) {
        unsafe { sys::gy_log_clear(self.g()) }
    }
    /// lines of that kind held (-1: all)
    pub fn count(&self, kind: i32) -> i32 {
        unsafe { sys::gy_log_count(self.g(), kind) }
    }
    /// lines the filter and the search let through
    pub fn shown(&mut self) -> i32 {
        unsafe { sys::gy_log_shown(self.g()) }
    }
    /// the line number of shown row
    pub fn shown_line(&mut self, row: i32) -> Option<i32> {
        let n = unsafe { sys::gy_log_shown_line(self.g(), row) };
        if n < 0 { None } else { Some(n) }
    }
    /// line i (0 the oldest) and its kind
    pub fn line(&self, i: i32) -> Option<(String, i32)> {
        let mut k: c_int = -1;
        let p = unsafe { sys::gy_log_line(self.g(), i, &mut k) };
        if p.is_null() {
            return None;
        }
        Some((unsafe { CStr::from_ptr(p) }.to_string_lossy().into_owned(), k))
    }
    /// the kinds shown (`GY_LOG_SHOW_*`) and the search text (None: unchanged)
    pub fn filter(&mut self, show: i32, search: Option<&str>) {
        let c = search.map(cs);
        unsafe { sys::gy_log_filter(self.g(), show, c.as_ref().map_or(core::ptr::null(), |c| c.as_ptr())) }
    }
    /// 1 / 0: follow the newest line or not; -1 only asks
    pub fn follow(&mut self, on: i32) -> bool {
        unsafe { sys::gy_log_follow(self.g(), on) != 0 }
    }
    /// the shown lines to the clipboard; how many
    pub fn copy(&mut self) -> i32 {
        unsafe { sys::gy_log_copy(self.g()) }
    }
}

impl<'g> Ui<'g> {
    /// the log's bar and lines, h DIPs high (<= 0: the rest); `GY_LOG_NOBAR`; returns `GY_TABLE_*` flags
    pub fn log_view<L: Label + ?Sized>(&mut self, id: &L, log: &mut Log, h: f32, flags: i32) -> i32 {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_log_view(p, log.g(), h, flags) }
    }
}
