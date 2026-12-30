#![no_std]
#![allow(non_snake_case, static_mut_refs, dead_code)]

use core::arch::naked_asm;
use core::ffi::c_void;
use core::ptr::{addr_of, addr_of_mut, null, null_mut, read_volatile, write_volatile};
use core::sync::atomic::{AtomicUsize, Ordering::*};

type H = *mut c_void;

#[repr(C)]
pub struct Config { tag: [u8; 20], ratio: f32, fov: f32 }
#[used]
static mut CONFIG: Config = Config { tag: *b"COD-ULTRAWIDE-AW\0\0\0\0", ratio: 16.0 / 9.0, fov: 0.0 };

const BASE: usize = 0x1_4000_0000;
const STAMP: u32 = 0x6A7F_341E;
const IMAGE: u32 = 0x0F7E_6E00;
const TEXT: (usize, usize) = (0x1000, 0x61_4200);
const RDATA: (usize, usize) = (0x62_3000, 0x12_6E00);
const DATA: (usize, usize) = (0x74_A000, 0xEF0_E010);
const STORED: [(usize, [u32; 4]); 5] = [
    (0x640000, [0x2D435EF3, 0x17E5FA10, 0xCF6C0DB7, 0x48E74662]),
    (0x680000, [0x158740D2, 0x0BE412D3, 0xED6DBB4E, 0x0CA2588C]),
    (0x6B3000, [0x81C3767F, 0x60BA055D, 0xF4811417, 0x6557FD2C]),
    (0x700000, [0xAD34156A, 0x419E2CFC, 0x69C3D0CB, 0x50B5349C]),
    (0x740000, [0x9ADEA07C, 0xE8530B8A, 0xBA915D19, 0x6A849551]),
];
const STOCK: u32 = 0x3FE3_8E39;
#[repr(C)] #[derive(Clone, Copy)] struct Plane { data: *mut u8, allocate: i32, pitch: u32 }
const FRAMES: usize = 3;
const PLANES: usize = 5;
const SHOW_WIDTH: bool = true;
const _: () = assert!(size_of::<Buffers>() == 0x108);
const BINK_SLOTS: [usize; 6] = [BASE + 0xF7D_4128, BASE + 0xF7D_4120, BASE + 0xF7D_4100, BASE + 0xF7D_4118, BASE + 0xF7D_40F0, BASE + 0xF7D_4130];

fn chosen_name(name: &[u8]) -> bool {
    if name.ends_with(b"_load") { LOADING.store(unsafe { GetTickCount64() } as usize, Release); }
    name.ends_with(b"_load") || name.starts_with(b"chyron_text_") || matches!(name, b"shg_logo" | b"sp_menus_bg_start_screen" | b"attract" | b"democracy" | b"power" | b"fusion_endlogo"
        | b"seoul_turret_loading_loop" | b"seoul_turret_reboot" | b"seoul_turret_emp_ready")
}

fn feed_scale(name: &[u8], width: u32, height: u32) -> f32 {
    if width == 850 && height == 478 && (name == b"ar_hud_demo" || name.windows(9).any(|w| w == b"_videolog")) { 0.79 } else { 0.0 }
}

fn menu_style(name: &[u8]) -> u8 {
    if name == b"menus_bg_cac" { MENU_CENTER }
    else if matches!(name, b"sp_menus_bg_main_menu" | b"sp_menus_bg_campaign" | b"sp_menus_bg_coop" | b"sp_menus_bg_options" | b"sp_menus_bg_intro_movie" | b"menus_bg_comp2")
        || name.starts_with(b"mission_select_bg_") { MENU_LEFT } else { 0 }
}

