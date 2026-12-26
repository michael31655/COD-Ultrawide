// The part of the mod that works on Windows' own graphics objects (DXGI and Direct3D 11). Included by hid.rs.
// It replaces entries in their method tables, as the Black Ops III mod does. Game code and game files stay as they are.
//
// 1. Resolution list. Windows can report hundreds of modes, sorted from small to large, and can leave out the one in
//    use. Games keep a fixed number of them, so the largest can be lost. The game gets a short list instead:
//    each size and refresh rate once, the 16 largest sizes, always with the desktop's current size.
// 2. Measuring. Every two seconds one finished frame is copied and its black edges are measured. That shows in the
//    log whether the bars are gone. A few small pictures are saved, so shapes can be checked without another start.
//
// These functions run on the game's threads. They leave notes, and the worker thread writes them to the log.

#[repr(C)] #[derive(Clone, Copy)]
struct Mode { w: u32, h: u32, num: u32, den: u32, format: u32, scan: u32, scaling: u32 }
#[repr(C)] struct OutputDesc { name: [u16; 32], area: Rect, attached: i32, turned: i32, monitor: H }
#[repr(C)] struct TextureDesc { w: u32, h: u32, mips: u32, layers: u32, format: u32, samples: u32, quality: u32, usage: u32, bind: u32, cpu: u32, misc: u32 }
#[repr(C)] struct Mapped { data: *const u8, row: u32, depth: u32 }

const FACTORY: [u32; 4] = [0x7B7166EC, 0x44AE21C7, 0xAEC91AB2, 0x69E31A32];
const TEXTURE: [u32; 4] = [0x6F15AAF2, 0x4E89D208, 0x9548B49A, 0x9C4FD335];
const MORE_DATA: i32 = 0x887A0003u32 as i32;
const MOST_SIZES: usize = 16;
const MOST_MODES: usize = 128;

/// Calls method `slot` of a COM object.
macro_rules! com {
    ($o:expr, $slot:expr $(, $a:expr => $t:ty)*) => {{
        let o: H = $o;
        core::mem::transmute::<usize, unsafe extern "system" fn(H $(, $t)*) -> i32>(*(*(o as *const *const usize)).add($slot))(o $(, $a)*)
    }};
}
unsafe fn release(o: H) { unsafe { if !o.is_null() { com!(o, 2); } } }

// ---- Method tables -------------------------------------------------------------------

#[derive(Clone, Copy)] struct Hook { table: usize, slot: usize, old: usize }
static mut HOOKS: [Hook; 32] = [Hook { table: 0, slot: 0, old: 0 }; 32];
static HOOKED: AtomicUsize = AtomicUsize::new(0);
static HOOKING: AtomicUsize = AtomicUsize::new(0);

unsafe fn lock(l: &AtomicUsize) { unsafe { while l.swap(1, Acquire) != 0 { Sleep(0); } } }
fn unlock(l: &AtomicUsize) { l.store(0, Release); }

unsafe fn hook(o: H, slot: usize, mine: usize) -> bool {
    unsafe {
        let table = *(o as *const usize);
        let entry = (table + slot * 8) as *mut usize;
        lock(&HOOKING);
        let n = HOOKED.load(Acquire);
        let known = HOOKS.iter().take(n).any(|k| k.table == table && k.slot == slot);
        let mut ok = known;
        if !known && n < 32 && read_volatile(entry) != mine {
            let mut old = 0;
            if VirtualProtect(entry as H, 8, 4, &mut old) != 0 {
                HOOKS[n] = Hook { table, slot, old: read_volatile(entry) };
                HOOKED.store(n + 1, Release);
                write_volatile(entry, mine);
                let mut unused = 0;
                VirtualProtect(entry as H, 8, old, &mut unused);
                ok = true;
            }
        }
        unlock(&HOOKING);
        ok
    }
}
/// What was in the table before. Another mod may have copied the table, so any entry for the slot will do.
unsafe fn original(o: H, slot: usize) -> usize {
    unsafe {
        let table = *(o as *const usize);
        let mut any = 0;
        for k in HOOKS.iter().take(HOOKED.load(Acquire)) {
            if k.slot == slot { if k.table == table { return k.old; } any = k.old; }
        }
        any
    }
}

// ---- Notes for the log ---------------------------------------------------------------

