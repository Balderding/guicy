//! The safe layer's own tests (plans/r1.md 9.3). Everything off screen; one `Gui` at a time (one Mutex).
use guicy::{sys, Error, Fmt, Gui, Label, Rule, Table, TextBuf, Ui};
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
use std::sync::{Arc, Mutex};

static ONE: Mutex<()> = Mutex::new(());
fn lock() -> std::sync::MutexGuard<'static, ()> {
    ONE.lock().unwrap_or_else(|e| e.into_inner())
}
fn fnv(gui: &Gui) -> u64 {
    let mut x: u64 = 1469598103934665603;
    for v in [gui.width() as u64, gui.height() as u64] {
        x = (x ^ v).wrapping_mul(1099511628211);
    }
    for p in gui.pixels().unwrap() {
        for b in p.to_le_bytes() {
            x = (x ^ b as u64).wrapping_mul(1099511628211);
        }
    }
    x
}
fn off(w: i32, h: i32) -> Gui {
    let mut g = Gui::offscreen(w, h).expect("off screen");
    g.scale_set(1.0);
    g.input_time(1000);
    g.input_mouse(-100, -100);
    g
}
fn frame_of(f: impl Fn(&mut Ui)) -> u64 {
    let mut g = off(320, 80);
    for _ in 0..2 {
        g.draw(|ui| f(ui));
    }
    fnv(&g)
}

#[test]
fn one_gui_at_a_time() {
    let _l = lock();
    let a = off(64, 64);
    assert_eq!(Gui::offscreen(64, 64).err(), Some(Error::AlreadyOpen));
    drop(a);
    let mut b = off(64, 64);
    assert!(b.draw(|ui| ui.text("again")).is_some());
    assert_eq!(Gui::offscreen(0, 10).err(), Some(Error::BadSize));
    drop(b);
    assert_eq!(Gui::offscreen(20000, 10).err(), Some(Error::BadSize));
    println!("a second Gui: AlreadyOpen; after Drop a new one opens; bad sizes refused");
}

#[test]
fn strings() {
    let _l = lock();
    let ab = frame_of(|ui| ui.text("ab"));
    let cut = frame_of(|ui| ui.text("ab\0cd"));
    assert_eq!(ab, cut, "an inner NUL is cut there");
    let cs = frame_of(|ui| ui.text(c"ab"));
    assert_eq!(ab, cs, "a &CStr label draws as the &str one");
    let long: String = "0123456789abcdef".repeat(256); // 4 KB
    let h4 = frame_of(|ui| {
        ui.text(&long);
        ui.button(&long);
        ui.table_text(&long); // outside a table: refused by GUICy, never a hang
    });
    assert_ne!(h4, ab);
    // text is never a C format: "%d %s %n" is drawn as those characters, the same as the raw "%s" call
    let pct = frame_of(|ui| ui.text("%d %s %n %%"));
    let raw = frame_of(|_| unsafe { sys::gy_text(c"%s".as_ptr(), c"%d %s %n %%".as_ptr()) });
    let seven = frame_of(|_| unsafe { sys::gy_text(c"%d".as_ptr(), 7 as core::ffi::c_int) });
    assert_eq!(pct, raw);
    assert_ne!(pct, seven);
    let col = frame_of(|ui| ui.text_col(guicy::rgb(104, 196, 112), "%x %f"));
    let col_raw = frame_of(|_| unsafe { sys::gy_text_col(guicy::rgb(104, 196, 112), c"%s".as_ptr(), c"%x %f".as_ptr()) });
    assert_eq!(col, col_raw);
    // a value format GUICy would refuse is refused on the Rust side too (NULL: GUICy's default)
    let bad = frame_of(|ui| {
        let mut v = 0.5f32;
        ui.slider_ex("s", &mut v, 0.0, 1.0, 0.0, Some("%s %d"), 0);
    });
    let dflt = frame_of(|ui| {
        let mut v = 0.5f32;
        ui.slider_ex("s", &mut v, 0.0, 1.0, 0.0, None, 0);
    });
    assert_eq!(bad, dflt);
    println!("inner NUL cut; &CStr = &str; a 4 KB label; \"%d %s %n %%\" drawn as text (= raw \"%s\"); a bad value format = NULL");
}

