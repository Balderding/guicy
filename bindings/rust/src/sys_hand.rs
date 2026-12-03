//! The function-like macros of guicy.h, by hand (r1gen.py lists them and fails on one it does not know).
#![allow(non_snake_case)]
use crate::sys_gen::{gy_color, gy_item};
use core::ffi::c_int;

/// `GY_RGB(r, g, b)`: an opaque colour
pub const fn GY_RGB(r: u8, g: u8, b: u8) -> gy_color {
    0xFF00_0000 | (r as u32) << 16 | (g as u32) << 8 | b as u32
}
/// `GY_KEYCODE(mods, key)`: a key with its modifiers, for gy_keys_owned / gy_key_pick
pub const fn GY_KEYCODE(mods: c_int, key: c_int) -> c_int {
    mods << 16 | key
}
/// `GY_PROP_BORDER(state)`: the border colour prop of a `GY_STATE_*` (gy_style_set)
pub const fn GY_PROP_BORDER(state: c_int) -> c_int {
    state
}
/// `GY_PROP_BASE(state)`: the fill colour prop of a `GY_STATE_*`
pub const fn GY_PROP_BASE(state: c_int) -> c_int {
    5 + state
}
/// `GY_PROP_TEXT(state)`: the text colour prop of a `GY_STATE_*`
pub const fn GY_PROP_TEXT(state: c_int) -> c_int {
    10 + state
}
/// `GY_ITEM_ALL(unit, v, mn, mx, fold, flags, strict)`
pub const fn GY_ITEM_ALL(unit: c_int, v: f32, mn: f32, mx: f32, fold: c_int, flags: c_int, strict: f32) -> gy_item {
    gy_item { unit, v, min: mn, max: mx, fold, flags, strict }
}
/// `GY_ITEM(unit, v)`
pub const fn GY_ITEM(unit: c_int, v: f32) -> gy_item {
    GY_ITEM_ALL(unit, v, 0.0, 0.0, 0, 0, 0.0)
}
/// `GY_ITEM_MM(unit, v, mn, mx)`
pub const fn GY_ITEM_MM(unit: c_int, v: f32, mn: f32, mx: f32) -> gy_item {
    GY_ITEM_ALL(unit, v, mn, mx, 0, 0, 0.0)
}
/// `GY_ITEM_FOLD(unit, v, fold)`
pub const fn GY_ITEM_FOLD(unit: c_int, v: f32, fold: c_int) -> gy_item {
    GY_ITEM_ALL(unit, v, 0.0, 0.0, fold, 0, 0.0)
}
