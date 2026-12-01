//! The panic edge in a real binary (plans/r1.md 21): built with the release profile (panic = "unwind", lto,
//! opt-level z, strip) by test.cmd, which runs it off screen. A list closure panics inside gy_list; the panic
//! is caught at the C edge, re-raised after gy_list returns, caught by the app, and GUICy draws on.
#![windows_subsystem = "windows"]
use std::panic::{catch_unwind, AssertUnwindSafe};

fn main() {
    std::panic::set_hook(Box::new(|_| {}));
    let mut gui = guicy::Gui::offscreen(320, 240).expect("off screen");
    gui.scale_set(1.0);
    let mut t = guicy::Table::list(30, 0);
    let mut caught = false;
    let mut after = 0;
    gui.draw(|ui| {
        let r = catch_unwind(AssertUnwindSafe(|| {
            ui.list("l", &mut t, 0.0, |row| if row == 2 { panic!("row 2") } else { format!("row {row}") })
        }));
        caught = matches!(r.err().and_then(|e| e.downcast_ref::<&str>().copied()), Some("row 2"));
    });
    for _ in 0..2 {
        gui.draw(|ui| {
            ui.list("l", &mut t, 0.0, |row| {
                after += 1;
                format!("row {row}")
            });
        });
    }
    let profile = if cfg!(debug_assertions) { "debug" } else { "release" };
    let unwind = cfg!(panic = "unwind");
    println!("panic_edge ({profile}, panic = {}): caught and re-raised after gy_list: {caught}; rows drawn after: {after}",
             if unwind { "unwind" } else { "abort" });
    let ok = caught && after > 0 && unwind;
    if !ok {
        println!("FAIL panic_edge");
    }
    std::process::exit(if ok { 0 } else { 1 });
}