#[test]
fn text_buf() {
    let _l = lock();
    let mut t = TextBuf::new(8);
    t.set("abcdefghijk");
    assert_eq!(t.as_str(), "abcdefg"); // 7 bytes + the NUL
    t.set("ab\u{20ac}\u{20ac}"); // 2 + 3 + 3 = 8 bytes: the second euro does not fit
    assert_eq!(t.as_str(), "ab\u{20ac}");
    t.set("x\0y");
    assert_eq!(t.as_str(), "x");
    // typing into a full edit box never passes cap
    let mut g = off(320, 80);
    let mut b = TextBuf::from_str("1234567", 8);
    let mut r = sys::gy_rect::default();
    g.draw(|ui| {
        ui.edit("Name", &mut b);
        r = ui.last_rect();
    });
    g.input_mouse((r.x + r.w - 4.0) as i32, (r.y + r.h / 2.0) as i32);
    g.draw(|ui| ui.edit("Name", &mut b));
    g.input_button(0, true);
    g.draw(|ui| ui.edit("Name", &mut b));
    g.input_button(0, false);
    g.draw(|ui| ui.edit("Name", &mut b));
    for c in "zzzz\u{20ac}".chars() {
        g.input_char(c);
        g.draw(|ui| ui.edit("Name", &mut b));
    }
    assert!(b.as_str().len() <= 7, "the edit box wrote past cap: {:?}", b.as_str());
    println!("TextBuf: cut at cap and at a character; an edit box typed into when full stays at {:?}", b.as_str());
}

#[test]
fn panic_edge() {
    let _l = lock();
    let mut g = off(320, 240);
    let mut t = Table::list(40, 0);
    let calls = AtomicUsize::new(0);
    let after = AtomicUsize::new(0);
    let panicked = AtomicBool::new(false);
    let prev = std::panic::take_hook();
    std::panic::set_hook(Box::new(|_| {}));
    // (a) caught by the app inside the frame: the frame ends normally and GUICy goes on
    g.draw(|ui| {
        let r = catch_unwind(AssertUnwindSafe(|| {
            ui.list("l", &mut t, 0.0, |row| {
                calls.fetch_add(1, Ordering::Relaxed);
                if panicked.load(Ordering::Relaxed) {
                    after.fetch_add(1, Ordering::Relaxed);
                }
                if row == 3 {
                    panicked.store(true, Ordering::Relaxed);
                    panic!("row 3 panics on purpose");
                }
                format!("row {row}")
            })
        }));
        let msg = r.err().and_then(|e| e.downcast_ref::<&str>().map(|s| s.to_string()));
        assert_eq!(msg.as_deref(), Some("row 3 panics on purpose"), "the panic was re-raised after gy_list, as itself");
    })
    .expect("a frame");
    assert_eq!(after.load(Ordering::Relaxed), 0, "the closure ran again after its panic in the same C call");
    let n0 = calls.load(Ordering::Relaxed);
    let mut seen = Vec::new();
    for _ in 0..2 {
        g.draw(|ui| {
            ui.list("l", &mut t, 0.0, |row| {
                seen.push(row);
                format!("row {row}")
            });
        })
        .expect("GUICy goes on after a caught panic");
    }
    assert!(seen.contains(&3) && seen.contains(&0), "rows after the panic: {seen:?}");
    // (b) not caught: it leaves the frame, the Gui is poisoned (no more frames), Drop shuts GUICy down
    let r = catch_unwind(AssertUnwindSafe(|| {
        g.draw(|ui| {
            ui.list("l", &mut t, 0.0, |row| if row == 1 { panic!("uncaught") } else { String::new() });
        });
    }));
    assert!(r.is_err());
    assert!(g.draw(|_| {}).is_none(), "a poisoned Gui drew a frame");
    drop(g);
    let mut g2 = off(64, 64);
    assert!(g2.draw(|ui| ui.text("after")).is_some(), "a new Gui after a poisoned one");
    // (c) a combo's item closure the same way
    let r = catch_unwind(AssertUnwindSafe(|| {
        g2.draw(|ui| {
            let mut sel = 0;
            ui.combo_find_n("c", &mut sel, 5, |i| if i == 0 { panic!("item 0") } else { format!("{i}") });
        });
    }));
    drop(g2);
    std::panic::set_hook(prev);
    // combo_find_n asks for items only when open or searching: either way no panic reached C
    let _ = r;
    println!(
        "panic edge ({}): caught at the C edge, re-raised after gy_list as itself, the closure not run again in that call; {} calls before; GUICy drew on; uncaught: poisoned, a new Gui works",
        if cfg!(debug_assertions) { "debug" } else { "release" },
        n0
    );
}

