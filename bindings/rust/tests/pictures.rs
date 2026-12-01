//! Picture tests (plans/r1.md 9.2): scenes drawn from Rust through the safe layer, off screen, hashed as gytest
//! hashes (fnv64 over w, h and the bytes) and compared with the line of the same name in tests/golden/hashes.txt
//! (read at run time, never copied). Every frame is written to work/out/rust/<name>.bmp for eyes.
use guicy::{Gui, Ui};
use std::sync::Mutex;

static ONE: Mutex<()> = Mutex::new(());

fn root() -> std::path::PathBuf {
    std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../..")
}
fn golden(name: &str) -> Option<u64> {
    let t = std::fs::read_to_string(root().join("tests/golden/hashes.txt")).expect("tests/golden/hashes.txt");
    t.lines().find_map(|l| {
        let mut it = l.split_whitespace();
        (it.next() == Some(name)).then(|| it.next().and_then(|h| u64::from_str_radix(h, 16).ok())).flatten()
    })
}
fn fnv64(gui: &Gui) -> u64 {
    let (w, h) = (gui.width(), gui.height());
    let mut x: u64 = 1469598103934665603;
    for v in [w as u64, h as u64] {
        x = (x ^ v).wrapping_mul(1099511628211);
    }
    for p in gui.pixels().expect("a frame") {
        for b in p.to_le_bytes() {
            x = (x ^ b as u64).wrapping_mul(1099511628211);
        }
    }
    x
}
/// test.cmd's MinGW gcc run sets GUICY_R1_GCC=1 and GUICY_ISA=sse2: gcc 16 spills AVX2 registers with an aligned
/// vmovdqa to a stack that Win64 aligns to 16 only (gy__row_avx2 crashes, a GUICy finding, plans/r1.md report),
/// so that run checks the scalar and SSE2 kernels
fn gcc_run() -> bool {
    std::env::var("GUICY_R1_GCC").as_deref() == Ok("1")
}
fn env_clean() {
    assert!(std::env::var_os("GUICY_RENDER").is_none(), "GUICY_RENDER set: the goldens assume CPU kernels");
    assert!(std::env::var_os("GUICY_ISA").is_none() || gcc_run(), "GUICY_ISA set: the goldens assume it is not");
}
fn shot(gui: &mut Gui, name: &str) {
    let d = root().join("work/out/rust");
    let _ = std::fs::create_dir_all(&d);
    gui.shot(&d.join(format!("{name}.bmp")).to_string_lossy());
}
/// draws the scene with the scalar, SSE2 and AVX2 kernels: the same hash from each, and that hash is the golden
fn check(name: &str, mut run: impl FnMut(i32) -> Gui) -> u64 {
    env_clean();
    let mut hs = Vec::new();
    let kernels = if gcc_run() { 2 } else { 3 };
    for isa in 0..kernels {
        let mut g = run(isa);
        hs.push(fnv64(&g));
        if isa == kernels - 1 {
            shot(&mut g, name);
        }
    }
    assert!(hs.iter().all(|&h| h == hs[0]), "{name}: the kernels differ: {hs:x?}");
    match golden(name) {
        Some(want) => assert_eq!(hs[0], want, "{name}: {:016x}, golden {want:016x} (picture in work/out/rust/{name}.bmp)", hs[0]),
        None => panic!("{name}: no golden line; the frame {:016x} is in work/out/rust/{name}.bmp (look at it first)", hs[0]),
    }
    println!("{name}: {:016x} = golden ({kernels} kernels{})", hs[0], if gcc_run() { ", gcc: AVX2 left out" } else { "" });
    hs[0]
}
fn open(w: i32, h: i32, isa: i32) -> Gui {
    let mut g = Gui::offscreen(w, h).expect("off screen");
    assert_eq!(g.isa_set(isa), isa, "kernel {isa} not available");
    g
}

