#[derive(Clone, Copy, PartialEq)] enum Grow { Both, Across }
struct Effect { name: &'static [u8], size: u32, flags: u32, grow: Option<Grow>, once: Option<(u32, u32)> }
struct Painting { name: &'static [u8], w: u32, h: u32, bytes: u32, side: u32 }
impl Painting { const fn key(&self) -> u64 { self.bytes as u64 | (self.w as u64) << 32 | (self.h as u64) << 48 } }

#[repr(C)] struct Region { base: usize, owner: usize, first: u32, part: u16, size: usize, state: u32, protect: u32, kind: u32 }
#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" {
    fn VirtualQuery(a: usize, r: *mut Region, n: usize) -> usize;
    fn WriteProcessMemory(p: H, a: *mut c_void, b: *const c_void, n: usize, w: *mut usize) -> i32;
    fn K32EnumProcessModules(p: H, m: *mut usize, n: u32, need: *mut u32) -> i32;
    fn GetCurrentThread() -> H;
    fn SetThreadPriority(t: H, p: i32) -> i32;
    fn K32QueryWorkingSetEx(p: H, v: *mut [usize; 2], n: u32) -> i32;
}

const BLOCK: usize = 0x4_0000;
static mut PAGE: [u64; BLOCK / 8] = [0; BLOCK / 8];
static mut OWN: usize = 0;

unsafe fn poke(to: usize, from: *const u8, count: usize) -> bool {
    unsafe { let mut n = 0; WriteProcessMemory(GetCurrentProcess(), to as H, from as H, count, &mut n) != 0 && n == count }
}
unsafe fn word(at: usize) -> usize {
    unsafe { let mut v = 0usize; if peek(at, &mut v as *mut usize as *mut u8, 8) { v } else { 0 } }
}
unsafe fn untouched(from: usize, count: usize) -> bool {
    unsafe {
        let mut pages = [[0usize; 2]; 66];
        let first = from & !4095;
        let n = (from + count - first).div_ceil(4096);
        if n == 0 || n > pages.len() { return false; }
        for i in 0..n { pages[i][0] = first + i * 4096; }
        K32QueryWorkingSetEx(GetCurrentProcess(), pages.as_mut_ptr(), (n * 16) as u32) != 0 && pages[..n].iter().all(|p| p[1] & 1 == 0)
    }
}
unsafe fn sweep(from: usize, to: usize, game_only: bool, mut f: impl FnMut(usize, u64)) -> usize {
    unsafe {
        let (mut at, mut total) = (from, 0);
        let mut r: Region = core::mem::zeroed();
        while at < to && VirtualQuery(at, &mut r, size_of::<Region>()) != 0 {
            let next = r.base + r.size;
            let image = r.kind == 0x100_0000;
            let writable = r.protect == 4 || (image && (r.protect == 8 || r.protect == 0x40));
            if r.state == 0x1000 && writable && r.owner != OWN && (!game_only || r.owner == BASE) {
                let mut p = if at > r.base { at & !7 } else { r.base };
                let stop = next.min(to);
                while p < stop {
                    let n = (stop - p).min(BLOCK) & !7;
                    if n == 0 { break; }
                    if !untouched(p, n) && peek(p, addr_of_mut!(PAGE) as *mut u8, n) {
                        let words = addr_of!(PAGE) as *const u64;
                        for i in 0..n / 8 { f(p + i * 8, *words.add(i)); }
                        total += n;
                    }
                    p += n;
                }
            }
            if next <= at { break; }
            at = next;
        }
        total
    }
}
unsafe fn is_text(at: usize, want: &[u8]) -> bool {
    unsafe {
        let mut have = [0u8; 80];
        if want.len() >= 80 || !peek(at, have.as_mut_ptr(), want.len() + 1) { return false; }
        have[want.len()] == 0 && have[..want.len()] == *want
    }
}
impl Line { unsafe fn decimal(&mut self, v: f32) {
    if v < 0.0 { self.put(b"-"); }
    let n = ((if v < 0.0 { -v } else { v }) * 100.0 + 0.5) as u64;
    self.num(n / 100); self.put(b"."); self.put(&[b'0' + (n / 10 % 10) as u8, b'0' + (n % 10) as u8]);
} }

unsafe fn wider() -> f32 { unsafe { read_volatile(addr_of!(CONFIG.ratio)) / (16.0 / 9.0) } }

static mut CHANGED: [(usize, u64); 64] = [(0, 0); 64];

unsafe fn sizes(at: usize, count: usize, out: &mut [[f32; 4]; 64]) -> Option<u64> {
    unsafe {
        let mut sum = 0xCBF2_9CE4_8422_2325u64;
        for i in 0..count {
            let first = at + i * SAMPLE + SAMPLE_SIZE;
            let ok = peek(first, out[i].as_mut_ptr() as *mut u8, 8) && peek(first + SAMPLE / 2, out[i].as_mut_ptr().add(2) as *mut u8, 8);
            if !ok { return None; }
            for v in out[i] {
                if !(v > -1000.0 && v < 1000.0) { return None; }
                sum = (sum ^ v.to_bits() as u64).wrapping_mul(0x100_0000_01B3);
            }
        }
        Some(sum)
    }
}

unsafe fn end_loop(e: &Effect, i: usize, part: usize, samples: usize, count: usize, old: u32, new: u32) {
    unsafe {
        let (mut timing, mut life) = ([0u32; 2], [0u32; 2]);
        if !peek(part + 8, timing.as_mut_ptr() as *mut u8, 8) || !peek(part + 52, life.as_mut_ptr() as *mut u8, 8) || timing != [old, 0x7FFF_FFFF] || life != [old, 0] { return; }
        let last = samples + (count - 1) * SAMPLE;
        let (once, zero) = (1u32, 0u32);
        let good = poke(last + 12, &zero as *const u32 as *const u8, 4) && poke(last + SAMPLE / 2 + 12, &zero as *const u32 as *const u8, 4)
            && poke(part + 52, &new as *const u32 as *const u8, 4) && poke(part + 12, &once as *const u32 as *const u8, 4);
        let mut l = Line::new(); l.put(e.name); l.put(b", part "); l.num(i as u64);
        if good { l.put(b": repeated without end, now fades out after "); l.num(new as u64); l.put(b" ms."); } else { l.put(b": still repeats."); }
        l.write();
    }
}

unsafe fn change_effect(at: usize, e: &Effect) -> bool {
    unsafe {
        let mut head = [0u32; 16];
        if !peek(at, head.as_mut_ptr() as *mut u8, 64) || !is_text(word(at), e.name) { return false; }
        let parts = head[5].wrapping_add(head[6]).wrapping_add(head[7]) as usize;
        let list = word(at + 56);
        let Some(grow) = e.grow else { return true };
        if parts == 0 || parts > 32 || list == 0 { return false; }
        for i in 0..parts {
            let part = list + i * PART;
            let (mut flags, mut place, mut kind) = (0u32, [0f32; 6], [0u8; 5]);
            if !(peek(part, &mut flags as *mut u32 as *mut u8, 4) && peek(part + 60, place.as_mut_ptr() as *mut u8, 24) && peek(part + 180, kind.as_mut_ptr(), 5)) { return false; }
            let still = |v: f32| v > -0.01 && v < 0.01;
            if flags & 0x1000_0000 == 0 || kind[0] > 2 || !still(place[1]) || !still(place[2]) || !still(place[3]) || !still(place[5]) { continue; }
            let (samples, count) = (word(part + 200), kind[4] as usize + 1);
            if samples == 0 || count > 64 { continue; }
            if let Some((old, new)) = e.once { end_loop(e, i, part, samples, count, old, new); }
            let mut now = [[0f32; 4]; 64];
            let Some(sum) = sizes(samples, count, &mut now) else { continue };
            let mut free = None;
            let mut done = false;
            for s in 0..64 {
                let c = CHANGED[s];
                if c.0 == samples { free = Some(s); done = c.1 == sum; break; }
                if c.0 == 0 && free.is_none() { free = Some(s); }
            }
            let Some(slot) = free else { return true };
            if done { continue; }
            let (across, down) = (wider() * near_scale(), if grow == Grow::Both { wider() } else { 1.0 } * near_scale());
            let mut l = Line::new(); l.put(e.name); l.put(b", part "); l.num(i as u64); l.put(b": ");
            l.decimal(now[0][0]); l.put(b" x "); l.decimal(now[0][1]);
            let mut good = true;
            for (s, v) in now.iter().enumerate().take(count) {
                let new = [v[0] * across, v[1] * down, v[2] * across, v[3] * down];
                let first = samples + s * SAMPLE + SAMPLE_SIZE;
                good &= poke(first, new.as_ptr() as *const u8, 8) && poke(first + SAMPLE / 2, new.as_ptr().add(2) as *const u8, 8);
            }
            let after = sizes(samples, count, &mut now);
            CHANGED[slot] = (samples, after.unwrap_or(0));
            l.put(b", now "); l.decimal(now[0][0]); l.put(b" x "); l.decimal(now[0][1]);
            if !good { l.put(b", not all written"); }
            l.write();
        }
        true
    }
}

type Com = *mut *const usize;
unsafe fn method(o: Com, n: usize) -> usize { unsafe { *(*o).add(n) } }
unsafe fn release(o: Com) -> u32 { unsafe { if o.is_null() { return 0; } let f: unsafe extern "system" fn(Com) -> u32 = core::mem::transmute(method(o, 2)); f(o) } }
unsafe fn ask(o: Com, id: &[u32; 4]) -> Com {
    unsafe {
        let mut out: Com = null_mut();
        let f: unsafe extern "system" fn(Com, *const u32, *mut Com) -> i32 = core::mem::transmute(method(o, 0));
        if f(o, id.as_ptr(), &mut out) < 0 { null_mut() } else { out }
    }
}
const SWAP_CHAIN: [u32; 4] = [0x310D_36A0, 0x4C0A_D2E7, 0x9D6A_04AA, 0x6A88_B823];

static mut WANTED: [usize; 8] = [0; 8];
static WAITING: AtomicUsize = AtomicUsize::new(0);
static mut MADE: [(usize, usize); 8] = [(0, 0); 8];
static mut MADE_NEXT: usize = 0;
static mut OLD: [(usize, u32); 32] = [(0, 0); 32];
static OLD_LEFT: AtomicUsize = AtomicUsize::new(0);

unsafe fn remember(at: usize, view: usize) {
    unsafe {
        let made = &mut *addr_of_mut!(MADE);
        let slot = made.iter().position(|m| m.0 == at).or_else(|| made.iter().position(|m| m.0 == 0 || word(m.0 + 8) != m.1));
        let slot = slot.unwrap_or_else(|| { MADE_NEXT = (MADE_NEXT + 1) & 7; MADE_NEXT });
        made[slot] = (at, view);
    }
}
fn width_for(p: &Painting, wider: f32) -> u32 { if p.side == 0 { (p.w as f32 * wider) as u32 & !1 } else { p.w + ((p.w as f32 * (wider - 1.0) / 8.0 + 0.5) as u32) * 8 } }
const ALREADY: i32 = i32::MIN;

unsafe fn widen_picture(at: usize, p: &Painting) -> i32 {
    unsafe {
        let view = word(at + 8) as Com;
        if view.is_null() || !in_graphics(word(view as usize)) { return -1; }
        let (mut picture, mut device, mut context, mut wide, mut wide_view): (Com, Com, Com, Com, Com) = (null_mut(), null_mut(), null_mut(), null_mut(), null_mut());
        let get: unsafe extern "system" fn(Com, *mut Com) = core::mem::transmute(method(view, 7));
        get(view, &mut picture);
        let get: unsafe extern "system" fn(Com, *mut Com) = core::mem::transmute(method(view, 3));
        get(view, &mut device);
        if picture.is_null() || device.is_null() { release(picture); release(device); return -2; }
        let (mut kind, mut shape, mut seen) = (0u32, [0u32; 11], [0u32; 6]);
        let what: unsafe extern "system" fn(Com, *mut u32) = core::mem::transmute(method(picture, 7));
        what(picture, &mut kind);
        let mut result = -3;
        if kind == 3 {
            let get: unsafe extern "system" fn(Com, *mut u32) = core::mem::transmute(method(picture, 10));
            get(picture, shape.as_mut_ptr());
            let get: unsafe extern "system" fn(Com, *mut u32) = core::mem::transmute(method(view, 8));
            get(view, seen.as_mut_ptr());
            let (w, h) = (shape[0], shape[1]);
            let new = width_for(p, wider());
            let fits = if p.side == 0 { matches!(shape[4], 27 | 28 | 29 | 87) } else { matches!(shape[4], 70..=72 | 76..=78) };
            if w == new && w != p.w && h == p.h { result = ALREADY; }
            if w == p.w && h == p.h && fits && new > w && new <= 8192 {
                shape[0] = new; shape[2] = 1; shape[3] = 1; shape[7] = 0; shape[8] = 8; shape[9] = 0; shape[10] = 0;
                let make: unsafe extern "system" fn(Com, *const u32, *const c_void, *mut Com) -> i32 = core::mem::transmute(method(device, 5));
                result = make(device, shape.as_ptr(), null(), &mut wide);
                if result >= 0 {
                    seen[2] = 0; seen[3] = 1;
                    let make: unsafe extern "system" fn(Com, Com, *const u32, *mut Com) -> i32 = core::mem::transmute(method(device, 7));
                    result = make(device, wide, seen.as_ptr(), &mut wide_view);
                }
                if result >= 0 {
                    let get: unsafe extern "system" fn(Com, *mut Com) = core::mem::transmute(method(device, 40));
                    get(device, &mut context);
                    let copy: unsafe extern "system" fn(Com, Com, u32, u32, u32, u32, Com, u32, *const u32) = core::mem::transmute(method(context, 46));
                    let extra = new - w;
                    if p.side == 0 {
                        copy(context, wide, 0, extra, 0, 0, picture, 0, [0, 0, 0, w, h, 1].as_ptr());
                        for x in 0..extra { let from = (x / 5).min(w - 1); copy(context, wide, 0, extra - 1 - x, 0, 0, picture, 0, [from, 0, 0, from + 1, h, 1].as_ptr()); }
                    } else {
                        let (half, mut done) = (extra / 2, 0);
                        copy(context, wide, 0, half, 0, 0, picture, 0, [0, 0, 0, w, h, 1].as_ptr());
                        while done < half {
                            let n = p.side.min(half - done);
                            copy(context, wide, 0, half - done - n, 0, 0, picture, 0, [p.side - n, 0, 0, p.side, h, 1].as_ptr());
                            copy(context, wide, 0, half + w + done, 0, 0, picture, 0, [w - p.side, 0, 0, w - p.side + n, h, 1].as_ptr());
                            done += n;
                        }
                    }
                    let ours = wide_view as usize;
                    let second = word(at + 16) == view as usize;
                    add_ref(view);
                    let held = release(view);
                    if poke(at + 8, &ours as *const usize as *const u8, 8) {
                        if second {
                            if held != 1 { add_ref(wide_view); }
                            poke(at + 16, &ours as *const usize as *const u8, 8);
                        }
                        for _ in 0..if second && held == 2 { 2 } else { 1 } {
                            for o in addr_of_mut!(OLD).as_mut().unwrap() { if o.0 == 0 { *o = (view as usize, 30); OLD_LEFT.fetch_add(1, Relaxed); break; } }
                        }
                        wide_view = null_mut();
                        result = (held.min(999) * 2 + second as u32) as i32;
                    } else { result = -4; }
                }
            }
        }
        release(wide_view); release(wide); release(context); release(device); release(picture);
        result
    }
}
unsafe fn add_ref(o: Com) { unsafe { let f: unsafe extern "system" fn(Com) -> u32 = core::mem::transmute(method(o, 1)); f(o); } }

unsafe fn on_frame() {
    unsafe {
        if OLD_LEFT.load(Relaxed) != 0 {
            for o in addr_of_mut!(OLD).as_mut().unwrap() { if o.0 != 0 { o.1 -= 1; if o.1 == 0 { release(o.0 as Com); o.0 = 0; OLD_LEFT.fetch_sub(1, Relaxed); } } }
        }
        if WAITING.load(Acquire) == 0 { return; }
        for i in 0..8 {
            let at = read_volatile(addr_of!(WANTED[i]));
            if at == 0 { continue; }
            if let Some(p) = painting(at) {
                let r = widen_picture(at, p);
                remember(at, word(at + 8));
                if r != ALREADY {
                    let mut l = Line::new(); l.put(b"Picture "); l.put(p.name); l.put(b" ");
                    if r >= 0 { l.put(b"made wider. The old one was held "); l.num(r as u64 / 2); l.put(if r & 1 != 0 { b" times, in both places." } else { b" times, in one place." }); }
                    else { l.put(b"unchanged, reason "); l.num(r.unsigned_abs() as u64); l.put(b"."); }
                    l.write();
                }
            }
            write_volatile(addr_of_mut!(WANTED[i]), 0);
        }
        WAITING.store(0, Release);
    }
}
unsafe fn painting(at: usize) -> Option<&'static Painting> { unsafe { let name = word(at + 96); PAINTINGS.iter().find(|p| is_text(name, p.name)) } }

unsafe fn note_picture(at: usize) -> bool {
    unsafe {
        if painting(at).is_none() { return false; }
        let view = word(at + 8);
        if view == 0 { return true; }
        for i in 0..8 { let m = MADE[i]; if m.0 == at && m.1 == view { return true; } }
        for i in 0..8 { if read_volatile(addr_of!(WANTED[i])) == at { WAITING.store(1, Release); return true; } }
        for i in 0..8 { if read_volatile(addr_of!(WANTED[i])) == 0 { write_volatile(addr_of_mut!(WANTED[i]), at); WAITING.store(1, Release); break; } }
        true
    }
}

const SLOTS: usize = 64;
static mut TABLE: [usize; 1 + SLOTS] = [0; 1 + SLOTS];
static mut PRESENT: usize = 0;
static mut KEPT_AT: usize = 0;
static mut SCREEN: usize = 0;
static mut SEARCHES: u32 = 0;
static mut STOCK_TABLE: usize = 0;
static mut UNWATCHED: u32 = 0;
static mut GRAPHICS: [(usize, usize); 8] = [(0, 0); 8];

unsafe fn in_graphics(at: usize) -> bool { unsafe { at != 0 && (0..8).any(|i| at >= GRAPHICS[i].0 && at < GRAPHICS[i].1) } }
static mut MODULES: [usize; 512] = [0; 512];
unsafe fn list_graphics() {
    unsafe {
        let (mut need, mut found) = (0u32, 0);
        if K32EnumProcessModules(GetCurrentProcess(), addr_of_mut!(MODULES) as *mut usize, 4096, &mut need) == 0 { return; }
        for i in 0..(need as usize / 8).min(512) {
            let m = &MODULES[i];
            let mut path = [0u16; 520];
            let n = GetModuleFileNameW(*m as H, path.as_mut_ptr(), 519) as usize;
            let ends = |name: &[u8]| n > name.len() && name.iter().enumerate().all(|(i, c)| { let h = path[n - name.len() + i]; h < 128 && (h as u8).to_ascii_lowercase() == *c });
            if (ends(b"\\dxgi.dll") || ends(b"\\d3d11.dll")) && found < 8 {
                let nt = *m + *((*m + 60) as *const u32) as usize;
                GRAPHICS[found] = (*m, *m + *((nt + 80) as *const u32) as usize); found += 1;
            }
        }
    }
}
unsafe extern "system" fn on_present(chain: Com, interval: u32, flags: u32) -> i32 {
    unsafe {
        if flags & 1 == 0 { on_shown(interval); on_frame(); }
        let real: unsafe extern "system" fn(Com, u32, u32) -> i32 = core::mem::transmute(PRESENT);
        real(chain, interval, flags)
    }
}
unsafe fn is_screen(at: usize) -> bool {
    unsafe {
        let functions = word(at);
        let mut f = [0usize; 18];
        if !in_graphics(functions) || !peek(functions, f.as_mut_ptr() as *mut u8, 144) || !f.iter().all(|x| in_graphics(*x)) { return false; }
        let chain = ask(at as Com, &SWAP_CHAIN);
        release(chain);
        chain as usize == at
    }
}
unsafe fn watch_screen() {
    unsafe {
        let now = if KEPT_AT != 0 { word(KEPT_AT) } else { 0 };
        if KEPT_AT != 0 && now == 0 { return; }
        let mut same = false;
        if KEPT_AT != 0 && now == SCREEN {
            if STOCK_TABLE == 0 || word(now) != STOCK_TABLE { UNWATCHED = 0; return; }
            UNWATCHED += 1;
            if UNWATCHED < 3 { return; }
            UNWATCHED = 0; same = true;
        }
        if SEARCHES >= 60 { return; }
        list_graphics();
        let (mut place, mut object, mut last) = (KEPT_AT, 0, 0);
        if KEPT_AT != 0 {
            SCREEN = now;
            if !same && !is_screen(now) { return; }
            object = now;
            say(b"The game made a new screen.");
        } else { sweep(BASE, BASE + IMAGE as usize, true, |p, v| {
            let v = v as usize;
            if object == 0 && v != last && v > 0x1_0000 && v < 0x7FFF_FFFF_0000 && v & 7 == 0 && !(v >= BASE && v < BASE + IMAGE as usize) {
                last = v;
                if is_screen(v) { place = p; object = v; }
            }
        }); }
        if object != 0 {
            let functions = word(object);
            let mut n = SLOTS;
            while n >= 18 && !peek(functions - 8, addr_of_mut!(TABLE) as *mut u8, (n + 1) * 8) { n -= 1; }
            if n < 18 { return; }
            STOCK_TABLE = functions;
            PRESENT = TABLE[1 + 8];
            TABLE[1 + 8] = on_present as *const () as usize;
            let ours = addr_of!(TABLE[1]) as usize;
            if poke(object, &ours as *const usize as *const u8, 8) { KEPT_AT = place; SCREEN = object; say(b"Screen found."); }
        } else { SEARCHES += 1; if SEARCHES == 60 { say(b"The screen was not found. Pictures for the whole screen are unchanged."); } }
    }
}

static LOADING: AtomicUsize = AtomicUsize::new(0);
static mut MARK: [bool; 256] = [false; 256];
static mut LISTS: [[usize; 4]; 3] = [[0; 4]; 3];
const REACH: [usize; 3] = [0x4_0000, 0x10_0000, EXTRA_REACH];

const fn mark(v: u64) -> usize { ((v ^ (v >> 13) ^ (v >> 32) ^ (v >> 45)) & 255) as usize }

unsafe fn check(p: usize, v: u64) {
    unsafe {
        let mut kind = 9; let mut at = 0;
        for e in EFFECTS { if v == e.flags as u64 | (e.size as u64) << 32 && change_effect(p - 8, e) { kind = 0; at = p; } }
        if kind == 9 && PAINTINGS.iter().any(|x| v == x.key()) && note_picture(p - 40) { kind = 1; at = p; }
        if kind == 9 && EXTRA.contains(&v) && change_extra(p - 8) { kind = 2; at = p; }
        if kind == 9 { return; }
        for s in addr_of_mut!(LISTS[kind]).as_mut().unwrap() {
            if *s == 0 { *s = at; let mut l = Line::new(); l.put(b"List "); l.num(kind as u64); l.put(b" found."); l.write(); return; }
            if at.abs_diff(*s) < REACH[kind] { return; }
        }
    }
}
unsafe fn look(from: usize, to: usize) -> usize { unsafe { sweep(from, to, false, |p, v| if MARK[mark(v)] { check(p, v); }) } }
unsafe fn look_everywhere() {
    unsafe {
        let t = GetTickCount64();
        let n = look(0x1_0000, 0x7FFF_FFFE_0000);
        let mut l = Line::new(); l.put(b"Looked through "); l.num(n as u64 >> 20); l.put(b" MB in "); l.num(GetTickCount64() - t); l.put(b" ms."); l.write();
    }
}

unsafe fn watch_scene(own: H) -> ! {
    unsafe {
        OWN = own as usize;
        SetThreadPriority(GetCurrentThread(), -1);
        for e in EFFECTS { MARK[mark(e.flags as u64 | (e.size as u64) << 32)] = true; }
        for p in PAINTINGS { MARK[mark(p.key())] = true; }
        for v in EXTRA { MARK[mark(*v)] = true; }
        const TIMES: [u64; 9] = [2, 5, 9, 14, 20, 28, 40, 60, 90];
        let (mut since, mut step, mut beat, mut menu) = (START, 0, 0u32, true);
        let mut pace = Pace { minute: 0, lines: 0, minutes: 0 };
        loop {
            Sleep(250); beat += 1; pace.tick();
            let began = LOADING.swap(0, AcqRel) as u64;
            if began != 0 { since = began; step = 0; menu = false; }
            if EARLY && LISTS[2][0] == 0 && GetTickCount64() - START < 60_000 { sweep(BASE, BASE + IMAGE as usize, true, |p, v| if MARK[mark(v)] { check(p, v); }); }
            if missing(menu) && step < TIMES.len() && GetTickCount64() - since > TIMES[step] * 1000 { SEARCHING.store(1, Relaxed); look_everywhere(); SEARCHING.store(0, Relaxed); step += 1; }
            if beat % 4 == 0 {
                SEARCHING.store(1, Relaxed);
                watch_screen();
                for k in 0..3 { for i in 0..4 { let c = LISTS[k][i]; if c != 0 { look(c - REACH[k], c + REACH[k]); } } }
                SEARCHING.store(0, Relaxed);
            }
        }
    }
}
