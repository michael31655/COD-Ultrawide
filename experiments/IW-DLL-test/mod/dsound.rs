//! TEST BUILD. Infinite Warfare (2016) campaign mod file. Built as a 64-bit dsound.dll and
//! placed beside iw7_ship.exe by the installer. The game imports this name itself. Every
//! dsound.dll function is passed on to Windows, so sound keeps working. dxgi.dll stays free
//! for ReShade. The EXE is never edited and no game code is changed.
//!
//! Build 3 corrects two of the four screen layouts the game keeps in its writable data. On a
//! wide screen their horizontal scale is too large, which stretches the objective marker. The
//! other two are right and are left alone, and so is the stored 16:9 value: build 1 changed
//! that one and broke the main menu. F9 switches the correction off and on.
#![no_std]
#![allow(non_snake_case, static_mut_refs, dead_code)]

use core::arch::naked_asm;
use core::ffi::c_void;
use core::ptr::{addr_of, null, null_mut, read_volatile, write_volatile};
use core::sync::atomic::{AtomicUsize, Ordering::*};

type H = *mut c_void;

/// The patcher finds this tag and stores the selected ratio directly after it.
#[repr(C)]
pub struct Config { tag: [u8; 20], ratio: f32 }
#[used]
static mut CONFIG: Config = Config { tag: *b"COD-ULTRAWIDE-IW\0\0\0\0", ratio: 16.0 / 9.0 };

// Steam build 2715288 of iw7_ship.exe. Any other EXE is left alone. Campaign, multiplayer
// and Zombies share this EXE, so the mod cannot tell which of them is being played.
const BASE: usize = 0x1_4000_0000;
const STAMP: u32 = 0x5AD6_A265;
const IMAGE: u32 = 0x0C30_1400;
/// Four screen layouts of 28 numbers each. The first two are the stretched ones.
const LAYOUTS: usize = 0x525_B1A0;
const FIELDS: usize = 28;
/// The renderer's scene size, window size and ratios. Only logged.
const VIDCONFIG: usize = 0x8B9_D7A8;

#[repr(C)] struct Rect { l: i32, t: i32, r: i32, b: i32 }

