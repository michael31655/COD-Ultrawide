//! TEST BUILD. Infinite Warfare (2016) campaign mod file. Built as a 64-bit dsound.dll and
//! placed beside iw7_ship.exe by the installer. The game imports this name itself. Every
//! dsound.dll function is passed on to Windows, so sound keeps working. dxgi.dll stays free
//! for ReShade. The EXE is never edited and no game code is changed.
//!
//! After the game has unpacked its data, this looks for the stored 16:9 ratio, logs what it
//! finds and changes that one value. Everything else is read only. Based on games/AW/ratio.
#![no_std]
#![allow(non_snake_case, static_mut_refs, dead_code)]

use core::arch::naked_asm;
use core::ffi::c_void;
use core::ptr::{addr_of, addr_of_mut, null, null_mut, read_volatile, write_volatile};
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
const TEXT: (usize, usize) = (0x1000, 0x142_7E00);
const RDATA: (usize, usize) = (0x143_5000, 0x30_C000);
const DATA: (usize, usize) = (0x174_1000, 0x995_249C);
const DATA_STORED: (usize, usize) = (0x174_1000, 0x4B_0800);
/// Where the renderer keeps its sizes and ratios, as named by the open source iw7-mod
/// project. Only logged, and only trusted if it matches the window.
const VIDCONFIG: usize = 0x8B9_D7A8;
/// Encrypted samples of the read-only data as stored in the EXE, one from each twelfth of
/// the area. The game replaces them while starting.
const STORED: [(usize, [u32; 4]); 12] = [
    (0x1436200, [0xF57ECD60, 0x705E36AA, 0x240FE3A1, 0x6DFC4F9A]),
    (0x149E200, [0x36D4B006, 0x1F6A22CE, 0xBEBEAED3, 0x297DB26F]),
    (0x14EA200, [0x3EC1F22A, 0x175DDEB2, 0xB7F77E9B, 0xAB4A4518]),
    (0x14FB200, [0x3EDF376E, 0x2344BEFC, 0xD7A32A7A, 0x39BF5B03]),
    (0x156F200, [0x4BC12E88, 0xAAE34AB3, 0xDF3860E1, 0x1E137A60]),
    (0x15A2210, [0x3DB06AB7, 0xD0EB2EA1, 0x501057B1, 0xC19A3E53]),
    (0x15C0210, [0xA598DF45, 0x9D3846E2, 0x68E35448, 0x66959F81]),
    (0x162B200, [0x3D15139F, 0x6E1BF0AA, 0xEF976A76, 0x3CADE22D]),
    (0x166B200, [0xAB5C9A11, 0x9EFBFFA0, 0x2EE1ECA9, 0xDC52349A]),
    (0x1688200, [0x6EFE7FAB, 0xB2072128, 0x4BED5406, 0x631528BA]),
    (0x16C0210, [0xA52932A3, 0x6B46A6E9, 0x26E18712, 0x6F106755]),
    (0x171F200, [0xC6876B2E, 0x6ED3BDDE, 0xAE97CD0C, 0x1525D1AD]),
];
/// Enough changed samples to go on if the area then stays still for a while.
const ENOUGH: usize = 9;
const STOCK: u32 = 0x3FE3_8E39; // exact bits of 16:9

#[repr(C)] struct Rect { l: i32, t: i32, r: i32, b: i32 }

#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" {
    fn CloseHandle(h: H) -> i32;
    fn CreateFileW(n: *const u16, a: u32, s: u32, sec: *const c_void, d: u32, f: u32, t: H) -> H;
    fn CreateThread(s: *const c_void, z: usize, f: unsafe extern "system" fn(H) -> u32, p: H, c: u32, i: *mut u32) -> H;
    fn DisableThreadLibraryCalls(h: H) -> i32;
    fn ExitThread(c: u32) -> !;
    fn GetCurrentProcess() -> H;
    fn GetCurrentProcessId() -> u32;
    fn GetModuleFileNameW(h: H, b: *mut u16, n: u32) -> u32;
    fn GetModuleHandleW(n: *const u16) -> H;
    fn GetProcAddress(h: H, n: *const u8) -> *const c_void;
    fn GetSystemDirectoryW(b: *mut u16, n: u32) -> u32;
    fn GetTickCount64() -> u64;
    fn LoadLibraryW(n: *const u16) -> H;
    fn ReadProcessMemory(p: H, a: *const c_void, b: *mut c_void, n: usize, r: *mut usize) -> i32;
    fn Sleep(ms: u32);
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