const NOTES: usize = 256;
#[derive(Clone, Copy)] struct Note { kind: u32, time: u64, v: [i32; 8] }
static mut NOTED: [Note; NOTES] = [Note { kind: 0, time: 0, v: [0; 8] }; NOTES];
static TAKEN: AtomicUsize = AtomicUsize::new(0);
static mut PRINTED: usize = 0;

unsafe fn note(kind: u32, v: [i32; 8]) {
    unsafe {
        if TAKEN.load(Relaxed) >= NOTES { return; }
        let i = TAKEN.fetch_add(1, AcqRel);
        if i >= NOTES { return; }
        NOTED[i].time = GetTickCount64() - START;
        NOTED[i].v = v;
        core::sync::atomic::fence(Release);
        write_volatile(addr_of_mut!(NOTED[i].kind), kind);
    }
}
unsafe fn size(w: i32, h: i32) { unsafe { int(w as i64); put(b" x "); int(h as i64); } }
/// Worker thread only.
unsafe fn flush() {
    unsafe {
        while PRINTED < NOTES && read_volatile(addr_of!(NOTED[PRINTED].kind)) != 0 {
            let Note { kind, time, v } = NOTED[PRINTED];
            PRINTED += 1;
            USED = 0; num(time); put(b" ms  ");
            match kind {
                1 => {
                    put(b"Resolution list for format "); int(v[0] as i64); put(b": Windows reports "); int(v[1] as i64);
                    put(b" modes, the game gets "); int(v[2] as i64); put(b" in "); int(v[3] as i64); put(b" sizes. Desktop "); size(v[4], v[5]);
                    put(match v[6] { 0 => b" is in Windows' list at place ", 1 => b" was missing and is added, place ", _ => b" is missing. Place " }); int(v[7] as i64);
                }
                2 => {
                    put(b"Picture buffer created "); size(v[0], v[1]); put(b", format "); int(v[2] as i64); put(b", windowed "); int(v[3] as i64);
                    put(b", rate "); int(v[4] as i64); put(b"/"); int(v[5] as i64); put(b", scaling "); int(v[6] as i64); put(b", result 0x"); hex(v[7] as u32 as u64, 8);
                }
                3 => { put(b"Picture buffer resized to "); size(v[0], v[1]); put(b", result 0x"); hex(v[2] as u32 as u64, 8); }
                4 => { put(b"Display mode asked for "); size(v[0], v[1]); put(b" at "); int(v[2] as i64); put(b"/"); int(v[3] as i64); put(b", result 0x"); hex(v[4] as u32 as u64, 8); }
                5 => { put(b"Exclusive fullscreen "); put(if v[0] != 0 { b"on" } else { b"off" }); put(b", result 0x"); hex(v[1] as u32 as u64, 8); }
                6 => {
                    put(b"MEASURED PICTURE "); size(v[0] - v[2] - v[3], v[1] - v[4] - v[5]); put(b" in a frame of "); size(v[0], v[1]);
                    put(b". Black at the left "); int(v[2] as i64); put(b", right "); int(v[3] as i64); put(b", top "); int(v[4] as i64); put(b", bottom "); int(v[5] as i64);
                }
                7 => { put(b"Saved frame "); int(v[0] as i64); if v[1] != 0 { put(b" (F10)"); } }
                8 => { put(b"Frames cannot be measured. Format "); int(v[0] as i64); put(b", samples "); int(v[1] as i64); }
                9 => { put(b"Graphics objects ready: picture "); int(v[0] as i64); put(b", outputs "); int(v[1] as i64); }
                _ => {}
            }
            end();
        }
    }
}

// ---- Resolution list -----------------------------------------------------------------

const RAW: usize = 4096;
const EMPTY: Mode = Mode { w: 0, h: 0, num: 0, den: 0, format: 0, scan: 0, scaling: 0 };
static mut FROM: [Mode; RAW] = [EMPTY; RAW];
static mut KEPT: [Mode; RAW + 1] = [EMPTY; RAW + 1];
static LISTING: AtomicUsize = AtomicUsize::new(0);

