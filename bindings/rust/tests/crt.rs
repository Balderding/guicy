//! The CRT proof (plans/r1.md 20, Master Control's change 1): no C runtime object crosses the boundary.
//!
//! The C side is built against the UCRT headers of X:\tools\gcc\mingw64 while Rust's GNU target links msvcrt.
//! That is safe because GUICy's object uses no CRT state at all: its undefined symbols are only Win32 API
//! imports (`__imp_` + a CamelCase gdi32 / user32 / kernel32 name, or kernel32's `lstr*`) and the stateless `memcpy`, `memmove`,
//! `memset`, `memcmp` (use_crt), `strlen` (clang turns a loop into it in the full + no_overlay build) and libgcc's `___chkstk_ms`. So no FILE *, no malloc / free pair, no errno, no locale can be split
//! across the two runtimes: GUICy allocates with HeapAlloc / VirtualAlloc and frees what it allocated itself.
//! This test checks the built object of every feature set; `r1gen.py --check` checks the public API's types
//! (no CRT type in any prototype or struct) and `r1gen.py --nm` (in test.cmd) which DLL exports each import.

#[test]
fn crt_imports() {
    #[cfg(not(guicy_r1tests))]
    println!("SKIP crt_imports: GUICY_R1_TESTS not set");
    #[cfg(guicy_r1tests)]
    {
        let t = std::fs::read_to_string(env!("GUICY_R1_UNDEF")).expect("the object's undefined symbols");
        let ok = ["memcpy", "memmove", "memset", "memcmp", "strlen", "___chkstk_ms"];   // memcmp: use_crt; strlen: clang makes one of a loop in full + no_overlay
        let (mut win32_n, mut mem, mut bad) = (0, Vec::new(), Vec::new());
        for line in t.lines() {
            let Some(s) = line.split_whitespace().last() else { continue };
            if s == "U" {
                continue;
            }
            // Win32 names are CamelCase; kernel32's lstr* family (lstrcmpiW) is the one lowercase exception. clang
            // calls them through __imp_ pointers, gcc also directly (the import library's thunk)
            let win32 = |api: &str| (api.starts_with(|c: char| c.is_ascii_uppercase()) || api.starts_with("lstr")) && api.chars().all(|c| c.is_ascii_alphanumeric());
            if let Some(api) = s.strip_prefix("__imp_") {
                if win32(api) {
                    win32_n += 1;
                } else {
                    bad.push(s.to_string()); // __imp__errno, __imp_malloc, __imp___acrt_iob_func ...: a CRT import
                }
            } else if win32(s) {
                win32_n += 1;
            } else if ok.contains(&s) {
                mem.push(s.to_string());
            } else {
                bad.push(s.to_string());
            }
        }
        println!("crt: {} ({}): {} Win32 imports, plus {:?}; {} other", env!("GUICY_R1_OBJ"), env!("GUICY_R1_CC"), win32_n, mem, bad.len());
        assert!(bad.is_empty(), "GUICy's object needs CRT symbols: {bad:?}");
        assert!(win32_n > 50, "too few Win32 imports read ({win32_n}): nm's output changed?");
    }
}
