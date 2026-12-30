#![no_std]
#![allow(non_snake_case, static_mut_refs, dead_code)]

use core::arch::naked_asm;
use core::ffi::c_void;
use core::ptr::{addr_of, addr_of_mut, null, null_mut, read_volatile, write_volatile};
use core::sync::atomic::{AtomicUsize, Ordering::*};

type H = *mut c_void;

#[repr(C)]
pub struct Config { tag: [u8; 28], ratio: f32, fov: f32 }
#[used]
static mut CONFIG: Config = Config { tag: *b"COD-ULTRAWIDE-GHOSTS-MOVIES\0", ratio: 16.0 / 9.0, fov: 0.0 };

const BASE: usize = 0x1_4000_0000;
const STAMP: u32 = 0x6A7D_BBD5;
const IMAGE: u32 = 0x0794_3600;
const RDATA: (usize, usize) = (BASE + 0x6B_0000, 0x12_3400);
const DATA: (usize, usize) = (BASE + 0x7D_4000, 0x6F2_4FC0);
const STORED: [(usize, [u32; 4]); 5] = [
    (0x080000, [0xF2C94F1F, 0x41901017, 0x7F520FEC, 0x0564BFCB]),
    (0x100000, [0x7D36BFF9, 0x2B907C2E, 0x7DC1E7A5, 0x3059B5C0]),
    (0x250000, [0xDAE1B6CE, 0x9C1C1196, 0x5C338843, 0x623ED9B5]),
    (0x400000, [0x1814FEDC, 0xB12B889A, 0x98951019, 0x1E5080F3]),
    (0x600000, [0x793AE598, 0x4BCC3F66, 0x34192A2B, 0x5A2B110C]),
];
#[repr(C)] #[derive(Clone, Copy)] struct Plane { allocate: i32, data: *mut u8, pitch: u32 }
const FRAMES: usize = 2;
const PLANES: usize = 4;
const SHOW_WIDTH: bool = false;
fn menu_style(_name: &[u8]) -> u8 { 0 }
fn feed_scale(_name: &[u8], _width: u32, _height: u32) -> f32 { 0.0 }
const _: () = assert!(size_of::<Buffers>() == 0xD8);
const BINK_SLOTS: [usize; 6] = [BASE + 0x788_115C, BASE + 0x788_10FC, BASE + 0x788_1124, BASE + 0x788_10E4, BASE + 0x788_10DC, BASE + 0x788_110C];

fn chosen_name(name: &[u8]) -> bool {
    if name.ends_with(b"_load") {
        LOADING.store(unsafe { GetTickCount64() } as usize, Release);
        MODEL_WAITS.store(matches!(name, b"loki_load" | b"prologue_load" | b"filler_load") as usize, Release);
    }
    name.ends_with(b"_load") || matches!(name, b"startup" | b"carrier_intro" | b"satfarm_transition_ghost")
}

#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" {
    fn CloseHandle(h: H) -> i32;
    fn CreateFileW(n: *const u16, a: u32, s: u32, sec: *const c_void, d: u32, f: u32, t: H) -> H;
    fn CreateThread(s: *const c_void, z: usize, f: unsafe extern "system" fn(H) -> u32, p: H, c: u32, i: *mut u32) -> H;
    fn DisableThreadLibraryCalls(h: H) -> i32;
    fn ExitThread(c: u32) -> !;
    fn GetCurrentProcess() -> H;
    fn GetFinalPathNameByHandleW(h: H, b: *mut u16, n: u32, f: u32) -> u32;
    fn GetCurrentProcessId() -> u32;
    fn GetModuleFileNameW(h: H, b: *mut u16, n: u32) -> u32;
    fn GetModuleHandleW(n: *const u16) -> H;
    fn GetProcAddress(h: H, n: *const u8) -> *const c_void;
    fn GetSystemDirectoryW(b: *mut u16, n: u32) -> u32;
    fn GetTickCount64() -> u64;
    fn LoadLibraryW(n: *const u16) -> H;
    fn ReadProcessMemory(p: H, a: *const c_void, b: *mut c_void, n: usize, r: *mut usize) -> i32;
    fn Sleep(ms: u32);
    fn VirtualAlloc(a: *mut c_void, n: usize, t: u32, p: u32) -> H;
    fn VirtualFree(a: H, n: usize, t: u32) -> i32;
    fn VirtualProtect(a: *mut c_void, n: usize, p: u32, o: *mut u32) -> i32;
    fn WriteFile(h: H, b: *const u8, n: u32, w: *mut u32, o: *mut c_void) -> i32;
}
#[link(name = "ntdll", kind = "raw-dylib")]
unsafe extern "C" {
    fn memcpy(d: *mut c_void, s: *const c_void, n: usize) -> *mut c_void;
    fn memset(d: *mut c_void, c: i32, n: usize) -> *mut c_void;
    fn memcmp(a: *const c_void, b: *const c_void, n: usize) -> i32;
}
#[unsafe(no_mangle)] pub static _fltused: i32 = 0;
#[unsafe(no_mangle)] extern "C" fn __CxxFrameHandler3() -> i32 { 1 }
#[panic_handler] fn panic(_: &core::panic::PanicInfo) -> ! { unsafe { ExitThread(1) } }

