//! TEST BUILD. Modern Warfare 2 Campaign Remastered (2020) mod file. Built as a 64-bit hid.dll and
//! placed beside MW2CR.exe by the installer. The game imports this name itself.
//! Every hid.dll function is passed on to Windows, so controllers keep working. dxgi.dll stays free for ReShade. The EXE
//! is never edited and no game code is changed.
//!
//! The game's read-only data is plain on disk but its code is encrypted. After the game has unpacked
//! its code, this checks that the code reads one stored 64:27 ratio at a known address, logs what it
//! finds and leaves the value alone. F9 switches it between 64:27 and the chosen ratio. Modern Warfare
//! Remastered has the same value and reaches 32:9 without a change, so it may not matter here either. The
//! 16:9 values are only reported. It also tells Windows that the program handles display scaling,
//! shortens the resolution list and measures the picture, see graphics.rs. With "check only" selected
//! nothing is changed, only logged and measured. In any other program, or built without a game
//! profile, it only passes calls through. Based on
//! experiments/MWR-DLL-test, whose game has the same layout.
#![no_std]
#![allow(non_snake_case, static_mut_refs, dead_code)]

use core::arch::naked_asm;
use core::ffi::c_void;
use core::ptr::{addr_of, addr_of_mut, null, null_mut, read_volatile, write_volatile};
use core::sync::atomic::{AtomicUsize, Ordering::*};

type H = *mut c_void;

/// The installer finds this tag and stores the selected ratio directly after it.
#[repr(C)]
pub struct Config { tag: [u8; 20], ratio: f32 }
#[used]
static mut CONFIG: Config = Config { tag: *b"COD-ULTRAWIDE-H2\0\0\0\0", ratio: 64.0 / 27.0 };

// ===== GAME PROFILE =====================================================================
// Everything specific to one version of the campaign EXE is in profile.rs, written by profile.py:
// PROFILED, GAME_VERSION, EXE_SIZE, EXE_SHA256, STAMP, IMAGE, TEXT, RDATA, DATA, DATA_STORED, STORED,
// and TARGET and TARGET_RVA: the value this mod changes and where it must be.
// build.ps1 says which file to use. The tests use a synthetic one.
include!(env!("MW2CR_PROFILE"));
/// The only program this mod works in, in lower case. Kept here so that no profile can change it.
const CAMPAIGN: &[u8] = b"\\mw2cr.exe";
// ========================================================================================

/// Where Windows put the EXE. Set while running, because it can differ from the usual address.
static mut BASE: usize = 0;
/// Enough changed code samples to go on. A few may never change.
const ENOUGH: usize = 9;
const STOCK: u32 = 0x3FE3_8E39; // exact bits of 16:9, never changed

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
    fn MoveFileExW(a: *const u16, b: *const u16, f: u32) -> i32;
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
    fn EnumDisplaySettingsW(d: *const u16, m: u32, s: *mut u32) -> i32;
    fn GetForegroundWindow() -> H;
    fn GetAsyncKeyState(k: i32) -> i16;
    fn IsProcessDPIAware() -> i32;
    fn SetProcessDPIAware() -> i32;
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

// ---- Pass hid.dll through to Windows -------------------------------------------------
// If the game does not import hid.dll, this part changes: COUNT, the DLL name in resolve() and the
// list in forward!. For imports by number, experiments/IW-DLL-test/mod has a version that sets them.

const COUNT: usize = 47;
static REAL: [AtomicUsize; COUNT] = [const { AtomicUsize::new(0) }; COUNT];
static SYSTEM: AtomicUsize = AtomicUsize::new(0);

extern "system" fn unavailable() -> usize { 0 }