// --- gytest's widget scene (tests/gytest.c scene()), line for line -----------------------------------------
struct S {
    a: bool,
    b: bool,
    sel: i32,
}
fn scene(ui: &mut Ui, s: &mut S) {
    let three = [110.0, 110.0, -1.0];
    ui.text("GUICy: widgets, step 2");
    ui.row(&three);
    ui.button("Build");
    ui.button("Stop##1");
    ui.button("Open folder");
    ui.row(&[0.5, -1.0]);
    ui.check("Pixel look", &mut s.a);
    ui.check("Textures", &mut s.b);
    ui.row(&three);
    if ui.select("Small", s.sel == 0) {
        s.sel = 0;
    }
    if ui.select("Medium", s.sel == 1) {
        s.sel = 1;
    }
    if ui.select("Large", s.sel == 2) {
        s.sel = 2;
    }
    ui.row(&[]);
    let th = ui.theme();
    ui.text_col(th.heading, "Disabled:");
    ui.row(&three);
    let mut a = s.a;
    ui.disabled(|ui| {
        ui.button("Stop##2");
        ui.check("Off", &mut a);
        ui.select("Chosen", true);
    });
    ui.row(&[]);
    ui.text_col(th.text_dim, &format!("Unicode: caf\u{e9}, na\u{ef}ve, \u{20ac} 12.50, {:.2}", 3.14159));
}
fn scene_at(isa: i32, mx: i32, my: i32, press: bool) -> Gui {
    let mut g = open(420, 250, isa);
    let mut s = S { a: false, b: true, sel: 1 };
    g.input_mouse(mx, my);
    g.draw(|ui| scene(ui, &mut s));
    if press {
        g.input_button(0, true);
        g.draw(|ui| scene(ui, &mut s));
    }
    g.draw(|ui| scene(ui, &mut s));
    g
}

#[test]
fn widgets() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    check("widgets", |isa| scene_at(isa, -100, -100, false));
    check("button_hot", |isa| scene_at(isa, 60, 56, false));
    check("check_hot", |isa| scene_at(isa, 40, 90, false));
    check("button_down", |isa| scene_at(isa, 60, 56, true));
}

#[test]
fn blank() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    check("blank", |isa| {
        let mut g = open(256, 160, isa);
        g.draw(|_| {});
        g
    });
}

// --- tests/v1_tests.inc's tile_layout: four tiles, each its name and a button -------------------------------
#[test]
fn tile_layout() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    check("tile_layout", |isa| {
        let mut g = open(720, 460, isa);
        g.input_time(1000);
        g.input_mouse(-100, -100);
        let mut first = true;
        for _ in 0..3 {
            g.draw(|ui| {
                if first {
                    ui.tile_close("Extra");
                    first = false;
                }
                for n in ["Picker", "Preview", "Log", "Settings"] {
                    if ui.tile(n) {
                        ui.text(n);
                        ui.button(n);
                    }
                }
                let _ = ui.key_pressed('D' as i32);
                let _ = ui.key_pressed(guicy::key::code(guicy::key::MOD_ALT, guicy::key::LEFT));
            });
        }
        g
    });
}

// --- tests/a1_tests.inc's a1_shapes: polygons and ellipses at 125 % ------------------------------------------
#[test]
fn a1_shapes() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    let pts = |v: &[f32]| v.chunks(2).map(|p| (p[0], p[1])).collect::<Vec<_>>();
    let star = pts(&[100., 20., 124., 90., 64., 46., 136., 46., 76., 90.]);
    let l = pts(&[160., 20., 230., 20., 230., 45., 185., 45., 185., 110., 160., 110.]);
    let bow = pts(&[20., 120., 80., 160., 80., 120., 20., 160.]);
    let touch = pts(&[100., 120., 140., 120., 120., 140., 140., 160., 100., 160., 120., 140.]);
    check("a1_shapes", |isa| {
        let mut g = open(400, 225, isa);
        g.input_time(1000);
        g.scale_set(1.25);
        for _ in 0..2 {
            g.draw(|ui| {
                let t = ui.theme();
                ui.canvas_poly(&star, t.accent);
                ui.canvas_poly(&l, t.good);
                ui.canvas_poly(&bow, t.warn);
                ui.canvas_poly(&touch, t.text);
                ui.canvas_ellipse(40., 60., 30., 20., t.accent, 0, 0., 0.);
                ui.canvas_ellipse(270., 60., 30., 40., 0, t.text, 2., 0.);
                ui.canvas_ellipse(270., 140., 40., 25., 0, t.warn, 2., 6.);
                ui.canvas_ellipse(200., 140., 25., 25., t.field, t.good, 3., 0.);
            });
        }
        g
    });
}