#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" {
    fn CloseHandle(h: H) -> i32;
    fn CreateFileW(n: *const u16, a: u32, s: u32, sec: *const c_void, d: u32, f: u32, t: H) -> H;
    fn CreateThread(s: *const c_void, z: usize, f: unsafe extern "system" fn(H) -> u32, p: H, c: u32, i: *mut u32) -> H;
    fn DisableThreadLibraryCalls(h: H) -> i32;
    fn ExitThread(c: u32) -> !;
    fn GetCurrentProcessId() -> u32;
    fn GetModuleFileNameW(h: H, b: *mut u16, n: u32) -> u32;
    fn GetModuleHandleW(n: *const u16) -> H;
    fn GetProcAddress(h: H, n: *const u8) -> *const c_void;
    fn GetSystemDirectoryW(b: *mut u16, n: u32) -> u32;
    fn GetTickCount64() -> u64;
    fn LoadLibraryW(n: *const u16) -> H;
    fn Sleep(ms: u32);
    fn WriteFile(h: H, b: *const u8, n: u32, w: *mut u32, o: *mut c_void) -> i32;
}
#[link(name = "user32", kind = "raw-dylib")]
unsafe extern "system" {
    fn EnumWindows(f: unsafe extern "system" fn(H, isize) -> i32, p: isize) -> i32;
    fn GetAsyncKeyState(k: i32) -> i16;
    fn GetClientRect(h: H, r: *mut Rect) -> i32;
    fn GetForegroundWindow() -> H;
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
// Symbols the compiler expects from a C runtime. Nothing here unwinds.
#[unsafe(no_mangle)] pub static _fltused: i32 = 0;
#[unsafe(no_mangle)] extern "C" fn __CxxFrameHandler3() -> i32 { 1 }
#[panic_handler] fn panic(_: &core::panic::PanicInfo) -> ! { unsafe { ExitThread(1) } }

// ---- Pass dsound.dll through to Windows -------------------------------------------------

const COUNT: usize = 12;
static REAL: [AtomicUsize; COUNT] = [const { AtomicUsize::new(0) }; COUNT];
static SYSTEM: AtomicUsize = AtomicUsize::new(0);

/// Stands in for a function Windows does not have. DSERR_NODRIVER, so the game sees a failure.
extern "system" fn unavailable() -> usize { 0x8878_0078 }

/// First use of a function. Loaded here, not in DllEntry, to stay clear of the loader lock.
unsafe extern "system" fn resolve(index: usize) -> usize {
    unsafe {
        let mut module = SYSTEM.load(Acquire);
        if module == 0 {
            let mut path = [0u16; 300];
            let n = GetSystemDirectoryW(path.as_mut_ptr(), 260) as usize;
            if n > 0 && n < 260 {
                for (i, c) in b"\\dsound.dll".iter().enumerate() { path[n + i] = *c as u16; }
                module = LoadLibraryW(path.as_ptr()) as usize;
                SYSTEM.store(module, Release);
            }
        }
        let mut found = 0;
        if module != 0 { found = GetProcAddress(module as H, NAMES[index].as_ptr()) as usize; }
        if found == 0 { found = unavailable as *const () as usize; }
        REAL[index].store(found, Release);
        found
    }
}

/// eax holds the function number. All argument registers and the stack are preserved.
#[unsafe(naked)]
extern "system" fn pass_on() {
    naked_asm!(
        "lea r10, [rip + {real}]",
        "mov r10, [r10 + rax*8]",
        "test r10, r10",
        "jz 2f",
        "jmp r10",
        "2:",
        "push rcx", "push rdx", "push r8", "push r9",
        "sub rsp, 0x68",
        "movups [rsp + 0x20], xmm0", "movups [rsp + 0x30], xmm1",
        "movups [rsp + 0x40], xmm2", "movups [rsp + 0x50], xmm3",
        "mov ecx, eax",
        "call {resolve}",
        "movups xmm0, [rsp + 0x20]", "movups xmm1, [rsp + 0x30]",
        "movups xmm2, [rsp + 0x40]", "movups xmm3, [rsp + 0x50]",
        "add rsp, 0x68",
        "pop r9", "pop r8", "pop rdx", "pop rcx",
        "jmp rax",
        real = sym REAL, resolve = sym resolve,
    )
}

macro_rules! forward {
    ($($i:literal $n:ident)*) => {
        static NAMES: [&[u8]; COUNT] = [$(concat!(stringify!($n), "\0").as_bytes()),*];
        $(#[unsafe(naked)] #[unsafe(no_mangle)]
          pub extern "system" fn $n() { naked_asm!("mov eax, {i}", "jmp {go}", i = const $i, go = sym pass_on) })*
    };
}
// In ordinal order, starting at 1. build.ps1 sets the ordinals, because the game uses them.
forward! {
    0 DirectSoundCreate
    1 DirectSoundEnumerateA
    2 DirectSoundEnumerateW
    3 DllCanUnloadNow
    4 DllGetClassObject
    5 DirectSoundCaptureCreate
    6 DirectSoundCaptureEnumerateA
    7 DirectSoundCaptureEnumerateW
    8 GetDeviceID
    9 DirectSoundFullDuplexCreate
    10 DirectSoundCreate8
    11 DirectSoundCaptureCreate8
}

// ---- Log, written only by the worker thread ------------------------------------------

static mut LOG: H = null_mut();
static mut START: u64 = 0;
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
/// Starts a line with the time since the DLL loaded.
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
        let name = b"COD-Ultrawide-IW.log\0";
        for (i, c) in name.iter().enumerate() { path[cut + i] = *c as u16; }
        let h = CreateFileW(path.as_ptr(), 0x4000_0000, 3, null(), 2, 0x80, null_mut());
        if h as isize != -1 { LOG = h; }
    }
}