#[repr(C)] struct Rect { l: i32, t: i32, r: i32, b: i32 }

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
    fn MoveFileExW(a: *const u16, b: *const u16, f: u32) -> i32;
    fn ReadProcessMemory(p: H, a: *const c_void, b: *mut c_void, n: usize, r: *mut usize) -> i32;
    fn Sleep(ms: u32);
    fn VirtualAlloc(a: *mut c_void, n: usize, t: u32, p: u32) -> H;
    fn VirtualFree(a: H, n: usize, t: u32) -> i32;
    fn VirtualProtect(a: *mut c_void, n: usize, p: u32, o: *mut u32) -> i32;
    fn WriteFile(h: H, b: *const u8, n: u32, w: *mut u32, o: *mut c_void) -> i32;
}
#[link(name = "user32", kind = "raw-dylib")]
unsafe extern "system" {
    fn EnumWindows(f: unsafe extern "system" fn(H, isize) -> i32, p: isize) -> i32;
    fn GetClientRect(h: H, r: *mut Rect) -> i32;
    fn GetSystemMetrics(i: i32) -> i32;
    fn GetWindowLongW(h: H, i: i32) -> i32;
    fn GetWindowThreadProcessId(h: H, p: *mut u32) -> u32;
    fn IsWindowVisible(h: H) -> i32;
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
include!("../../../shared/pace.rs");
unsafe fn near_scale() -> f32 { 1.0 }

const PART: usize = 0x140;
const SAMPLE: usize = 112;
const SAMPLE_SIZE: usize = 36;

static EFFECTS: &[Effect] = &[Effect { name: b"vfx/ui/ui_exo_health_overlay_sp", size: 0x700, flags: 0x190, grow: Some(Grow::Across), once: Some((1200, 4000)) }];

static PAINTINGS: &[Painting] = &[
    turret(b"bls_ui_turret_overlay"), turret(b"bls_ui_turret_overlay_alt"), turret(b"bls_ui_turret_overlay_alt_emp"),
    turret(b"bls_ui_turret_overlay_alt_drone"), turret(b"bls_ui_turret_overlay_alt_drone2"),
    Painting { name: b"stinger_hud_full", w: 1920, h: 1080, bytes: 1920 * 1080, side: 40 },
];
const fn turret(name: &'static [u8]) -> Painting { Painting { name, w: 1024, h: 512, bytes: 349_544, side: 4 } }

struct Script {
    name: &'static [u8], size: u32, sum: u64,
    moved: &'static [(usize, f32, f32)],
    count_at: usize, count: u32, end_at: usize, new: &'static [f32], users: &'static [(usize, u8)],
    swap: &'static [(usize, u32, u32)],
}
static SCRIPTS: &[Script] = &[
    Script { name: b"ui/lui/sp_hud/stingerm7hud.lua", size: 1768, sum: 0x7F19_63C3_370E_EE27,
        moved: &[(0x61A, -640.0, -1.0), (0x643, 640.0, 1.0)], count_at: 0, count: 0, end_at: 0, new: &[], users: &[], swap: &[] },
    menu(b"ui/lui/cod.lua", 81_272, 0xF2BA_374D_8BEE_A760, &[(0xF249, 0x42B4_0000, 0x42D2_0000)]),
    menu(b"ui/lui/advancedvideo.lua", 39_191, 0x1F87_6A3D_096F_7361, &[(0x41AC, 0x3900_3C00, 0x38FF_FF00)]),
    menu(b"ui/lui/pcoptions.lua", 48_078, 0x4692_2B70_6AAD_9FCF, &[(0x1AD4, 0x3900_0700, 0x38FF_FF00), (0x2688, 0x39000A00, 0x38FF_FF00)]),
    Script { name: b"ui/lui/sp_menus/upgrades.lua", size: 61_966, sum: 0xBF59_5CDD_3B07_FF74,
        moved: &[(0xD47D, 900.0, 1.0)], count_at: 0xDE0, count: 244, end_at: 0x1EB2,
        new: &[180.0, 80.0, 310.0, 280.0, 170.0, 70.0, 700.0, 730.0, 850.0, 950.0, 320.0, 710.0],
        users: &[(0x250, 0), (0x260, 1), (0x348, 2), (0x358, 3), (0x454, 4), (0x464, 5), (0x538, 6), (0x548, 7), (0x630, 2), (0x640, 3), (0x728, 4),
            (0x738, 5), (0x80C, 6), (0x81C, 7), (0x8F0, 8), (0x900, 9), (0x9D4, 8), (0x9E4, 9), (0xAB8, 2), (0xAC8, 10), (0xB68, 6), (0xB78, 11)], swap: &[] },
];
const fn menu(name: &'static [u8], size: u32, sum: u64, swap: &'static [(usize, u32, u32)]) -> Script { Script { name, size, sum, moved: &[], count_at: 0, count: 0, end_at: 0, new: &[], users: &[], swap } }
const EXTRA: &[u64] = &[1768 | 2 << 32, 61_966 | 2 << 32, 81_272 | 2 << 32, 39_191 | 2 << 32, 48_078 | 2 << 32];
const EXTRA_REACH: usize = 0x4000;
const EARLY: bool = true;

static mut KNOWN: [usize; 16] = [0; 16];
static mut KNOWN_NEXT: usize = 0;
unsafe fn missing(_: bool) -> bool { unsafe { LISTS[0][0] == 0 || LISTS[1][0] == 0 || LISTS[2][0] == 0 } }

unsafe fn change_extra(at: usize) -> bool {
    unsafe {
        let Some(s) = SCRIPTS.iter().find(|s| is_text(word(at), s.name)) else { return false };
        let (n, from) = (s.size as usize, word(at + 16));
        if !s.swap.is_empty() { match MENU_FOV.load(Acquire) { 0 => return false, 1 => {} _ => return true } }
        for i in 0..16 { if KNOWN[i] == from { return true; } }
        let know = |text: usize| { KNOWN[KNOWN_NEXT] = text; KNOWN_NEXT = (KNOWN_NEXT + 1) & 15; };
        let grown = n + s.new.len() * 5;
        let copy = VirtualAlloc(null_mut(), grown, 0x3000, 4) as *mut u8;
        if copy.is_null() { return true; }
        let gap = if s.new.is_empty() { n } else { s.end_at };
        let good = peek(from, copy, n);
        let mut sum = 0xCBF2_9CE4_8422_2325u64;
        for i in 0..n { sum = (sum ^ *copy.add(i) as u64).wrapping_mul(0x100_0000_01B3); }
        let mut l = Line::new(); l.put(s.name);
        if !good || sum != s.sum { l.put(b" is not the expected one, unchanged."); l.write(); know(from); VirtualFree(copy as H, 0, 0x8000); return true; }
        let shift = 640.0 * (wider() - 1.0);
        let store = |place: usize, bytes: &[u8]| for (i, b) in bytes.iter().enumerate() { *copy.add(place + i) = *b; };
        for (place, number, way) in s.moved { store(*place, &(number + way * shift).to_le_bytes()); }
        for (place, old, new) in s.swap {
            if (copy.add(*place) as *const u32).read_unaligned() != *old { l.put(b" is not as expected, unchanged."); l.write(); know(from); VirtualFree(copy as H, 0, 0x8000); return true; }
            store(*place, &new.to_le_bytes());
        }
        if !s.new.is_empty() {
            for (place, which) in s.users {
                let old = (copy.add(*place) as *const u32).read_unaligned();
                store(*place, &((old & !0x1_FF00) | (256 + s.count + *which as u32) << 8).to_le_bytes());
            }
            store(s.count_at, &(s.count + s.new.len() as u32).to_le_bytes());
            let mut i = n;
            while i > gap { i -= 1; *copy.add(i + s.new.len() * 5) = *copy.add(i); }
            for (i, v) in s.new.iter().enumerate() { store(gap + i * 5, &[3]); store(gap + i * 5 + 1, &(v + shift).to_le_bytes()); }
        }
        know(copy as usize);
        let head = [grown as u64 | 2 << 32, copy as u64];
        l.put(if poke(at + 8, head.as_ptr() as *const u8, 16) { if s.swap.is_empty() { &b" fitted to the screen."[..] } else { b" shows the field of view." } } else { b" could not be changed." }); l.put(b" Entry at 0x"); let rva = at.wrapping_sub(BASE); for i in (0..8).rev() { l.put(&[b"0123456789ABCDEF"[(rva >> (i * 4)) & 15]]); } l.write();
        true
    }
}

static mut LOG: H = null_mut();
static mut START: u64 = 0;
static mut OWN_MODULE: usize = 0;
static mut LINE: [u8; 1024] = [0; 1024];
static mut USED: usize = 0;

unsafe fn put(s: &[u8]) { unsafe { for c in s { if USED < 1020 { LINE[USED] = *c; USED += 1; } } } }
unsafe fn num(mut v: u64) {
    unsafe {
        let mut b = [0u8; 20]; let mut i = 20;
        loop { i -= 1; b[i] = b'0' + (v % 10) as u8; v /= 10; if v == 0 || i == 0 { break; } }
        put(&b[i..]);
    }
}
unsafe fn int(v: i64) { unsafe { if v < 0 { put(b"-"); } num(v.unsigned_abs()); } }
unsafe fn hex(v: u64, digits: u32) {
    unsafe { for i in (0..digits).rev() { put(&[b"0123456789ABCDEF"[(v >> (i * 4)) as usize & 15]]); } }
}
unsafe fn float(bits: u32) {
    unsafe {
        let v = f32::from_bits(bits);
        if !(v > -1.0e9 && v < 1.0e9) { put(b"0x"); hex(bits as u64, 8); return; }
        if v < 0.0 { put(b"-"); }
        let m = ((if v < 0.0 { -v } else { v }) as f64 * 1.0e6 + 0.5) as u64;
        num(m / 1_000_000); put(b".");
        let mut f = m % 1_000_000; let mut d = 100_000;
        while d > 0 { put(&[b'0' + (f / d) as u8]); f %= d; d /= 10; }
    }
}
unsafe fn begin() { unsafe { USED = 0; num(GetTickCount64() - START); put(b" ms  "); } }
unsafe fn end() {
    unsafe {
        put(b"\r\n");
        let mut n = 0;
        if !LOG.is_null() { WriteFile(LOG, addr_of!(LINE) as *const u8, USED as u32, &mut n, null_mut()); }
    }
}
unsafe fn say(s: &[u8]) { unsafe { begin(); put(s); end(); } }

unsafe fn open_log(own: H) {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(own, path.as_mut_ptr(), 520) as usize;
        if n == 0 || n >= 520 { return; }
        let mut cut = n;
        while cut > 0 && path[cut - 1] != b'\\' as u16 { cut -= 1; }
        let mut former = path;
        for (i, c) in b"COD-Ultrawide-AW-previous.log\0".iter().enumerate() { former[cut + i] = *c as u16; }
        for (i, c) in b"COD-Ultrawide-AW.log\0".iter().enumerate() { path[cut + i] = *c as u16; }
        MoveFileExW(path.as_ptr(), former.as_ptr(), 1);
        let h = CreateFileW(path.as_ptr(), 0x4000_0000, 3, null(), 2, 0x80, null_mut());
        if h as isize != -1 { LOG = h; }
    }
}

const CHUNK: usize = 0x1_0000;
const KEEP: usize = 16;
static mut BUFFER: [u8; CHUNK + KEEP] = [0; CHUNK + KEEP];

unsafe fn read(rva: usize, out: *mut u8, n: usize) -> bool {
    unsafe {
        let mut got = 0;
        ReadProcessMemory(GetCurrentProcess(), (BASE + rva) as H, out as H, n, &mut got) != 0 && got == n
    }
}
unsafe fn dword(rva: usize) -> Option<u32> {
    unsafe { let mut v = 0u32; if read(rva, &mut v as *mut u32 as *mut u8, 4) { Some(v) } else { None } }
}
unsafe fn at(i: usize) -> u32 { unsafe { (addr_of!(BUFFER) as *const u8).add(i).cast::<u32>().read_unaligned() } }

unsafe fn walk(area: (usize, usize), step: usize, f: &mut dyn FnMut(usize, u32, u32)) -> usize {
    unsafe {
        let (mut p, stop, mut skipped) = (area.0, area.0 + area.1, 0);
        while p < stop {
            let body = if stop - p < CHUNK { stop - p } else { CHUNK };
            let tail = if area.0 >= DATA.0 { 0 } else if stop - p - body < KEEP { stop - p - body } else { KEEP };
            memset(addr_of_mut!(BUFFER) as H, 0, CHUNK + KEEP);
            if area.0 >= DATA.0 && untouched(BASE + p, body + tail) { p += body; continue; }
            if read(p, addr_of_mut!(BUFFER) as *mut u8, body + tail) || (tail > 0 && read(p, addr_of_mut!(BUFFER) as *mut u8, body)) {
                let mut i = 0;
                while i < body { f(p + i, at(i), at(i + 4)); i += step; }
            } else { skipped += 1; }
            p += body;
        }
        skipped
    }
}
unsafe fn checksum(area: (usize, usize)) -> (u64, usize) {
    unsafe {
        let mut h = 0xCBF2_9CE4_8422_2325u64;
        let skipped = walk(area, 4, &mut |_, v, _| h = (h ^ v as u64).wrapping_mul(0x100_0000_01B3));
        (h, skipped)
    }
}

struct Hits { at: [usize; 16], total: usize }
unsafe fn find(area: (usize, usize), want: u32) -> Hits {
    unsafe {
        let mut h = Hits { at: [0; 16], total: 0 };
        walk(area, 4, &mut |a, v, _| if v == want { if h.total < 16 { h.at[h.total] = a; } h.total += 1; });
        h
    }
}

unsafe fn campaign() -> bool {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(null_mut(), path.as_mut_ptr(), 599) as usize;
        let name = b"\\s1_sp64_ship.exe";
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
            if read(*rva, now.as_mut_ptr() as *mut u8, 16) && now != *stored { changed += 1; }
        }
        changed
    }
}
unsafe fn set(rva: usize, bits: u32) -> bool {
    unsafe {
        let p = (BASE + rva) as *mut u32;
        let mut old = 0;
        if VirtualProtect(p as H, 4, 4, &mut old) == 0 { return false; }
        write_volatile(p, bits);
        let mut unused = 0;
        VirtualProtect(p as H, 4, old, &mut unused);
        read_volatile(p) == bits
    }
}

