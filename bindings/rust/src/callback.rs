//! Callbacks from C into Rust, and the panic edge (plans/r1.md 7.5, section 21).
//!
//! Every trampoline runs the closure inside `catch_unwind`: a panic never unwinds into a C frame. The payload is
//! kept here; the trampoline gives C a safe value ("" or nothing), later calls in the same C call return ""
//! without running the closure, and the safe method that called into C re-raises the payload with
//! `resume_unwind` once the C call has returned, so the panic goes on in Rust with no C frame on the stack.
//! With `panic = "unwind"` (the only setting the crate supports on windows-gnu, see the README) this is what
//! keeps panics out of C; Rust's own abort on an unwind out of an `extern "C" fn` is the last guard.
use core::cell::RefCell;
use core::ffi::{c_char, c_int, c_void, CStr};
use std::any::Any;
use std::panic::{catch_unwind, resume_unwind, AssertUnwindSafe};

thread_local! {
    static PAYLOAD: RefCell<Option<Box<dyn Any + Send>>> = const { RefCell::new(None) };
}

pub(crate) fn pending() -> bool {
    PAYLOAD.with(|p| p.borrow().is_some())
}
fn store(e: Box<dyn Any + Send>) {
    PAYLOAD.with(|p| {
        let mut p = p.borrow_mut();
        if p.is_none() {
            *p = Some(e);
        }
    });
}
pub(crate) fn take() -> Option<Box<dyn Any + Send>> {
    PAYLOAD.with(|p| p.borrow_mut().take())
}
/// after a C call that may have called a trampoline: the closure's panic goes on here
pub(crate) fn rethrow() {
    if let Some(e) = take() {
        resume_unwind(e);
    }
}

static EMPTY: [u8; 1] = [0];

/// a row-text closure (gy_list, gy_combo_find_n) with the buffer its answer lives in until the next call
pub(crate) struct TextCtx<'a> {
    pub(crate) f: &'a mut dyn FnMut(i32) -> String,
    pub(crate) buf: Vec<u8>,
}
pub(crate) unsafe extern "C" fn text_tramp(u: *mut c_void, row: c_int) -> *const c_char {
    if u.is_null() || pending() {
        return EMPTY.as_ptr() as *const c_char;
    }
    let ctx = &mut *(u as *mut TextCtx);
    match catch_unwind(AssertUnwindSafe(|| (ctx.f)(row))) {
        Ok(s) => {
            crate::text::fill(&mut ctx.buf, &s);
            ctx.buf.as_ptr() as *const c_char
        }
        Err(e) => {
            store(e);
            EMPTY.as_ptr() as *const c_char
        }
    }
}

/// the log closure: boxed, owned by the `Gui`, taken out of C before it is freed
pub(crate) type LogFn = Box<dyn FnMut(&str)>;
pub(crate) unsafe extern "C" fn log_tramp(line: *const c_char, u: *mut c_void) {
    if u.is_null() || pending() {
        return;
    }
    let f = &mut *(u as *mut LogFn);
    let s = if line.is_null() { String::new() } else { CStr::from_ptr(line).to_string_lossy().into_owned() };
    if let Err(e) = catch_unwind(AssertUnwindSafe(|| f(&s))) {
        store(e);
    }
}