// ---- Reading memory. ReadProcessMemory on ourselves cannot fault. ---------------------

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

/// Calls `f(rva, value, next value)` for every position. Unreadable blocks are skipped and counted.
unsafe fn walk(area: (usize, usize), step: usize, f: &mut dyn FnMut(usize, u32, u32)) -> usize {
    unsafe {
        let (mut p, stop, mut skipped) = (area.0, area.0 + area.1, 0);
        while p < stop {
            let body = if stop - p < CHUNK { stop - p } else { CHUNK };
            let tail = if stop - p - body < KEEP { stop - p - body } else { KEEP };
            memset(addr_of_mut!(BUFFER) as H, 0, CHUNK + KEEP);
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
unsafe fn neighbours(rva: usize, before: usize, count: usize) {
    unsafe {
        begin(); put(b"    from 0x"); hex((rva - before * 4) as u64, 8); put(b":");
        for i in 0..count {
            put(b" ");
            match dword(rva - before * 4 + i * 4) {
                // Small whole numbers are sizes or counts. Everything else is shown as a float.
                Some(v) if v < 0x1_0000 => num(v as u64),
                Some(v) => { float(v); }
                None => put(b"?"),
            }
        }
        end();
    }
}
unsafe fn report(label: &[u8], area: (usize, usize), want: u32, context: bool) -> Hits {
    unsafe {
        let h = find(area, want);
        begin(); put(b"  "); put(label); put(b" found "); num(h.total as u64); put(b":");
        for i in 0..h.total.min(16) { put(b" 0x"); hex(h.at[i] as u64, 8); }
        end();
        if context { for i in 0..h.total.min(8) { neighbours(h.at[i], 8, 20); } }
        h
    }
}
/// Which instructions read a value, so later builds can tell a live constant from an unused one.
unsafe fn users(target: usize) -> usize {
    unsafe {
        let (mut list, mut total) = ([0usize; 12], 0);
        let skipped = walk(TEXT, 1, &mut |a, v, _| {
            let aim = (a as i64 + 4 + v as i32 as i64) as usize;
            if aim == target || aim + 1 == target { if total < 12 { list[total] = a; } total += 1; }
        });
        begin(); put(b"  code references to 0x"); hex(target as u64, 8); put(b": "); num(total as u64);
        for a in list.iter().take(total.min(12)) { put(b" 0x"); hex(*a as u64, 8); }
        if skipped > 0 { put(b"  unreadable blocks "); num(skipped as u64); }
        end();
        total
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
/// Finds two neighbouring values in the game's working data and shows what is around them.
unsafe fn pairs(label: &[u8], a: u32, b: u32, before: usize, count: usize) {
    unsafe {
        let mut hits = [0usize; 10]; let mut total = 0;
        walk(DATA, 4, &mut |p, x, y| if x == a && y == b {
            if total < 10 { hits[total] = p; } total += 1;
        });
        begin(); put(b"  "); put(label); put(b" "); num(total as u64); end();
        for p in hits.iter().take(total.min(10)) { neighbours(*p, before, count); }
    }
}
/// Where the game keeps its size and ratio while running. Read only.
unsafe fn describe(v: View) {
    unsafe {
        let ratio = v.w as f32 / v.h as f32;
        // Scene size, display size, three small fields, then window, scene and display ratio.
        say(b"  renderer settings:");
        neighbours(VIDCONFIG, 0, 12);
        pairs(b"size pairs in game data", v.w as u32, v.h as u32, 4, 24);
        // The HUD layout stores its size as fractions, with its scale 8 values earlier.
        pairs(b"HUD layouts in game data", (v.w as f32).to_bits(), (v.h as f32).to_bits(), 8, 30);
        report(b"16:9 in game data", DATA, STOCK, false);
        if ratio.to_bits() != STOCK { report(b"window ratio in game data", DATA, ratio.to_bits(), false); }
    }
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
/// How many samples no longer match the EXE on disk.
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
        // In any other EXE, only pass dsound.dll calls through.
        if !game() { return 0; }
        open_log(own);
        let wanted = read_volatile(addr_of!(CONFIG.ratio)).to_bits();
        begin(); put(b"Infinite Warfare ultrawide, test build 1. Selected ratio "); float(wanted); end();
        if !supported() { say(b"This game EXE is a different version. Nothing was changed."); return 0; }
        say(b"Loaded by the supported game EXE (Steam build 2715288). Waiting for the game to unpack.");
        // Wait until the samples have changed and the whole area has stopped changing. A few
        // samples may never change, so most of them are enough after a longer still period.
        // On a timeout, still write the report but leave the game alone.
        let mut ready = false;
        let mut last = (0u64, usize::MAX);
        let mut since = START;
        while GetTickCount64() - START < 120_000 {
            let changed = unpacked();
            if changed < ENOUGH { Sleep(1); continue; }
            let next = checksum(RDATA);
            let now = GetTickCount64();
            if next.1 != 0 || next != last { last = next; since = now; }
            else if changed == STORED.len() || now - since >= 500 { ready = true; break; }
            Sleep(5);
        }
        begin(); put(if ready { b"Game data is unpacked. Changed samples " } else { b"Timed out waiting for the game data. Changed samples " });
        num(unpacked() as u64); put(b" of "); num(STORED.len() as u64); end();

        let main = find(RDATA, STOCK);
        let mut target = 0;
        if ready && main.total == 1 {
            target = main.at[0];
        } else if ready && main.total > 1 && main.total <= main.at.len() {
            // Several copies. Use the one the game's code reads, if there is only one such copy.
            say(b"More than one 16:9 value. Checking which ones the code reads.");
            let mut used = 0;
            for a in main.at.iter().take(main.total) { if users(*a) > 0 { used += 1; target = *a; } }
            if used != 1 { target = 0; }
        }
        begin(); put(b"16:9 values found: "); num(main.total as u64);
        if target != 0 {
            put(b". Changing the one at 0x"); hex(target as u64, 8); put(b" now."); end();
            if set(target, wanted) { say(b"Changed and read back correctly."); }
            else { say(b"The value could not be changed."); target = 0; }
        } else { put(b". Nothing was changed."); end(); }

        say(b"Values for the next build:");
        if target != 0 { neighbours(target, 8, 20); users(target); }
        else { for i in 0..main.total.min(8) { neighbours(main.at[i], 8, 20); users(main.at[i]); } }
        report(b"16:9 rounded down", RDATA, 0x3FE3_8E38, true);
        report(b"16:9 rounded up", RDATA, 0x3FE3_8E3A, true);
        report(b"16:9 double, high half", RDATA, 0x3FFC_71C7, true);
        report(b"9:16", RDATA, 0x3F10_0000, true);
        report(b"4:3", RDATA, 0x3FAA_AAAB, true);
        report(b"16:10", RDATA, 0x3FCC_CCCD, true);
        report(b"21:9", RDATA, 0x4015_5555, true);
        report(b"64:27", RDATA, 0x4017_B426, true);
        report(b"16:9 in stored game data", DATA_STORED, STOCK, true);

        begin(); put(b"Screen as the game sees it "); int(GetSystemMetrics(0) as i64); put(b" x "); int(GetSystemMetrics(1) as i64); end();
        // Watch for half an hour. Logs each window size once it has settled.
        let (mut logged, mut pending, mut changes, mut warned) = (SEEN, SEEN, 0, false);
        for _ in 0..1800 {
            Sleep(1000);
            let now = window();
            if now != pending { pending = now; }
            else if now != logged && now.w > 64 && now.h > 64 && changes < 12 {
                logged = now; changes += 1;
                begin(); put(b"Game window "); int(now.w as i64); put(b" x "); int(now.h as i64);
                put(b", ratio "); float((now.w as f32 / now.h as f32).to_bits());
                put(b", style 0x"); hex(now.style as u32 as u64, 8); end();
                describe(now);
                say(b"  done");
            }
            if target != 0 && !warned && dword(target) != Some(wanted) {
                warned = true;
                say(b"The game put a different value back.");
            }
        }
        say(b"Finished watching.");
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