/// First use of a function. Loaded here, not in DllEntry, to stay clear of the loader lock.
unsafe extern "system" fn resolve(index: usize) -> usize {
    unsafe {
        let mut module = SYSTEM.load(Acquire);
        if module == 0 {
            let mut path = [0u16; 300];
            let n = GetSystemDirectoryW(path.as_mut_ptr(), 260) as usize;
            if n > 0 && n < 260 {
                for (i, c) in b"\\hid.dll".iter().enumerate() { path[n + i] = *c as u16; }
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
forward! {
    0 HidD_FlushQueue
    1 HidD_FreePreparsedData
    2 HidD_GetAttributes
    3 HidD_GetConfiguration
    4 HidD_GetFeature
    5 HidD_GetHidGuid
    6 HidD_GetIndexedString
    7 HidD_GetInputReport
    8 HidD_GetManufacturerString
    9 HidD_GetMsGenreDescriptor
    10 HidD_GetNumInputBuffers
    11 HidD_GetPhysicalDescriptor
    12 HidD_GetPreparsedData
    13 HidD_GetProductString
    14 HidD_GetSerialNumberString
    15 HidD_Hello
    16 HidD_SetConfiguration
    17 HidD_SetFeature
    18 HidD_SetNumInputBuffers
    19 HidD_SetOutputReport
    20 HidP_GetButtonArray
    21 HidP_GetButtonCaps
    22 HidP_GetCaps
    23 HidP_GetData
    24 HidP_GetExtendedAttributes
    25 HidP_GetLinkCollectionNodes
    26 HidP_GetScaledUsageValue
    27 HidP_GetSpecificButtonCaps
    28 HidP_GetSpecificValueCaps
    29 HidP_GetUsageValue
    30 HidP_GetUsageValueArray
    31 HidP_GetUsages
    32 HidP_GetUsagesEx
    33 HidP_GetValueCaps
    34 HidP_GetVersionInternal
    35 HidP_InitializeReportForID
    36 HidP_MaxDataListLength
    37 HidP_MaxUsageListLength
    38 HidP_SetButtonArray
    39 HidP_SetData
    40 HidP_SetScaledUsageValue
    41 HidP_SetUsageValue
    42 HidP_SetUsageValueArray
    43 HidP_SetUsages
    44 HidP_TranslateUsagesToI8042ScanCodes
    45 HidP_UnsetUsages
    46 HidP_UsageListDifference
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

static mut OWN: H = null_mut();
/// Puts the folder of this DLL into `path` and returns its length, or 0.
unsafe fn own_folder(path: &mut [u16; 600]) -> usize {
    unsafe {
        let n = GetModuleFileNameW(OWN, path.as_mut_ptr(), 520) as usize;
        if n == 0 || n >= 520 { return 0; }
        let mut cut = n;
        while cut > 0 && path[cut - 1] != b'\\' as u16 { cut -= 1; }
        cut
    }
}
unsafe fn open_log(own: H) {
    unsafe {
        let mut path = [0u16; 600];
        let mut before = [0u16; 600];
        OWN = own;
        let cut = own_folder(&mut path);
        if cut == 0 { return; }
        own_folder(&mut before);
        for (i, c) in b"COD-Ultrawide-MW2CR.log\0".iter().enumerate() { path[cut + i] = *c as u16; }
        // Keep one older log, so a second start does not wipe the first.
        for (i, c) in b"COD-Ultrawide-MW2CR-previous.log\0".iter().enumerate() { before[cut + i] = *c as u16; }
        MoveFileExW(path.as_ptr(), before.as_ptr(), 1);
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
/// Which instructions read a value. Fills in the first addresses, returns the total and unreadable blocks.
unsafe fn references(target: usize, list: &mut [usize; 12]) -> (usize, usize) {
    unsafe {
        let mut total = 0;
        let skipped = walk(TEXT, 1, &mut |a, v, _| {
            let aim = (a as i64 + 4 + v as i32 as i64) as usize;
            if aim == target || aim + 1 == target { if total < 12 { list[total] = a; } total += 1; }
        });
        (total, skipped)
    }
}
unsafe fn users(target: usize) {
    unsafe {
        let mut list = [0usize; 12];
        let (total, skipped) = references(target, &mut list);
        begin(); put(b"  code references to 0x"); hex(target as u64, 8); put(b": "); num(total as u64);
        for a in list.iter().take(total.min(12)) { put(b" 0x"); hex(*a as u64, 8); }
        if skipped > 0 { put(b"  unreadable blocks "); num(skipped as u64); }
        end();
    }
}

include!("graphics.rs");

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
struct Found { at: [usize; 10], total: usize }
impl Found {
    fn add(&mut self, a: usize) { if self.total < 10 { self.at[self.total] = a; } self.total += 1; }
}
/// References to the value this mod changes and to every 16:9 value.
unsafe fn live() {
    unsafe {
        users(TARGET_RVA);
        let h = find(RDATA, STOCK);
        for i in 0..h.total.min(8) { users(h.at[i]); }
    }
}
/// Where the game keeps its sizes and ratios while running. Read only. The area can
/// be hundreds of megabytes, so everything is collected in one pass.
unsafe fn describe(v: View) {
    unsafe {
        const NONE: Found = Found { at: [0; 10], total: 0 };
        let mut f = [NONE; 8];
        let (w, h, ratio) = (v.w as u32, v.h as u32, (v.w as f32 / v.h as f32).to_bits());
        let (fw, fh) = ((v.w as f32).to_bits(), (v.h as f32).to_bits());
        let (cw, ch) = (1280.0f32.to_bits(), 720.0f32.to_bits());
        walk(DATA, 4, &mut |p, x, y| {
            if x == w && y == h { f[0].add(p); }
            if x == fw && y == fh { f[1].add(p); }
            if x == cw && y == ch { f[2].add(p); }
            if x == STOCK { f[3].add(p); }
            if x == ratio && ratio != STOCK && ratio != TARGET { f[4].add(p); }
            if x == TARGET { f[5].add(p); }
            // Full height but narrower than the window: the likely size of a picture with side bars.
            if y == h && x >= h && x < w { f[6].add(p); }
            if y == fh && x >= fh && x < fw { f[7].add(p); }
        });
        let names: [(&[u8], usize, usize); 8] = [(b"window size, whole numbers", 4, 24), (b"window size, fractions", 8, 30),
            (b"1280 x 720, fractions", 8, 30), (b"16:9", 8, 20), (b"window ratio", 8, 20), (b"64:27", 8, 20),
            (b"narrower picture, whole numbers", 4, 24), (b"narrower picture, fractions", 8, 30)];
        for (n, g) in names.iter().zip(f.iter()) {
            begin(); put(b"  in game data, "); put(n.0); put(b": "); num(g.total as u64); end();
            for p in g.at.iter().take(g.total.min(10)) { neighbours(*p, n.1, n.2); }
        }
    }
}

// ---- Main work -----------------------------------------------------------------------

/// True only when the running program is the game itself.
unsafe fn campaign() -> bool {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(null_mut(), path.as_mut_ptr(), 599) as usize;
        let name = CAMPAIGN;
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
        if base == 0 { return false; }
        BASE = base;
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

/// The game's own 64:27, or anything that is not a wider ratio, means check only.
unsafe fn check_only() -> bool {
    unsafe {
        let wanted = read_volatile(addr_of!(CONFIG.ratio));
        !(wanted > f32::from_bits(TARGET) && wanted < 8.0)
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
/// Set in DllEntry: 0 not tried, 1 was already on, 2 turned on, 3 refused.
static mut SCALING: u32 = 0;

unsafe extern "system" fn work(own: H) -> u32 {
    unsafe {
        // In any other EXE, only pass hid.dll calls through.
        if !campaign() { return 0; }
        let version = supported();
        if version { graphics(); }
        open_log(own);
        let wanted = read_volatile(addr_of!(CONFIG.ratio)).to_bits();
        let check = check_only();
        begin(); put(b"MW2 Campaign Remastered ultrawide, test build 3. Selected ratio "); float(wanted);
        if check { put(b" (check only)"); }
        end();
        if !version { say(b"This campaign EXE is a different version. Nothing was changed."); return 0; }
        begin(); put(b"Loaded by the supported campaign EXE (version "); put(GAME_VERSION.as_bytes());
        put(b"). Waiting for the game to unpack its code."); end();
        say(match SCALING { 1 => b"Display scaling: the program already handles it.", 2 => b"Display scaling: turned off for this program.",
            3 => b"Display scaling: Windows refused the change.", _ => b"Display scaling: left alone." });
        flush();
        // Wait until enough code samples have changed and two scans give the same number of places
        // that read the value, at least one. If the value itself is not where it should be, two equal
        // scans are enough to stop. Only reads. On a timeout, still write the report but change nothing.
        let mut list = [0usize; 12];
        let (mut settled, mut placed, mut count, mut last) = (false, false, 0, usize::MAX);
        let (mut found, mut enough) = (Hits { at: [0; 16], total: 0 }, 0);
        while GetTickCount64() - START < 120_000 {
            flush();
            if unpacked() < ENOUGH { Sleep(10); continue; }
            if enough == 0 { enough = GetTickCount64(); }
            found = find(RDATA, TARGET);
            placed = found.total == 1 && found.at[0] == TARGET_RVA;
            let next = references(TARGET_RVA, &mut list);
            count = next.0;
            if next.1 == 0 && count == last && (count > 0 || !placed) { settled = true; break; }
            last = if next.1 == 0 { count } else { usize::MAX };
            Sleep(if GetTickCount64() - enough < 10_000 { 200 } else { 1000 });
        }
        begin(); put(if settled { b"Game code is unpacked. Changed samples " } else { b"Timed out waiting for the game code. Changed samples " });
        num(unpacked() as u64); put(b" of "); num(STORED.len() as u64); end();
        if enough == 0 { found = find(RDATA, TARGET); placed = found.total == 1 && found.at[0] == TARGET_RVA; count = references(TARGET_RVA, &mut list).0; }

        begin(); put(b"64:27 values found: "); num(found.total as u64); put(b", code references: "); num(count as u64); put(b". ");
        let mut ready = false;
        if !settled || !placed || count == 0 {
            put(if found.total != 1 { b"There must be exactly one" } else if !placed { b"It is not at the expected address" }
                else if count == 0 { b"No code reads it" } else { b"The code did not settle" });
            put(b". Nothing was changed."); end();
        } else if check {
            put(b"Check only: the one at 0x"); hex(TARGET_RVA as u64, 8); put(b" would be changed. Nothing was changed."); end();
        } else {
            put(b"The one at 0x"); hex(TARGET_RVA as u64, 8); put(b" is left alone. F9 switches it."); end();
            ready = true;
        }

        say(b"Values for the next build:");
        neighbours(TARGET_RVA, 8, 20);
        live();
        report(b"16:9", RDATA, STOCK, true);
        report(b"16:9 rounded down", RDATA, 0x3FE3_8E38, true);
        report(b"16:9 rounded up", RDATA, 0x3FE3_8E3A, true);
        report(b"16:9 double, high half", RDATA, 0x3FFC_71C7, true);
        report(b"9:16", RDATA, 0x3F10_0000, true);
        report(b"4:3", RDATA, 0x3FAA_AAAB, true);
        report(b"16:10", RDATA, 0x3FCC_CCCD, true);
        for (name, bits) in [(&b"64:27"[..], TARGET), (&b"21:9"[..], 0x4015_5555), (&b"43:18"[..], 0x4018_E38E)] {
            let h = report(name, RDATA, bits, true);
            for i in 0..h.total.min(8) { if h.at[i] != TARGET_RVA { users(h.at[i]); } }
        }
        report(b"16:9 in stored game data", DATA_STORED, STOCK, true);
        report(b"64:27 in stored game data", DATA_STORED, TARGET, true);

        begin(); put(b"Screen as the game sees it "); int(GetSystemMetrics(0) as i64); put(b" x "); int(GetSystemMetrics(1) as i64); end();
        // Watch for half an hour. Logs each window size once it has settled.
        let (mut logged, mut pending, mut changes, mut warned, mut again) = (SEEN, SEEN, 0, false, 0);
        let (mut current, mut down) = (TARGET, false);
        let mut due;
        let since = GetTickCount64();
        for second in 1..=1800u64 {
            due = false;
            loop {
                Sleep(50);
                if GetTickCount64() - since >= second * 1000 { due = true; }
                if !pressed(0x78, &mut down) { if due { break; } continue; }
                begin(); put(b"F9 pressed. ");
                if !ready { put(b"Nothing was changed."); end(); continue; }
                let next = if current == TARGET { wanted } else { TARGET };
                if set(TARGET_RVA, next) { current = next; put(b"Changed and read back correctly, now "); float(next); }
                else { put(b"The value could not be changed."); }
                end();
                // Look again shortly after, in case the game follows at once.
                if logged.w > 0 { again = second + 3; }
            }
            flush();
            // Shows how long the game stayed open if it closes itself.
            if second % 60 == 0 { say(b"Still running."); }
            let now = window();
            if now != pending { pending = now; }
            else if now != logged && now.w > 64 && now.h > 64 && changes < 6 {
                logged = now; changes += 1; again = second + 20;
                begin(); put(b"Game window "); int(now.w as i64); put(b" x "); int(now.h as i64);
                put(b", ratio "); float((now.w as f32 / now.h as f32).to_bits());
                put(b", style 0x"); hex(now.style as u32 as u64, 8); end();
                live();
                describe(now);
                say(b"  done");
            } else if second == again && now == logged {
                // The renderer may set its ratio after the window appears.
                say(b"Same window, second look:");
                live();
                describe(now);
                say(b"  done");
            }
            if ready && !warned && dword(TARGET_RVA) != Some(current) {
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
        // Without a game profile there is no worker, no log and no change of any kind.
        if reason == 1 && PROFILED {
            START = GetTickCount64();
            DisableThreadLibraryCalls(own);
            // This has to come before the game's first window. It is what "High DPI scaling override: Application" does.
            if campaign() && supported() && !check_only() {
                SCALING = if IsProcessDPIAware() != 0 { 1 } else if SetProcessDPIAware() != 0 { 2 } else { 3 };
            }
            let t = CreateThread(null(), 0, work, own, 0, null_mut());
            if !t.is_null() { CloseHandle(t); }
        }
        1
    }
}