#[test]
fn on_log() {
    let _l = lock();
    let a = Arc::new(AtomicUsize::new(0));
    let b = Arc::new(AtomicUsize::new(0));
    let a2 = a.clone();
    // in place before GUICy starts: a GPU build logs the renderer's pick while it starts
    let mut g = Gui::offscreen_with_log(64, 64, Some(Box::new(move |_l: &str| {
        a2.fetch_add(1, Ordering::Relaxed);
    })))
    .unwrap();
    g.scale_set(1.0);
    for _ in 0..5 {
        g.draw(|ui| ui.text("log"));
    }
    let first = a.load(Ordering::Relaxed);
    #[cfg(feature = "gpu")]
    assert!(first > 0, "no log line while a GPU build started ({})", g.renderer_name());
    let b2 = b.clone();
    g.on_log(Some(Box::new(move |_l: &str| {
        b2.fetch_add(1, Ordering::Relaxed);
    }))); // the first closure dropped, out of C first
    assert_eq!(Arc::strong_count(&a), 1, "the replaced closure was not freed");
    g.on_log(None);
    assert_eq!(Arc::strong_count(&b), 1, "the closure was not freed by on_log(None)");
    drop(g);
    #[cfg(feature = "gpu")]
    {
        // a panicking log closure: caught at the C edge, re-raised after gy_offscreen returned (the Gui shut down
        // on the way), and a new Gui opens after it
        let prev = std::panic::take_hook();
        std::panic::set_hook(Box::new(|_| {}));
        let r = catch_unwind(AssertUnwindSafe(|| Gui::offscreen_with_log(64, 64, Some(Box::new(|_l: &str| panic!("log panics"))))));
        std::panic::set_hook(prev);
        let msg = r.as_ref().err().and_then(|e| e.downcast_ref::<&str>().copied());
        assert_eq!(msg, Some("log panics"), "the log closure's panic did not come back as itself");
        let mut g = off(64, 64);
        assert!(g.draw(|ui| ui.text("after")).is_some());
    }
    println!(
        "on_log: {first} lines while starting ({}); replaced and dropped (each freed after C let go){}",
        if cfg!(feature = "gpu") { "the GPU build's renderer pick" } else { "no GPU: nothing logs" },
        if cfg!(feature = "gpu") { "; a panicking log closure re-raised after gy_offscreen, then a new Gui" } else { "" }
    );
}

#[test]
fn waker_threads() {
    let _l = lock();
    let mut g = off(160, 60);
    let w = g.waker();
    let stop = Arc::new(AtomicBool::new(false));
    let s2 = stop.clone();
    let n = Arc::new(AtomicUsize::new(0));
    let n2 = n.clone();
    let t = std::thread::spawn(move || {
        while !s2.load(Ordering::Relaxed) {
            w.wake();
            n2.fetch_add(1, Ordering::Relaxed);
        }
        w
    });
    for i in 0..40 {
        g.draw(|ui| ui.text(&format!("frame {i}")));
    }
    stop.store(true, Ordering::Relaxed);
    let w = t.join().unwrap();
    drop(g);
    w.wake(); // after the Gui: nothing
    println!("Waker: {} wakes from another thread over 40 frames, no crash (off screen, so this proves no crash only); after Drop a no-op", n.load(Ordering::Relaxed));
}