unsafe fn sizes(n: usize) -> usize {
    unsafe {
        let mut count = 0;
        for i in 0..n { if !(0..i).any(|k| KEPT[k].w == KEPT[i].w && KEPT[k].h == KEPT[i].h) { count += 1; } }
        count
    }
}
/// The desktop's current mode on this output: width, height, whole refresh rate.
unsafe fn desktop(o: H) -> (u32, u32, u32) {
    unsafe {
        let mut d: OutputDesc = core::mem::zeroed();
        if com!(o, 7, &mut d => *mut OutputDesc) < 0 { return (0, 0, 0); }
        let mut m = [0u32; 56]; // DEVMODEW, 220 bytes. The size field is at 68, the picture size at 172, the rate at 184.
        m[17] = 220;
        if EnumDisplaySettingsW(d.name.as_ptr(), u32::MAX, m.as_mut_ptr()) == 0 { return (0, 0, 0); }
        (m[43], m[44], m[46])
    }
}
/// Fills KEPT and returns how many, or 0 to leave everything to Windows.
unsafe fn shorten(n: usize, format: u32, now: (u32, u32, u32)) -> usize {
    unsafe {
        let mut kept = 0;
        for i in 0..n {
            let m = FROM[i];
            let twin = (0..kept).any(|k| { let o = KEPT[k]; o.w == m.w && o.h == m.h && o.num as u64 * m.den as u64 == m.num as u64 * o.den as u64 });
            if !twin { KEPT[kept] = m; kept += 1; }
        }
        if now.0 > 0 && !(0..kept).any(|k| KEPT[k].w == now.0 && KEPT[k].h == now.1) {
            let mut at = 0;
            while at < kept && (KEPT[at].w, KEPT[at].h) < (now.0, now.1) { at += 1; }
            let mut k = kept;
            while k > at { KEPT[k] = KEPT[k - 1]; k -= 1; }
            KEPT[at] = Mode { w: now.0, h: now.1, num: if now.2 > 1 { now.2 } else { 60 }, den: 1, format, scan: 1, scaling: 0 };
            kept += 1;
        }
        while kept > 0 && (sizes(kept) > MOST_SIZES || kept > MOST_MODES) {
            let mut small = (0, 0);
            for k in 0..kept {
                let m = KEPT[k];
                if (m.w, m.h) != (now.0, now.1) && (small.0 == 0 || (m.w as u64 * m.h as u64) < small.0 as u64 * small.1 as u64) { small = (m.w, m.h); }
            }
            if small.0 == 0 { break; }
            let mut to = 0;
            for k in 0..kept { if (KEPT[k].w, KEPT[k].h) != small { KEPT[to] = KEPT[k]; to += 1; } }
            kept = to;
        }
        kept
    }
}
unsafe extern "system" fn mode_list(o: H, format: u32, flags: u32, count: *mut u32, list: *mut Mode) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(H, u32, u32, *mut u32, *mut Mode) -> i32 = core::mem::transmute(original(o, 8));
        if count.is_null() { return real(o, format, flags, count, list); }
        let now = desktop(o);
        lock(&LISTING);
        let mut n = RAW as u32;
        let read = real(o, format, flags, &mut n, addr_of_mut!(FROM) as *mut Mode);
        let n = if read < 0 { 0 } else { n as usize };
        let place = (0..n).position(|i| FROM[i].w == now.0 && FROM[i].h == now.1).map_or(-1, |i| i as i32 + 1);
        let kept = if n > 0 && !check_only() { shorten(n, format, now) } else { 0 };
        let result = if kept == 0 { unlock(&LISTING); real(o, format, flags, count, list) }
        else {
            let r = if list.is_null() { *count = kept as u32; 0 }
            else if (*count as usize) < kept { MORE_DATA }
            else { for k in 0..kept { *list.add(k) = KEPT[k]; } *count = kept as u32; 0 };
            r
        };
        let distinct = if kept > 0 { sizes(kept) } else { 0 };
        if kept > 0 { unlock(&LISTING); }
        // Only the calls that fetch the list, not the ones that ask for its length.
        if !list.is_null() {
            let given = if kept > 0 { kept as i32 } else { n as i32 };
            let state = if place > 0 { 0 } else if kept > 0 { 1 } else { 2 };
            note(1, [format as i32, n as i32, given, distinct as i32, now.0 as i32, now.1 as i32, state, place]);
        }
        result
    }
}

// ---- Picture buffer ------------------------------------------------------------------