unsafe extern "system" fn work(own: H) -> u32 {
    unsafe {
        if !campaign() { return 0; }
        open_log(own);
        let wanted = read_volatile(addr_of!(CONFIG.ratio)).to_bits();
        begin(); put(b"Advanced Warfare ultrawide, version 0.5.0. Selected ratio "); float(wanted); end();
        if !supported() { say(b"This campaign EXE is a different version. Nothing was changed."); return 0; }
        say(b"Loaded by the supported campaign EXE (Steam build 24781812). Waiting for the game to unpack.");
        let mut ready = false;
        let mut last = (0u64, usize::MAX);
        while GetTickCount64() - START < 120_000 {
            if unpacked() < STORED.len() { Sleep(1); continue; }
            let next = checksum(RDATA);
            if next.1 == 0 && next == last { ready = true; break; }
            last = next;
            Sleep(5);
        }
        begin(); put(if ready { b"Game data is unpacked. Changed samples " } else { b"Timed out waiting for the game data. Changed samples " });
        num(unpacked() as u64); put(b" of "); num(STORED.len() as u64); end();

        let main = find(RDATA, STOCK);
        if ready && main.total == 1 {
            let target = main.at[0];
            begin(); put(b"One 16:9 value, at 0x"); hex(target as u64, 8); put(b". Changing it now."); end();
            if set(target, wanted) { say(b"Changed and read back correctly."); }
            else { say(b"The value could not be changed."); }
        } else {
            begin(); put(b"16:9 values found: "); num(main.total as u64); put(b". Nothing was changed."); end();
        }

        if ready { watch_settings(); }
        if ready { watch_movies(BINK_SLOTS); }

        if ready && wider() > 1.01 { watch_scene(own) }
        0
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "system" fn DllEntry(own: H, reason: u32, _: H) -> i32 {
    unsafe {
        if reason == 1 {
            START = GetTickCount64();
            OWN_MODULE = own as usize;
            DisableThreadLibraryCalls(own);
            let t = CreateThread(null(), 0, work, own, 0, null_mut());
            if !t.is_null() { CloseHandle(t); }
        }
        1
    }
}