#[test]
fn images() {
    let _l = lock();
    let mut g = off(64, 64);
    let px = vec![255u8; 8 * 8 * 4];
    assert_eq!(g.image(8, 8, &px[..10], Fmt::Rgba).err(), Some(Error::BadSize));
    let mut img = g.image(8, 8, &px, Fmt::Rgba).unwrap();
    assert_eq!(img.update(&px[..100], Fmt::Rgba), Err(Error::BadSize));
    assert!(img.update(&px, Fmt::BgraPremul).is_ok());
    drop(g); // the image outlives its Gui
    let mut g2 = off(64, 64);
    let red = vec![[30u8, 60, 200, 255]; 16 * 16].concat();
    let img2 = g2.image(16, 16, &red, Fmt::Rgba).unwrap();
    assert_eq!(img.update(&px, Fmt::Rgba), Err(Error::BadSize), "a stale image updated against a new Gui");
    drop(img); // the old Gui's image: never freed against the new one (same id perhaps)
    g2.draw(|ui| ui.image(&img2, Some((16, 16))));
    let r = g2.pixels().unwrap();
    let found = r.iter().any(|&p| p & 0xFFFFFF == 0x1E3CC8);
    assert!(found, "the new Gui's image is gone (the stale drop freed it)");
    println!("images: wrong lengths refused; a stale image neither updated nor freed against a new Gui");
}

#[test]
fn drag_area() {
    let _l = lock();
    assert_eq!(core::mem::size_of::<guicy::Drag>(), 52);
    let mut g = off(320, 200);
    let mut acc = (0.0f32, 0.0f32, 0.0f32, 0, 0);
    let mut rect = sys::gy_rect::default();
    let f = |g: &mut Gui, acc: &mut (f32, f32, f32, i32, i32), rect: &mut sys::gy_rect| {
        g.draw(|ui| {
            let d = ui.drag_area("view", 0.0, 120.0);
            *rect = ui.last_rect();
            acc.0 += d.dx[1];
            acc.1 += d.dy[1];
            acc.2 += d.wheel;
            acc.3 += d.pressed;
            acc.4 += d.released;
        });
    };
    f(&mut g, &mut acc, &mut rect);
    let (cx, cy) = ((rect.x + rect.w / 2.0) as i32, (rect.y + rect.h / 2.0) as i32);
    g.input_mouse(cx, cy);
    f(&mut g, &mut acc, &mut rect);
    g.input_button(1, true);
    f(&mut g, &mut acc, &mut rect);
    g.input_mouse(cx + 17, cy - 5);
    f(&mut g, &mut acc, &mut rect);
    g.input_mouse(cx + 300, cy + 300); // outside: still counting
    f(&mut g, &mut acc, &mut rect);
    g.input_button(1, false);
    f(&mut g, &mut acc, &mut rect);
    g.input_mouse(cx, cy);
    g.input_wheel(1.5);
    f(&mut g, &mut acc, &mut rect);
    assert_eq!((acc.0, acc.1), (300.0, 300.0), "right-drag deltas: the press point to the release point");
    assert_eq!((acc.2, acc.3, acc.4), (1.5, 2, 2), "wheel, pressed and released bits");
    println!("drag area through the safe call: right drag 300,300 DIPs over two moves (released outside), wheel 1.5");
}