// ---- Screen layouts ------------------------------------------------------------------

unsafe fn field(layout: usize, i: usize) -> *mut f32 { (BASE + LAYOUTS + (layout * FIELDS + i) * 4) as *mut f32 }
unsafe fn get(layout: usize, i: usize) -> f32 { unsafe { read_volatile(field(layout, i)) } }
fn near(a: f32, b: f32) -> bool { let d = a - b; let m = b * 0.0001; d <= m && d >= -m }

/// The numbers that differ: (place in the layout, the game's value, the right value).
/// The game uses 3/4 of the screen width for 640 units. Square units need height / 480.
fn plan(w: f32, h: f32) -> [(usize, f32, f32); 5] {
    let (game, right) = (w * 0.75 / 640.0, h / 480.0);
    [(0, game, right), (4, 1.0 / game, 1.0 / right), (12, w / game, w / right), (20, w / game, w / right),
     (26, (w - 640.0 * game) / 2.0, (w - 640.0 * right) / 2.0)]
}
/// The screen size a layout is made for, if it looks like a layout for a screen wider than 16:9.
unsafe fn wide(layout: usize) -> Option<(f32, f32)> {
    unsafe {
        let (w, h) = (get(layout, 8), get(layout, 9));
        if !(w >= 640.0 && w <= 32768.0 && h >= 480.0 && h <= 16384.0) || w / h < 1.8 { return None; }
        if near(get(layout, 1), h / 480.0) && near(get(layout, 2), w / 640.0) { Some((w, h)) } else { None }
    }
}
/// Replaces only numbers that hold exactly the expected value. Returns how many were replaced.
unsafe fn switch(layout: usize, correct: bool) -> usize {
    unsafe {
        let Some((w, h)) = wide(layout) else { return 0 };
        let mut n = 0;
        for (i, game, right) in plan(w, h) {
            let (from, to) = if correct { (game, right) } else { (right, game) };
            if near(get(layout, i), from) { write_volatile(field(layout, i), to); n += 1; }
        }
        n
    }
}
unsafe fn show(rva: usize, count: usize) {
    unsafe {
        for i in 0..count {
            put(b" ");
            let v = read_volatile((BASE + rva + i * 4) as *const u32);
            // Small whole numbers are sizes or counts. Everything else is shown as a float.
            if v < 0x1_0000 { num(v as u64) } else { float(v) }
        }
    }
}
unsafe fn describe() {
    unsafe {
        begin(); put(b"  renderer settings:"); show(VIDCONFIG, 12); end();
        for k in 0..4 { begin(); put(b"  layout "); num(k as u64); put(b":"); show(LAYOUTS + k * FIELDS * 4, FIELDS); end(); }
    }
}

// ---- Game window ---------------------------------------------------------------------

#[derive(Clone, Copy, PartialEq)]
struct View { w: i32, h: i32, style: i32 }
static mut SEEN: View = View { w: 0, h: 0, style: 0 };

unsafe extern "system" fn each_window(h: H, _: isize) -> i32 {
    unsafe {
        let mut pid = 0;
        GetWindowThreadProcessId(h, &mut pid);
        let mut r = Rect { l: 0, t: 0, r: 0, b: 0 };
        if pid == GetCurrentProcessId() && IsWindowVisible(h) != 0 && GetClientRect(h, &mut r) != 0
            && r.r as i64 * r.b as i64 > SEEN.w as i64 * SEEN.h as i64 {
            SEEN = View { w: r.r, h: r.b, style: GetWindowLongW(h, -16) };
        }
        1
    }
}
unsafe fn window() -> View {
    unsafe { SEEN = View { w: 0, h: 0, style: 0 }; EnumWindows(each_window, 0); SEEN }
}
// ---- Main work -----------------------------------------------------------------------