unsafe extern "system" fn create_chain(o: H, device: H, desc: *mut u32, out: *mut H) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(H, H, *mut u32, *mut H) -> i32 = core::mem::transmute(original(o, 10));
        let r = real(o, device, desc, out);
        if !desc.is_null() {
            let d = |i: usize| *desc.add(i) as i32;
            note(2, [d(0), d(1), d(4), d(14), d(2), d(3), d(6), r]);
        }
        if r >= 0 && !out.is_null() && !(*out).is_null() {
            let c = *out;
            hook(c, 8, present as *const () as usize);
            hook(c, 10, fullscreen as *const () as usize);
            hook(c, 13, resize as *const () as usize);
            hook(c, 14, target as *const () as usize);
        }
        r
    }
}
unsafe extern "system" fn fullscreen(o: H, on: i32, output: H) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(H, i32, H) -> i32 = core::mem::transmute(original(o, 10));
        let r = real(o, on, output);
        note(5, [on, r, 0, 0, 0, 0, 0, 0]);
        r
    }
}
unsafe extern "system" fn resize(o: H, count: u32, w: u32, h: u32, format: u32, flags: u32) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(H, u32, u32, u32, u32, u32) -> i32 = core::mem::transmute(original(o, 13));
        let r = real(o, count, w, h, format, flags);
        note(3, [w as i32, h as i32, r, 0, 0, 0, 0, 0]);
        r
    }
}
unsafe extern "system" fn target(o: H, mode: *const Mode) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(H, *const Mode) -> i32 = core::mem::transmute(original(o, 14));
        let r = real(o, mode);
        if !mode.is_null() { let m = *mode; note(4, [m.w as i32, m.h as i32, m.num as i32, m.den as i32, r, 0, 0, 0]); }
        r
    }
}
unsafe extern "system" fn present(o: H, sync: u32, flags: u32) -> i32 {
    unsafe {
        if flags & 1 == 0 && MEASURING.swap(1, Acquire) == 0 { measure(o); unlock(&MEASURING); }
        let real: unsafe extern "system" fn(H, u32, u32) -> i32 = core::mem::transmute(original(o, 8));
        real(o, sync, flags)
    }
}

// ---- Measuring. Everything below runs under MEASURING. --------------------------------

static MEASURING: AtomicUsize = AtomicUsize::new(0);
struct Eye { copy: H, w: u32, h: u32, format: u32, waiting: bool, frames: u32, next: u64, picture: u64, saved: i32, auto: i32, key: bool, asked: bool,
    seen: [i32; 4], looks: i32, told: [i32; 6], tells: i32, refused: bool }
static mut EYE: Eye = Eye { copy: null_mut(), w: 0, h: 0, format: 0, waiting: false, frames: 0, next: 0, picture: 25_000, saved: 0, auto: 0, key: false, asked: false,
    seen: [i32::MAX; 4], looks: 0, told: [-9; 6], tells: 0, refused: false };
const LOOKS: i32 = 8; // one line in the log covers this many looks, so a dark moment does not count as bars