#[test]
fn tables_and_rules() {
    let _l = lock();
    use guicy::Column;
    let mut g = off(320, 240);
    let mut list = Table::list(10, 0); // no columns: cols NULL and ncols 0
    let mut rows = Vec::new();
    g.draw(|ui| {
        ui.list("l", &mut list, 0.0, |r| {
            rows.push(r);
            format!("{r}")
        });
    });
    assert!(!rows.is_empty() && unsafe { (*list.as_raw()).cols.is_null() && (*list.as_raw()).ncols == 0 });
    let mut t = Table::new(&[Column::new("A", 80.0), Column::new("B", 80.0)], 5, sys::GY_TABLE_MULTI);
    assert_eq!(t.selection().len(), 5);
    let f = g.draw(|ui| ui.table("t", &mut t, 0.0, |ui, rows| for i in rows { ui.table_row(i); ui.table_text("a"); ui.table_text("b"); })).unwrap();
    let line = t.save().expect("a table line");
    assert!(line.starts_with("gyt1:") && t.load(&line), "table line {line}");
    assert!(!t.set_order(vec![1, 2]), "a short order was taken");
    assert!(t.set_order(vec![4, 3, 2, 1, 0]));
    drop(g);
    // a rule with and without tab_of (copied by GUICy: the &str may go at once)
    let mut g = off(400, 300);
    {
        let name = String::from("A");
        g.tile_rule("B", &Rule { tab_of: Some(&name), ..Default::default() });
    }
    g.tile_rule("C", &Rule { side: sys::GY_SIDE_RIGHT, w: 100.0, ..Default::default() });
    for _ in 0..2 {
        g.draw(|ui| {
            for n in ["A", "B", "C"] {
                if ui.tile(n) {
                    ui.text(n);
                }
            }
        });
    }
    let line = g.tiles_save().expect("a layout line");
    assert!(line.starts_with("gy2:"), "{line}");
    let shown: Vec<bool> = {
        let mut v = Vec::new();
        g.draw(|ui| {
            for n in ["A", "B", "C"] {
                ui.tile(n);
                v.push(ui.tile_rect(n).is_some());
            }
        });
        v
    };
    assert_eq!(shown, vec![true, false, true], "B should be a hidden tab of A's stack");
    println!("a list through Table with no columns; table flags {f}, line round trip; rules with and without tab_of: {line}");
}

#[test]
fn t5_tiles() {
    let _l = lock();
    let mut g = off(600, 400);
    assert!(!g.tiles_template(Some("H0.500({left}")), "a broken template was taken");
    assert!(g.tiles_template(Some("H0.500({left},<docs>V0.500({right},{log}))")));
    {
        let (sl, rg) = (String::from("left"), String::from("docs"));
        g.tile_rule("A", &Rule { slot: Some(&sl), ..Default::default() });
        g.tile_rule("B", &Rule { slot: Some("right"), region: Some(&rg), ..Default::default() });
    }
    let opt = sys::GY_TILES_CLOSED_STRIP | sys::GY_TILES_FOCUS_BORDER;
    assert_eq!(g.tiles_options_get(), opt);
    g.tiles_options(opt | sys::GY_TILES_FOCUS_MOUSE);
    assert_eq!(g.tiles_options_get(), opt | sys::GY_TILES_FOCUS_MOUSE);
    g.tiles_options(opt);
    g.tiles_gaps(4.0, 2.0);
    let mut seen = (false, false, false);
    for i in 0..3 {
        g.draw(|ui| {
            let a = ui.tile("A");
            if a {
                ui.text("A");
            }
            let b = ui.tile("B");
            if b {
                ui.text("B");
            }
            if i == 1 {
                ui.tile_focus("A");
            }
            if i == 2 {
                seen = (a && b, ui.tile_attention("B", true), ui.tile_attention_get("B"));
            }
        });
    }
    assert_eq!(seen, (true, true, true), "both slots shown, B's dot set");
    let line = g.tiles_save().expect("a layout line");
    assert!(line.contains("{left") && line.contains("<docs>"), "{line}");
    assert!(g.tiles_closed().is_empty(), "nothing closed by the user");
    let r = g.draw(|ui| {
        ui.tile_attention("B", false);
        (ui.tile_attention_get("B"), ui.tile_reopen("A"))
    });
    assert_eq!(r, Some((false, false)), "the dot gone; A is not user-closed");
    assert!(g.tiles_template(None));
    println!("template, slot and region rules, options, gaps, attention, closed, reopen: {line}");
}