include!("../../../shared/hid_forward.rs");
include!("../../../shared/movies.rs");
include!("../../../shared/scene.rs");
include!("fov.rs");
include!("menu.rs");
static SEARCHING: AtomicUsize = AtomicUsize::new(0);
struct Pace { minute: u64, lines: u32, minutes: u32 }
impl Pace { fn tick(&mut self) { unsafe { fov_rescale() } } }
fn on_shown(_: u32) {}


const PART: usize = 0x138;
const SAMPLE: usize = 80;
const SAMPLE_SIZE: usize = 28;
const fn effect(name: &'static [u8], size: u32, flags: u32, grow: Option<Grow>) -> Effect { Effect { name, size, flags, grow, once: None } }
static EFFECTS: &[Effect] = &[
    effect(b"vfx/moments/flood/water_waterline_emerge_01", 0x04E4, 0, Some(Grow::Both)),
    effect(b"vfx/moments/flood/water_waterline_plunge_a", 0x2623, 1, Some(Grow::Both)),
    effect(b"vfx/moments/flood/water_waterline_plunge_b", 0x1E9B, 1, Some(Grow::Both)),
    effect(b"vfx/moments/flood/water_waterline_loop_02", 0x0A22, 0, Some(Grow::Both)),
    effect(b"vfx/moments/flood/swept_underwater_fx", 0x2C16, 1, Some(Grow::Both)),
    effect(b"vfx/moments/flood/swept_underwater_fx_st", 0x41D9, 1, Some(Grow::Both)),
    effect(b"vfx/moments/skyway/submerge_playerview_01", 0x079A, 0, Some(Grow::Both)),
    effect(b"vfx/moments/skyway/water_drowning_tunnel", 0x0491, 0, Some(Grow::Across)),
    effect(b"vfx/moments/skyway/end_tunnel_vision", 0x235D, 0, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_loki_helmet", 0x048B, 1, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_space_glass", 0x042B, 0, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_space_glass_fog", 0x3587, 0, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_snakecam_static", 0x26FF, 0, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_dogcam", 0x05AE, 0, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_torpedocam", 0x05A2, 0, Some(Grow::Across)),
    effect(b"vfx/gameplay/screen_effects/vfx_scrnfx_tocam_blastdust_m", 0x2849, 0, None),
];
static PAINTINGS: &[Painting] = &[menu(b"background_start"), menu(b"frontend_cam_art_1"), menu(b"frontend_cam_art_2"), menu(b"frontend_cam_art_3"), menu(b"frontend_cam_art_4")];
const fn menu(name: &'static [u8]) -> Painting { Painting { name, w: 1280, h: 720, bytes: 1280 * 720 * 4, side: 0 } }

const EXTRA: &[u64] = &[0x3F80_0000_0002_0101, PAGE_KEYS[0], PAGE_KEYS[1]];
const EXTRA_REACH: usize = 0x20_0000;
const EARLY: bool = false;
static MODEL_WAITS: AtomicUsize = AtomicUsize::new(0);
unsafe fn missing(menu: bool) -> bool {
    unsafe { if menu { LISTS[1][0] == 0 } else { LISTS[0][0] == 0 || (MODEL_WAITS.load(Relaxed) != 0 && LISTS[2][0] == 0) } }
}

unsafe fn change_extra(at: usize) -> bool {
    unsafe {
        for i in 0..2 { if word(at + 8) as u64 == PAGE_KEYS[i] { PAGE_SEEN[i].store(at + 8, Release); return false; } }
        if !is_text(word(at), b"viewmodel_us_space_helmet") { return false; }
        let bone = word(at + 88);
        let mut b = [0f32; 8];
        if !peek(bone, b.as_mut_ptr() as *mut u8, 32) { return false; }
        let zero = |v: f32| v > -0.001 && v < 0.001;
        if !(zero(b[0]) && zero(b[1]) && zero(b[2]) && zero(b[3] - 1.0) && zero(b[4]) && zero(b[6])) { return false; }
        if !zero(b[5]) { return true; }
        let side = 0.849 * wider();
        let back = (2.35 - 2.74 / side).min(1.0);
        if back <= 0.0 { return true; }
        let new = -back;
        let good = poke(bone + 20, &new as *const f32 as *const u8, 4);
        let mut l = Line::new(); l.put(b"Space helmet moved back by "); l.decimal(back); if !good { l.put(b", failed"); } l.write();
        true
    }
}

static mut LOG: H = null_mut();
static mut START: u64 = 0;
unsafe fn say(s: &[u8]) { unsafe { let mut l = Line::new(); l.put(s); l.write(); } }

unsafe fn open_log(own: H) {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(own, path.as_mut_ptr(), 520) as usize;
        if n == 0 || n >= 520 { return; }
        let mut cut = n;
        while cut > 0 && path[cut - 1] != b'\\' as u16 { cut -= 1; }
        let name = b"COD-Ultrawide-Ghosts.log\0";
        for (i, c) in name.iter().enumerate() { path[cut + i] = *c as u16; }
        let h = CreateFileW(path.as_ptr(), 0x4000_0000, 3, null(), 2, 0x80, null_mut());
        if h as isize != -1 { LOG = h; }
    }
}

unsafe fn campaign() -> bool {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(null_mut(), path.as_mut_ptr(), 599) as usize;
        let name = b"\\iw6sp64_ship.exe";
        if n < name.len() || n >= 599 { return false; }
        for (i, c) in name.iter().enumerate() {
            let have = path[n - name.len() + i];
            if have > 127 || (have as u8).to_ascii_lowercase() != *c { return false; }
        }
        true
    }
}
unsafe fn supported() -> bool {
    unsafe {
        let base = GetModuleHandleW(null()) as usize;
        if base != BASE { return false; }
        let nt = base + *((base + 60) as *const u32) as usize;
        *((nt + 8) as *const u32) == STAMP && *((nt + 80) as *const u32) == IMAGE
    }
}
unsafe fn unpacked() -> usize {
    unsafe {
        let mut changed = 0;
        for (rva, stored) in STORED.iter() {
            let mut now = [0u32; 4];
            if peek(BASE + *rva, now.as_mut_ptr() as *mut u8, 16) && now != *stored { changed += 1; }
        }
        changed
    }
}

unsafe extern "system" fn work(own: H) -> u32 {
    unsafe {
        if !campaign() { return 0; }
        open_log(own);
        OWN_MODULE = own as usize;
        let mut l = Line::new(); l.put(b"Ghosts ultrawide, movies, pictures and field of view, version 0.8.0. Ratio x 1000 = ");
        l.num((read_volatile(addr_of!(CONFIG.ratio)) * 1000.0) as u64); l.write();
        if !supported() { say(b"This campaign EXE is a different version. Movies are unchanged."); return 0; }
        while unpacked() < STORED.len() {
            if GetTickCount64() - START > 120_000 { say(b"The game did not unpack its code as expected. Movies are unchanged."); return 0; }
            Sleep(1);
        }
        Sleep(20);
        watch_fov();
        watch_movies(BINK_SLOTS);
        if wider() > 1.01 { watch_scene(own) }
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "system" fn DllEntry(own: H, reason: u32, _: H) -> i32 {
    unsafe {
        if reason == 1 {
            START = GetTickCount64();
            DisableThreadLibraryCalls(own);
            let t = CreateThread(null(), 0, work, own, 0, null_mut());
            if !t.is_null() { CloseHandle(t); }
        }
        1
    }
}