unsafe fn measure(chain: H) {
    unsafe {
        let e = &mut *addr_of_mut!(EYE);
        let now = GetTickCount64() - START;
        if pressed(0x79, &mut e.key) { e.asked = true; } // F10
        if e.waiting {
            e.frames += 1;
            if e.frames >= 3 { look(e, now); }
        } else if now >= e.next && (now < 1_800_000 || e.asked) {
            e.next = now + 2000;
            copy(e, chain);
        }
    }
}
unsafe fn copy(e: &mut Eye, chain: H) {
    unsafe {
        let mut texture: H = null_mut();
        if com!(chain, 9, 0 => u32, TEXTURE.as_ptr() => *const u32, &mut texture => *mut H) < 0 || texture.is_null() { return; }
        let mut d: TextureDesc = core::mem::zeroed();
        com!(texture, 10, &mut d => *mut TextureDesc);
        let (mut device, mut context): (H, H) = (null_mut(), null_mut());
        com!(texture, 3, &mut device => *mut H);
        if d.samples != 1 || kind(d.format) == 0 {
            if !e.refused { e.refused = true; note(8, [d.format as i32, d.samples as i32, 0, 0, 0, 0, 0, 0]); }
        } else if d.w >= 320 && d.h >= 200 && !device.is_null() {
            let mut owner: H = null_mut();
            if !e.copy.is_null() { com!(e.copy, 3, &mut owner => *mut H); }
            if e.copy.is_null() || owner != device || (e.w, e.h, e.format) != (d.w, d.h, d.format) {
                release(e.copy);
                e.copy = null_mut();
                (e.w, e.h, e.format) = (d.w, d.h, d.format);
                e.seen = [i32::MAX; 4]; e.looks = 0;
                let s = TextureDesc { w: d.w, h: d.h, mips: 1, layers: 1, format: d.format, samples: 1, quality: 0, usage: 3, bind: 0, cpu: 0x20000, misc: 0 };
                com!(device, 5, &s => *const TextureDesc, null() => *const c_void, addr_of_mut!(e.copy) => *mut H);
            }
            release(owner);
            if !e.copy.is_null() {
                com!(device, 40, &mut context => *mut H);
                if !context.is_null() {
                    com!(context, 46, e.copy => H, 0 => u32, 0 => u32, 0 => u32, 0 => u32, texture => H, 0 => u32, null() => *const c_void);
                    e.waiting = true; e.frames = 0;
                }
            }
        }
        release(context); release(device); release(texture);
    }
}
/// 1 RGBA, 2 BGRA, 3 ten bits, 4 half floats, 0 unknown.
fn kind(format: u32) -> u32 { match format { 27..=29 => 1, 87 | 88 | 90..=93 => 2, 23 | 24 => 3, 9 | 10 => 4, _ => 0 } }
unsafe fn pixel(m: &Mapped, k: u32, x: u32, y: u32) -> [u32; 3] {
    unsafe {
        let row = m.data.add(m.row as usize * y as usize);
        if k == 4 {
            let p = row.add(x as usize * 8) as *const u16;
            let half = |i: usize| { // rough is enough for a small picture
                let v = *p.add(i) as u32;
                if v & 0x8000 != 0 { 0 } else if v >= 0x3C00 { 255 } else { (f32::from_bits((v << 13) + 0x3800_0000) * 255.0) as u32 }
            };
            return [half(0), half(1), half(2)];
        }
        let v = *(row.add(x as usize * 4) as *const u32);
        match k {
            1 => [v & 255, v >> 8 & 255, v >> 16 & 255],
            2 => [v >> 16 & 255, v >> 8 & 255, v & 255],
            _ => [v >> 2 & 255, v >> 12 & 255, v >> 22 & 255],
        }
    }
}
unsafe fn look(e: &mut Eye, now: u64) {
    unsafe {
        let (mut device, mut context): (H, H) = (null_mut(), null_mut());
        com!(e.copy, 3, &mut device => *mut H);
        com!(device, 40, &mut context => *mut H);
        let mut m = Mapped { data: null(), row: 0, depth: 0 };
        // 0x100000: do not wait. The next frame tries again.
        let r = com!(context, 14, e.copy => H, 0 => u32, 1 => u32, 0x10_0000 => u32, &mut m => *mut Mapped);
        if r >= 0 && !m.data.is_null() {
            let (w, h, k) = (e.w, e.h, kind(e.format));
            let lit = |x: u32, y: u32| { let p = pixel(&m, k, x, y); p[0] > 3 || p[1] > 3 || p[2] > 3 };
            let (down, across) = ((h / 90).max(1), (w / 160).max(1));
            let column = |x: u32| (0..h).step_by(down as usize).any(|y| lit(x, y));
            let line = |y: u32| (0..w).step_by(across as usize).any(|x| lit(x, y));
            if let Some(left) = (0..w).position(column) {
                let right = (0..w).rev().position(column).unwrap_or(0);
                let top = (0..h).position(line).unwrap_or(0);
                let bottom = (0..h).rev().position(line).unwrap_or(0);
                for (s, v) in e.seen.iter_mut().zip([left, right, top, bottom]) { *s = (*s).min(v as i32); }
                e.looks += 1;
                if e.asked || (now >= e.picture && e.auto < 10) {
                    let by_key = e.asked;
                    if !by_key { e.auto += 1; e.picture = now + 40_000; }
                    e.asked = false;
                    if e.saved < 40 && save(&m, k, w, h, e.saved + 1) { e.saved += 1; note(7, [e.saved, by_key as i32, 0, 0, 0, 0, 0, 0]); }
                }
            }
            com!(context, 15, e.copy => H, 0 => u32);
            e.waiting = false;
            if e.looks >= LOOKS {
                let s = e.seen;
                let all = [w as i32, h as i32, s[0], s[1], s[2], s[3]];
                if e.tells < 60 && all.iter().zip(e.told.iter()).any(|(a, b)| (a - b).abs() > 2) {
                    e.told = all; e.tells += 1;
                    note(6, [all[0], all[1], all[2], all[3], all[4], all[5], 0, 0]);
                }
                e.seen = [i32::MAX; 4]; e.looks = 0;
            }
        } else if r as u32 != 0x887A_000A { e.waiting = false; } // anything but "still drawing"
        release(context); release(device);
    }
}
static mut ROW: [u8; 8192] = [0; 8192];
/// A small BMP, about 1280 wide, beside the game.
unsafe fn save(m: &Mapped, k: u32, w: u32, h: u32, number: i32) -> bool {
    unsafe {
        let step = (w / 1280).max(1);
        let (ow, oh) = (w / step, h / step);
        let line = (ow * 3 + 3) & !3;
        if line as usize > 8192 { return false; }
        let mut path = [0u16; 600];
        let cut = own_folder(&mut path);
        if cut == 0 { return false; }
        for (i, c) in b"COD-Ultrawide-MW2CR-frame-00.bmp\0".iter().enumerate() { path[cut + i] = *c as u16; }
        path[cut + 26] += (number / 10) as u16; path[cut + 27] += (number % 10) as u16;
        let f = CreateFileW(path.as_ptr(), 0x4000_0000, 1, null(), 2, 0x80, null_mut());
        if f as isize == -1 { return false; }
        let mut head = [0u8; 54];
        let mut word = |at: usize, v: u32| for i in 0..4 { head[at + i] = (v >> (i * 8)) as u8; };
        word(2, 54 + line * oh); word(10, 54); word(14, 40); word(18, ow); word(22, oh); word(26, 1 | 24 << 16); word(34, line * oh);
        head[0] = b'B'; head[1] = b'M';
        let mut n = 0;
        let mut ok = WriteFile(f, head.as_ptr(), 54, &mut n, null_mut()) != 0;
        let row = &mut *addr_of_mut!(ROW);
        for y in (0..oh).rev() {
            for x in 0..ow {
                let mut sum = [2u32; 3]; // four points of each block
                for (dx, dy) in [(0, 0), (step / 2, 0), (0, step / 2), (step / 2, step / 2)] {
                    let p = pixel(m, k, x * step + dx, y * step + dy);
                    for c in 0..3 { sum[c] += p[c]; }
                }
                for c in 0..3 { row[x as usize * 3 + c] = (sum[2 - c] / 4) as u8; }
            }
            ok &= WriteFile(f, row.as_ptr(), line, &mut n, null_mut()) != 0;
        }
        CloseHandle(f);
        ok
    }
}