// --- tests/w1_tests.inc's w1_list: the 5-column table for two frames, then a striped list ------------------
#[test]
fn w1_list() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    use guicy::{sys, Column, Table};
    check("w1_list", |isa| {
        let mut g = open(320, 260, isa);
        g.input_time(1000);
        g.scale_set(1.0);
        let cols = [
            Column::new("Name", 120.).flags(sys::GY_COLUMN_SORT),
            Column::new("Size", 90.).flags(sys::GY_COLUMN_SORT | sys::GY_COLUMN_RIGHT),
            Column::new("Type", 80.).flags(sys::GY_COLUMN_SORT),
            Column::new("Date", 110.),
            Column::new("Notes", 160.).flags(sys::GY_COLUMN_STRETCH),
        ];
        let cols: Vec<Column> = cols.into_iter().map(|mut c| { c.def = c.w; c }).collect();
        let mut t = Table::new(&cols, 40, 0);
        t.set_frozen(1);
        g.input_mouse(-100, -100);
        for _ in 0..2 {
            g.draw(|ui| {
                ui.text("Files");
                ui.table("files", &mut t, 0.0, |ui, rows| {
                    for i in rows {
                        ui.table_row(i);
                        ui.table_text(&format!("row {i:08}"));
                        ui.table_text(&format!("{i:08}"));
                        ui.table_text(&format!("t{:02}", i % 100));
                        ui.table_text(&format!("2026-{:02}-{:02}", i % 12 + 1, i % 28 + 1));
                        ui.table_text(&format!("note {i:08}"));
                    }
                });
            });
        }
        t.set_columns(&[]);
        t.set_flags(sys::GY_TABLE_STRIPES);
        t.set_cursor(2);
        g.input_mouse(60, 150);
        for _ in 0..2 {
            g.draw(|ui| {
                ui.text("Files");
                ui.list("files", &mut t, 0.0, |r| format!("item {r:08}"));
            });
        }
        g
    });
}

// --- R1's own scenes: hello (C's twin in the same process) and a modal -------------------------------------
#[cfg(guicy_r1tests)]
#[link(name = "guicy_r1test", kind = "static")]
extern "C" {
    fn r1_c_hello(clicks: i32) -> u64;
    fn r1_c_modal() -> u64;
}
fn hello(ui: &mut Ui, clicks: i32) {
    ui.text(&format!("Clicked {clicks} times"));
    ui.button("Click me");
}
fn hello_rust(isa: i32) -> Gui {
    let mut g = open(320, 120, isa);
    g.scale_set(1.0);
    g.input_mouse(-100, -100);
    g.input_time(1000);
    for _ in 0..3 {
        g.draw(|ui| hello(ui, 0));
    }
    g
}
#[cfg(not(feature = "no_overlay"))]
fn modal_rust(isa: i32) -> Gui {
    let mut g = open(420, 250, isa);
    g.scale_set(1.0);
    g.input_mouse(-100, -100);
    g.input_time(1000);
    for k in 0..3 {
        g.draw(|ui| {
            ui.text("Behind the dialog");
            ui.button("Under");
            if k == 0 {
                ui.modal_open("ask");
            }
            ui.modal("ask", "Delete the picture?", 300.0, 0, |ui| {
                ui.text("It can't be undone.");
                ui.row(&[0.5, -1.0]);
                ui.button("Cancel");
                ui.button_accent("Delete");
            });
        });
    }
    g
}

#[test]
fn r1_hello() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    let h = check("r1_hello", hello_rust);
    #[cfg(guicy_r1tests)]
    {
        let _g = open(320, 120, if gcc_run() { 1 } else { 2 });
        let c = unsafe { r1_c_hello(0) };
        assert_eq!(c, h, "r1_hello: C {c:016x}, Rust {h:016x}");
        println!("r1_hello: C's twin {c:016x} = Rust's");
    }
    #[cfg(not(guicy_r1tests))]
    println!("SKIP r1_hello's C twin: GUICY_R1_TESTS not set ({h:016x})");
}

#[cfg(not(feature = "no_overlay"))]
#[test]
fn r1_modal() {
    let _l = ONE.lock().unwrap_or_else(|e| e.into_inner());
    let h = check("r1_modal", modal_rust);
    #[cfg(guicy_r1tests)]
    {
        let _g = open(420, 250, if gcc_run() { 1 } else { 2 });
        let c = unsafe { r1_c_modal() };
        assert_eq!(c, h, "r1_modal: C {c:016x}, Rust {h:016x}");
        println!("r1_modal: C's twin {c:016x} = Rust's");
    }
    #[cfg(not(guicy_r1tests))]
    println!("SKIP r1_modal's C twin: GUICY_R1_TESTS not set ({h:016x})");
}