/// True only when the running program is named iw7_ship.exe.
unsafe fn game() -> bool {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(null_mut(), path.as_mut_ptr(), 599) as usize;
        let name = b"\\iw7_ship.exe";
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
/// A key went down since the last look, while the game is in front.
unsafe fn pressed(key: i32, down: &mut bool) -> bool {
    unsafe {
        let state = GetAsyncKeyState(key) as u16;
        let new = state & 1 != 0 || (state & 0x8000 != 0 && !*down);
        *down = state & 0x8000 != 0;
        let mut pid = 0;
        if new { GetWindowThreadProcessId(GetForegroundWindow(), &mut pid); }
        new && pid == GetCurrentProcessId()
    }
}

unsafe extern "system" fn work(own: H) -> u32 {
    unsafe {
        // In any other EXE, only pass dsound.dll calls through.
        if !game() { return 0; }
        open_log(own);
        begin(); put(b"Infinite Warfare ultrawide, test build 3. Selected ratio ");
        float(read_volatile(addr_of!(CONFIG.ratio)).to_bits()); put(b". The size comes from the game itself."); end();
        if !supported() { say(b"This game EXE is a different version. Nothing was changed."); return 0; }
        say(b"Loaded by the supported game EXE (Steam build 2715288). Waiting for its screen layouts.");
        let (mut on, mut down, mut logged, mut pending) = (true, false, SEEN, SEEN);
        // Corrections: since the start, in this second, in this minute. quick: the game keeps
        // overwriting them, so look all the time instead of about once a millisecond.
        let (mut total, mut now, mut minute, mut quick, mut calm) = (0u64, 0u64, 0u64, false, 0);
        let (mut second, mut keys, mut lines) = (0u64, 0u64, 0);
        loop {
            let rounds = if quick { 400 } else { 1 };
            for _ in 0..rounds {
                if on {
                    let before = [get(0, 0), get(1, 0)];
                    let n = switch(0, true) + switch(1, true);
                    if n > 0 {
                        total += 1; now += 1; minute += 1;
                        if total <= 6 {
                            begin(); put(b"Corrected "); num(n as u64); put(b" numbers. Horizontal scale was ");
                            float(before[0].to_bits()); put(b" and "); float(before[1].to_bits()); put(b", now ");
                            float(get(0, 0).to_bits()); put(b" and "); float(get(1, 0).to_bits()); end();
                        }
                    }
                }
                if quick { for _ in 0..40 { core::hint::spin_loop(); } }
            }
            if !quick { Sleep(1); }
            let time = GetTickCount64() - START;
            if time - keys < 40 { continue; }
            keys = time;
            if pressed(0x78, &mut down) {
                on = !on;
                let n = switch(0, on) + switch(1, on);
                begin(); put(b"F9 pressed. Correction "); put(if on { b"on" } else { b"off" }); put(b", numbers changed "); num(n as u64); end();
            }
            if time / 1000 == second { continue; }
            second = time / 1000;
            if now >= 20 && !quick { quick = true; begin(); put(b"The game overwrites its layouts, "); num(now); put(b" times in the last second. Looking all the time now."); end(); }
            if quick { calm = if now < 20 { calm + 1 } else { 0 }; if calm >= 5 { quick = false; calm = 0; say(b"The game stopped overwriting its layouts."); } }
            now = 0;
            if second % 60 == 0 && second <= 14400 {
                begin(); put(b"Still running. Correction "); put(if on { b"on" } else { b"off" }); put(b", corrected in the last minute "); num(minute);
                put(b", in total "); num(total); put(b", horizontal scale "); float(get(0, 0).to_bits()); put(b" and "); float(get(1, 0).to_bits()); end();
                minute = 0;
            }
            let seen = window();
            if seen != pending { pending = seen; }
            else if seen != logged && seen.w > 64 && seen.h > 64 && lines < 12 {
                logged = seen; lines += 1;
                begin(); put(b"Game window "); int(seen.w as i64); put(b" x "); int(seen.h as i64); put(b", style 0x"); hex(seen.style as u32 as u64, 8);
                put(b", screen as the game sees it "); int(GetSystemMetrics(0) as i64); put(b" x "); int(GetSystemMetrics(1) as i64); end();
                describe();
            }
        }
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