/// Runs first, so that the game's first look at the display already gets the short list.
unsafe fn graphics() {
    unsafe {
        let mut name = [0u16; 10];
        for (i, c) in b"dxgi.dll".iter().enumerate() { name[i] = *c as u16; }
        let module = GetModuleHandleW(name.as_ptr());
        let make = if module.is_null() { null() } else { GetProcAddress(module, b"CreateDXGIFactory\0".as_ptr()) };
        let (mut factory, mut outputs, mut chain): (H, i32, i32) = (null_mut(), 0, 0);
        if !make.is_null() {
            let make: unsafe extern "system" fn(*const u32, *mut H) -> i32 = core::mem::transmute(make);
            if make(FACTORY.as_ptr(), &mut factory) >= 0 && !factory.is_null() {
                chain = hook(factory, 10, create_chain as *const () as usize) as i32;
                for i in 0..8u32 {
                    let (mut adapter, mut output): (H, H) = (null_mut(), null_mut());
                    if com!(factory, 7, i => u32, &mut adapter => *mut H) < 0 || adapter.is_null() { break; }
                    for k in 0..8u32 {
                        output = null_mut();
                        if com!(adapter, 7, k => u32, &mut output => *mut H) < 0 || output.is_null() { break; }
                        outputs += hook(output, 8, mode_list as *const () as usize) as i32;
                        release(output);
                    }
                    let _ = output;
                    release(adapter);
                }
                release(factory);
            }
        }
        note(9, [chain, outputs, 0, 0, 0, 0, 0, 0]);
    }
}
