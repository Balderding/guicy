// the ABI test's body (included by the generated tests/abi.rs, which holds Rust's rows and the function list)
use core::ffi::{c_char, c_int, CStr};

#[repr(C)]
struct Row {
    name: *const c_char,
    v: i64,
    is_signed: c_int,
}
#[cfg(guicy_r1tests)]
#[link(name = "guicy_r1test", kind = "static")]
extern "C" {
    fn r1_abi_rows(n: *mut c_int) -> *const Row;
}

#[test]
fn abi_table() {
    #[cfg(not(guicy_r1tests))]
    {
        println!("SKIP abi_table: GUICY_R1_TESTS not set");
    }
    #[cfg(guicy_r1tests)]
    {
        let mut n = 0;
        let p = unsafe { r1_abi_rows(&mut n) };
        let c: Vec<(String, i64, bool)> = (0..n as usize)
            .map(|i| unsafe {
                let r = &*p.add(i);
                (CStr::from_ptr(r.name).to_string_lossy().into_owned(), r.v, r.is_signed != 0)
            })
            .collect();
        let rust = super::rust_rows();
        let mut bad = 0;
        for (name, v, signed) in &c {
            match rust.iter().find(|r| r.0 == name) {
                None => {
                    println!("FAIL abi {name}: in C's table, not in Rust's");
                    bad += 1;
                }
                Some(r) => {
                    if r.1 != *v {
                        println!("FAIL abi {name}: C {v}, Rust {}", r.1);
                        bad += 1;
                    }
                    if !name.starts_with("sizeof") && !name.starts_with("offsetof") && r.2 != *signed {
                        println!("FAIL abi {name}: C signed {signed}, Rust signed {}", r.2);
                        bad += 1;
                    }
                }
            }
        }
        for r in &rust {
            if !c.iter().any(|x| x.0 == r.0) {
                println!("FAIL abi {}: in Rust's rows, not in C's table", r.0);
                bad += 1;
            }
        }
        let consts = c.iter().filter(|r| !r.0.starts_with("sizeof") && !r.0.starts_with("offsetof")).count();
        let structs = c.iter().filter(|r| r.0.starts_with("sizeof")).count();
        println!("abi: {} rows ({} constants with signedness, {} structs, {} fields), {} bad", c.len(), consts, structs, c.len() - consts - structs, bad);
        assert_eq!(bad, 0, "the ABI differs");
    }
}

#[test]
fn every_function_linked() {
    let v = super::all_fns();
    assert!(v.iter().all(|&(_, a)| a != 0));
    let mut names: Vec<&str> = v.iter().map(|x| x.0).collect();
    names.dedup();
    assert_eq!(names.len(), v.len(), "a function listed twice");
    println!("link: {} functions bound and linked", v.len());
}
