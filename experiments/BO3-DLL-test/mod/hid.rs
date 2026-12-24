//! TEST BUILD. Black Ops III (2015) campaign mod file. Built as a 64-bit hid.dll and placed
//! beside BlackOps3.exe by the installer. The game imports this name itself. Every hid.dll
//! function is passed on to Windows, so controllers keep working. dxgi.dll stays free for
//! ReShade. The EXE is never edited and no game code is changed.
//!
//! After the game has unpacked its data, this looks for the stored 16:9 ratio, logs what it
//! finds and changes that one value. With "check only" selected it changes nothing. Based on
//! games/AW/ratio and experiments/IW-DLL-test.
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
static mut CONFIG: Config = Config { tag: *b"COD-ULTRAWIDE-B3\0\0\0\0", ratio: 16.0 / 9.0 };

// Steam build 24784313 of BlackOps3.exe. Any other EXE is left alone. Campaign, multiplayer
// and Zombies share this EXE, so the mod cannot tell which of them is being played.
// Windows loads this game at a different address each time, so BASE is set while running.
static mut BASE: usize = 0;
const STAMP: u32 = 0x6A7B_6355;
const IMAGE: u32 = 0x1D75_BC00;
const TEXT: (usize, usize) = (0x1000, 0x2EF_C600);
const RDATA: (usize, usize) = (0x2F0_8000, 0x34_9E00);
const DATA: (usize, usize) = (0x325_2000, 0x175D_6360);
const DATA_STORED: (usize, usize) = (0x325_2000, 0x3A_3600);
/// Encrypted samples of the read-only data as stored in the EXE, one from each twelfth of
/// the area. The game replaces them while starting. Windows adjusts addresses in parts of
/// this area when it loads the EXE, so none of the samples are in those parts.
const STORED: [(usize, [u32; 4]); 12] = [
    (0x2F14200, [0xE10916DB, 0x281CBEB7, 0xFECF8A04, 0xDF4B11BF]),
    (0x2F4F200, [0x146B2DCB, 0x75AEB4BF, 0x007EF674, 0x2B6F77BD]),
    (0x2F95200, [0xC00837B8, 0xE432B8F2, 0x7C3E4678, 0x415FD5E2]),
    (0x2FDB200, [0x55B66ECF, 0x5C460146, 0x17EC29E6, 0x9D6CBB2A]),
    (0x3021200, [0xD1ED38A9, 0x88B33CC7, 0x46E48ECF, 0xB5266CA0]),
    (0x3093200, [0xA0F7A8F7, 0xB24A4EF3, 0xBDD777BA, 0xEC5EA021]),
    (0x30AE200, [0xCFC4B993, 0x6D9E78B9, 0x0C378826, 0x5A8092E3]),
    (0x30F4200, [0x502AC681, 0x8374D9C7, 0x66B257EA, 0x60AC4459]),
    (0x313A200, [0xDA0AEDBE, 0xE5B7622F, 0x7CC4ABB1, 0x5EAC88BF]),
    (0x3180200, [0xDA8CBF3C, 0x9F4AEE75, 0x82AC380F, 0x3575FEF4]),
    (0x31C6200, [0x6304363B, 0xE3B85E55, 0x513165C3, 0xF70EA56B]),
    (0x320C200, [0x00939BAF, 0xA55E13B7, 0x26AB6882, 0x4A889AA4]),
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

// ---- Pass hid.dll through to Windows -------------------------------------------------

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

unsafe fn open_log(own: H) {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(own, path.as_mut_ptr(), 520) as usize;
        if n == 0 || n >= 520 { return; }
        let mut cut = n;
        while cut > 0 && path[cut - 1] != b'\\' as u16 { cut -= 1; }
        let name = b"COD-Ultrawide-BO3.log\0";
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
struct Found { at: [usize; 10], total: usize }
impl Found {
    fn add(&mut self, a: usize) { if self.total < 10 { self.at[self.total] = a; } self.total += 1; }
}
/// Where the game keeps its sizes and ratios while running. Read only. The area is 391 MB,
/// so everything is collected in one pass.
unsafe fn describe(v: View) {
    unsafe {
        const NONE: Found = Found { at: [0; 10], total: 0 };
        let mut f = [NONE; 5];
        let (w, h, ratio) = (v.w as u32, v.h as u32, (v.w as f32 / v.h as f32).to_bits());
        let (fw, fh) = ((v.w as f32).to_bits(), (v.h as f32).to_bits());
        let (cw, ch) = (1280.0f32.to_bits(), 720.0f32.to_bits());
        walk(DATA, 4, &mut |p, x, y| {
            if x == w && y == h { f[0].add(p); }
            if x == fw && y == fh { f[1].add(p); }
            if x == cw && y == ch { f[2].add(p); }
            if x == STOCK { f[3].add(p); }
            if x == ratio && ratio != STOCK { f[4].add(p); }
        });
        let names: [(&[u8], usize, usize); 5] = [(b"window size, whole numbers", 4, 24), (b"window size, fractions", 8, 30),
            (b"1280 x 720, fractions", 8, 30), (b"16:9", 8, 20), (b"window ratio", 8, 20)];
        for (n, g) in names.iter().zip(f.iter()) {
            begin(); put(b"  in game data, "); put(n.0); put(b": "); num(g.total as u64); end();
            for p in g.at.iter().take(g.total.min(10)) { neighbours(*p, n.1, n.2); }
        }
    }
}

// ---- Main work -----------------------------------------------------------------------

/// True only when the running program is named BlackOps3.exe.
unsafe fn game() -> bool {
    unsafe {
        let mut path = [0u16; 600];
        let n = GetModuleFileNameW(null_mut(), path.as_mut_ptr(), 599) as usize;
        let name = b"\\blackops3.exe";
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

unsafe extern "system" fn work(own: H) -> u32 {
    unsafe {
        // In any other EXE, only pass hid.dll calls through.
        if !game() { return 0; }
        open_log(own);
        let wanted = read_volatile(addr_of!(CONFIG.ratio)).to_bits();
        begin(); put(b"Black Ops III ultrawide, test build 1. Selected ratio "); float(wanted);
        if wanted == STOCK { put(b" (check only)"); }
        end();
        if !supported() { say(b"This game EXE is a different version. Nothing was changed."); return 0; }
        say(b"Loaded by the supported game EXE (Steam build 24784313). Waiting for the game to unpack.");
        // Wait until the samples have changed and the whole area has stayed the same for half a
        // second. A few samples may never change, so most of them are enough. Only reads, and
        // not too often, to stay out of the way while the game starts. On a timeout, still
        // write the report but leave the game alone.
        let mut ready = false;
        let mut last = (0u64, usize::MAX);
        let mut since = START;
        while GetTickCount64() - START < 120_000 {
            let changed = unpacked();
            if changed < ENOUGH { Sleep(10); continue; }
            let next = checksum(RDATA);
            let now = GetTickCount64();
            if next.1 != 0 || next != last { last = next; since = now; }
            else if now - since >= 500 { ready = true; break; }
            Sleep(20);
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
        let mut written = false;
        if target != 0 && wanted == STOCK {
            put(b". Check only: the one at 0x"); hex(target as u64, 8); put(b" would be changed. Nothing was changed."); end();
        } else if target != 0 {
            put(b". Changing the one at 0x"); hex(target as u64, 8); put(b" now."); end();
            written = set(target, wanted);
            say(if written { b"Changed and read back correctly." } else { b"The value could not be changed." });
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
        for second in 1..=1800 {
            Sleep(1000);
            // Shows how long the game stayed open if it closes itself.
            if second % 60 == 0 { say(b"Still running."); }
            let now = window();
            if now != pending { pending = now; }
            else if now != logged && now.w > 64 && now.h > 64 && changes < 6 {
                logged = now; changes += 1;
                begin(); put(b"Game window "); int(now.w as i64); put(b" x "); int(now.h as i64);
                put(b", ratio "); float((now.w as f32 / now.h as f32).to_bits());
                put(b", style 0x"); hex(now.style as u32 as u64, 8); end();
                describe(now);
                say(b"  done");
            }
            if written && !warned && dword(target) != Some(wanted) {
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