#[cfg(feature = "tiling_full")]
#[test]
fn t3_workspaces() {
    let _l = lock();
    let mut g = off(600, 400);
    g.workspaces(3);
    let names = ["Main", "Log", "Help"];
    for _ in 0..3 {
        g.draw(|ui| {
            for n in names {
                if ui.tile(n) {
                    ui.text(n);
                }
            }
        });
    }
    g.tile_pin("Help", true);
    let r = g.draw(|ui| {
        let w1 = ui.workspace();
        let sent = ui.tile_send("Log", 2);
        let (lw, hw) = (ui.tile_workspace("Log"), ui.tile_workspace("Help"));
        let set = ui.workspace_set(2) && ui.workspace() == 2;
        let past = ui.workspace_set(4);
        let nobody = ui.tile_workspace("Nobody");
        (w1, sent, lw, hw, set, past, nobody)
    });
    assert_eq!(r, Some((1, true, 2, 0, true, false, -1)), "workspace, send, where, the pin, the switch, past n, unknown");
    for _ in 0..2 {
        g.draw(|ui| {
            for n in names {
                if ui.tile(n) {
                    ui.text(n);
                }
            }
        });
    }
    let line = g.tiles_save().expect("a layout line");
    let mut c = vec![0u8; sys::GY_TILES_LINE as usize];
    let n = unsafe { sys::gy_tiles_save(c.as_mut_ptr() as *mut std::os::raw::c_char, c.len() as i32) };
    let cl = unsafe { std::ffi::CStr::from_ptr(c.as_ptr() as *const std::os::raw::c_char) }.to_str().unwrap().to_string();
    assert!(n == 1 && line.len() >= cl.len() && line == cl, "the crate's line {line} and C's {cl}");
    assert!(line.starts_with("gy2:v1:W2;P"), "{line}");
    println!("workspaces 3, a send, a pin, a switch: {line}");
}

#[test]
fn label_trait() {
    fn takes<L: Label + ?Sized>(_: &L) {}
    takes("str");
    takes(&String::from("string"));
    takes(c"cstr");
    takes(&std::ffi::CString::new("cstring").unwrap());
}

#[test]
fn menus() {
    // W2 (R9.10): a bar with a menu, a check row and a radio row; F10 then Enter picks through the safe layer
    let _l = lock();
    let mut g = off(400, 300);
    let (mut picked, mut wrap, mut size, mut active) = (0, false, 0, false);
    let mut frame = |g: &mut Gui, picked: &mut i32, wrap: &mut bool, size: &mut i32, active: &mut bool| {
        g.draw(|ui| {
            ui.menubar(|ui| {
                ui.menu("&File", |ui| {
                    if ui.menu_item("&New\tCtrl+N") {
                        *picked += 1;
                    }
                    ui.menu_divider();
                    ui.menu_check("&Wrap", wrap);
                    ui.menu_radio("&Small", size, 0);
                    ui.menu_radio("&Large", size, 1);
                });
            });
            *active = ui.menu_active();
        });
    };
    let mut key = |g: &mut Gui, k: i32| {
        g.input_key(k, true);
        frame(g, &mut picked, &mut wrap, &mut size, &mut active);
        g.input_key(k, false);
        frame(g, &mut picked, &mut wrap, &mut size, &mut active);
        frame(g, &mut picked, &mut wrap, &mut size, &mut active);
        (picked, wrap, size, active)
    };
    let s = key(&mut g, 0);
    assert!(!s.3, "no menu at rest");
    let s = key(&mut g, guicy::key::F10);
    assert!(s.3, "menu_active after F10");
    key(&mut g, guicy::key::ENTER);
    let s = key(&mut g, guicy::key::ENTER);
    assert_eq!((s.0, s.3), (1, false), "F10, Enter, Enter picked New and closed the menus");
    key(&mut g, guicy::key::F10);
    key(&mut g, guicy::key::ENTER);
    let s = key(&mut g, 'W' as i32);
    assert_eq!((s.1, s.3), (true, false), "w flipped the check");
    key(&mut g, guicy::key::F10);
    key(&mut g, guicy::key::ENTER);
    let s = key(&mut g, 'L' as i32);
    assert_eq!(s.2, 1, "l chose Large");
    assert!(guicy::key::APPS == 0x5D);
    println!("menubar, menu, menu_item, menu_check, menu_radio, menu_divider, menu_active: {:?}", s);
}
