use core::sync::atomic::AtomicU32;

const FOV_STOCK: f32 = 65.0;
const FOV_TOP: f32 = 105.0;
const FOV_MARK: f32 = 0.002;
const FOV_TOLERANCE: f32 = 0.0005;
const FOV_STEADY: u64 = 1000;
const FOV_PICK: u64 = 60_000;
#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" { fn ReadFile(h: H, b: *mut u8, n: u32, r: *mut u32, o: *mut c_void) -> i32; }
#[link(name = "user32", kind = "raw-dylib")]
unsafe extern "system" { fn EnumDisplaySettingsW(d: *const u16, i: u32, m: *mut u16) -> i32; }

#[repr(C)] struct Setting { name: usize, flags: u32, kind: u8, modified: u8, gap: u16, current: [u32; 4], latched: [u32; 4], reset: [u32; 4], least: f32, most: f32, list: usize }
const _: () = assert!(size_of::<Setting>() == 80);
const SETTING_NAMES: [&[u8]; 6] = [b"cg_fov", b"ui_cg_fov", b"r_refreshRate", b"r_vsync", b"com_maxfps", b"in_mouse"];
const CG: usize = 0;
const UI: usize = 1;
const RATE: usize = 2;
const KINDS: usize = SETTING_NAMES.len();
static MENU_FOV: AtomicU32 = AtomicU32::new(0);

fn chosen_fov(value: f32) -> u32 { if value >= FOV_STOCK && value <= FOV_TOP { (value + 0.5) as u32 } else { 0 } }
fn fov_goal(wanted: u32) -> f32 { if wanted as f32 == FOV_STOCK { FOV_STOCK } else { wanted as f32 + FOV_MARK } }
fn fov_near(a: f32, b: f32) -> bool { a - b < FOV_TOLERANCE && b - a < FOV_TOLERANCE }
fn fov_ours(value: f32) -> bool { value > FOV_STOCK && value < FOV_TOP + 1.0 && fov_near(value, value as u32 as f32 + FOV_MARK) }
fn fov_replace(value: f32, goal: f32, steady: u64) -> bool {
    if fov_near(value, goal) { return false; }
    if value == FOV_STOCK { return true; }
    steady >= FOV_STEADY && fov_ours(value)
}

unsafe fn setting_names(found: &mut [[usize; 2]; KINDS]) {
    unsafe {
        walk(RDATA, 1, &mut |a, v, _| {
            for (i, name) in SETTING_NAMES.iter().enumerate() {
                if v != u32::from_le_bytes([name[0], name[1], name[2], name[3]]) { continue; }
                let mut before = 1u8;
                if !read(a - 1, &mut before, 1) || before != 0 || !is_text(BASE + a, name) { continue; }
                if let Some(free) = found[i].iter_mut().find(|x| **x == 0) { *free = BASE + a; }
            }
        });
    }
}

unsafe fn setting(rva: usize) -> Option<Setting> {
    unsafe {
        let mut s: Setting = core::mem::zeroed();
        if read(rva, &mut s as *mut Setting as *mut u8, size_of::<Setting>()) { Some(s) } else { None }
    }
}
unsafe fn writable(at: usize) -> bool {
    unsafe {
        let mut r: Region = core::mem::zeroed();
        VirtualQuery(at, &mut r, size_of::<Region>()) != 0 && r.state == 0x1000 && matches!(r.protect, 4 | 8 | 0x40) && r.base + r.size >= at + size_of::<Setting>()
    }
}
unsafe fn setting_users(rva: usize) -> usize {
    unsafe {
        let (mut total, want) = (0, (BASE + rva) as u64);
        walk(DATA, 8, &mut |_, low, high| if (low as u64 | (high as u64) << 32) == want { total += 1; });
        total
    }
}

unsafe fn rate_at(s: &Setting, i: u32) -> u32 {
    unsafe {
        let mut b = [0u8; 12];
        if i >= 256 || !peek(word(s.list + i as usize * 8), b.as_mut_ptr(), 12) { return 0; }
        let (mut n, mut v) = (0, 0u32);
        while n < 4 && b[n].is_ascii_digit() { v = v * 10 + (b[n] - b'0') as u32; n += 1; }
        let tail = &b[n..];
        if n == 0 || tail[0] != b'.' || !tail[1].is_ascii_digit() || !tail[2].is_ascii_digit() || tail[3..7] != *b" Hz\0" { return 0; }
        v * 100 + (tail[1] - b'0') as u32 * 10 + (tail[2] - b'0') as u32
    }
}
unsafe fn rate_count(s: &Setting) -> u32 { unsafe {
    let n = s.least.to_bits();
    if n == 0 || n > 256 || s.current[0] >= n || s.list == 0 || !(0..n).all(|i| rate_at(s, i) != 0) { 0 } else { n }
} }

unsafe fn setting_fits(kind: usize, s: &Setting) -> bool {
    unsafe {
        if s.modified > 1 { return false; }
        let now = f32::from_bits(s.current[0]);
        match kind {
            CG => s.kind == 1 && s.current[0] == s.latched[0] && s.reset[0] == FOV_STOCK.to_bits()
                && s.least >= 1.0 && s.least <= FOV_STOCK && s.most >= FOV_STOCK && s.most <= 180.0 && now >= s.least && now <= s.most,
            UI => s.kind == 1 && s.least >= 0.0 && s.least <= FOV_STOCK && s.most >= FOV_STOCK && s.most <= 1000.0 && now >= s.least && now <= s.most,
            RATE => s.kind != 1 && rate_count(s) != 0,
            _ => s.kind < 16,
        }
    }
}

unsafe fn describe(kind: usize, s: &Setting) {
    unsafe {
        let mut l = Line::new(); l.put(b"Setting "); l.put(SETTING_NAMES[kind]);
        l.put(b": type "); l.num(s.kind as u64); l.put(b", flags "); l.num(s.flags as u64);
        if kind == RATE {
            let n = rate_count(s);
            l.put(b", now "); l.num(rate_at(s, s.current[0]) as u64 / 100); l.put(b" Hz, "); l.num(n as u64); l.put(b" in the list");
        } else if s.kind == 1 {
            for (text, v) in [(&b", now "[..], f32::from_bits(s.current[0])), (b", own value ", f32::from_bits(s.reset[0])), (b", from ", s.least), (b" to ", s.most)] {
                l.put(text);
                if v > -1.0e6 && v < 1.0e6 { l.decimal(v); } else { l.put(b"?"); }
            }
        } else {
            l.put(b", now "); l.num(if s.kind == 0 { s.current[0] & 255 } else { s.current[0] } as u64);
        }
        l.write();
    }
}

unsafe fn setting_search(names: &[[usize; 2]; KINDS], found: &mut [usize; KINDS], round: u32) {
    unsafe {
        let mut places = [[0usize; 6]; KINDS];
        let mut totals = [0usize; KINDS];
        let near = found.iter().copied().find(|f| *f != 0);
        let area = match near {
            Some(f) => { let from = f.saturating_sub(0x20_0000).max(DATA.0) & !7; (from, (f + 0x20_0000).min(DATA.0 + DATA.1) - from) }
            None => DATA,
        };
        walk(area, 8, &mut |a, low, high| {
            let v = low as usize | (high as usize) << 32;
            if v < BASE + RDATA.0 || v >= BASE + RDATA.0 + RDATA.1 { return; }
            for i in 0..KINDS { if found[i] == 0 && names[i].contains(&v) { if totals[i] < 6 { places[i][totals[i]] = a; } totals[i] += 1; } }
        });
        for i in 0..KINDS {
            let (mut good, mut count) = (0, 0);
            for p in &places[i][..totals[i].min(6)] { if let Some(s) = setting(*p) { if setting_fits(i, &s) { good = *p; count += 1; } } }
            if totals[i] <= 6 && count == 1 && writable(BASE + good) && (i != CG || setting_users(good) > 0) {
                found[i] = good;
                if let Some(s) = setting(good) { describe(i, &s); }
            } else if round == 12 && totals[i] > 0 {
                let mut l = Line::new(); l.put(b"Setting "); l.put(SETTING_NAMES[i]); l.put(b": found "); l.num(totals[i] as u64); l.put(b" times, "); l.num(count); l.put(b" as expected. Left alone."); l.write();
            }
        }
    }
}

struct Fov { goal: f32, changes: u32, held: [(u32, u64); 2], menu: f32, menu_time: u64, menu_moved: bool, raised: bool }
impl Fov {
    unsafe fn log(&mut self, old: f32, why: &[u8]) {
        unsafe {
            self.changes += 1;
            if self.changes > 12 { return; }
            let mut l = Line::new(); l.put(b"Field of view "); l.decimal(old); l.put(b", now "); l.num(self.goal as u64); l.put(why);
            if self.changes == 12 { l.put(b" Later changes are not listed."); }
            l.write();
        }
    }
    unsafe fn tick(&mut self, cg: usize, ui: usize) {
        unsafe {
            let s = (BASE + cg) as *mut Setting;
            let current = &*(addr_of!((*s).current) as *const AtomicU32);
            let latched = &*(addr_of!((*s).latched) as *const AtomicU32);
            let time = GetTickCount64();
            if !self.raised {
                self.raised = true;
                if read_volatile(addr_of!((*s).most)) < FOV_TOP + 1.0 { write_volatile(addr_of_mut!((*s).most), FOV_TOP + 1.0); }
            }
            if ui != 0 {
                let m = (BASE + ui) as *mut Setting;
                if read_volatile(addr_of!((*m).most)) < FOV_TOP { write_volatile(addr_of_mut!((*m).most), FOV_TOP); }
                let cell = &*(addr_of!((*m).current) as *const AtomicU32);
                let bits = cell.load(Acquire);
                let mut value = f32::from_bits(bits);
                if fov_ours(value) {
                    let whole = value as u32 as f32;
                    let waiting = &*(addr_of!((*m).latched) as *const AtomicU32);
                    if cell.compare_exchange(bits, whole.to_bits(), AcqRel, Relaxed).is_ok() { let _ = waiting.compare_exchange(bits, whole.to_bits(), AcqRel, Relaxed); }
                    value = whole; self.menu = value; self.menu_moved = false;
                }
                let now = f32::from_bits(current.load(Acquire));
                if value != self.menu { self.menu_moved = self.menu != 0.0 && now != value; self.menu = value; self.menu_time = time; }
                if self.menu_moved && now == value && time - self.menu_time < FOV_PICK && value >= FOV_STOCK && value <= FOV_TOP && value == value as u32 as f32 {
                    self.menu_moved = false;
                    if !fov_near(fov_goal(value as u32), self.goal) {
                        let old = self.goal;
                        self.goal = fov_goal(value as u32);
                        self.log(old, b", chosen in the menu.");
                        keep_fov(value as u32);
                    }
                }
            }
            for (i, cell) in [current, latched].iter().enumerate() {
                let old = cell.load(Acquire);
                if self.held[i].0 != old { self.held[i] = (old, time); }
                let value = f32::from_bits(old);
                if self.menu_moved && value == self.menu { continue; }
                if !fov_replace(value, self.goal, time - self.held[i].1) || cell.compare_exchange(old, self.goal.to_bits(), AcqRel, Relaxed).is_err() || i != 0 { continue; }
                self.log(value, b".");
            }
        }
    }
}

unsafe fn fov_file(path: &mut [u16; 600]) -> bool {
    unsafe {
        let n = GetModuleFileNameW(OWN_MODULE as H, path.as_mut_ptr(), 520) as usize;
        if n == 0 || n >= 520 { return false; }
        let mut cut = n;
        while cut > 0 && path[cut - 1] != b'\\' as u16 { cut -= 1; }
        for (i, c) in b"COD-Ultrawide-FOV-2014.txt\0".iter().enumerate() { path[cut + i] = *c as u16; }
        true
    }
}
unsafe fn keep_fov(number: u32) {
    unsafe {
        let mut path = [0u16; 600];
        if !fov_file(&mut path) { return; }
        let h = CreateFileW(path.as_ptr(), 0x4000_0000, 1, null(), 2, 0x80, null_mut());
        if h as isize == -1 { return; }
        let (text, mut n) = ([b'0' + (number / 100) as u8, b'0' + (number / 10 % 10) as u8, b'0' + (number % 10) as u8], 0);
        let from = if number < 100 { 1 } else { 0 };
        WriteFile(h, text.as_ptr().add(from), 3 - from as u32, &mut n, null_mut());
        CloseHandle(h);
    }
}
unsafe fn kept_fov() -> u32 {
    unsafe {
        let mut path = [0u16; 600];
        if !fov_file(&mut path) { return 0; }
        let h = CreateFileW(path.as_ptr(), 0x8000_0000, 3, null(), 3, 0x80, null_mut());
        if h as isize == -1 { return 0; }
        let (mut text, mut n) = ([0u8; 8], 0);
        let good = ReadFile(h, text.as_mut_ptr(), 8, &mut n, null_mut()) != 0;
        CloseHandle(h);
        let mut number = 0;
        for c in &text[..n as usize] { if !c.is_ascii_digit() { break; } number = number * 10 + (*c - b'0') as u32; }
        if good && n < 8 { chosen_fov(number as f32) } else { 0 }
    }
}

static SETTINGS_THREAD: AtomicUsize = AtomicUsize::new(0);
struct Rate { next: u64, low: bool, fixed: u32 }
impl Rate {
    unsafe fn tick(&mut self, rva: usize) {
        unsafe {
            let time = GetTickCount64();
            if time < self.next || self.fixed >= 2 { return; }
            self.next = time + 500;
            let Some(s) = setting(rva) else { return };
            let count = rate_count(&s);
            if count == 0 { return; }
            let now = rate_at(&s, s.current[0]);
            if !(0..count).all(|i| rate_at(&s, i) >= now) || !(0..count).any(|i| rate_at(&s, i) > now) { self.low = false; return; }
            let mut mode = [0u16; 110];
            mode[34] = 220;
            if EnumDisplaySettingsW(null(), 0xFFFF_FFFE, mode.as_mut_ptr()) == 0 { return; }
            let desktop = mode[92] as u32 * 100 + 100;
            let mut best = s.current[0];
            for i in 0..count {
                let r = rate_at(&s, i);
                if r <= desktop && r > rate_at(&s, best) { best = i; }
            }
            let low = best != s.current[0];
            let twice = low && self.low;
            self.low = low;
            if !twice { return; }
            self.low = false;
            self.fixed += 1;
            let at = (BASE + rva) as *mut Setting;
            for cell in [addr_of!((*at).current) as *const AtomicU32, addr_of!((*at).latched) as *const AtomicU32] {
                let _ = (*cell).compare_exchange(s.current[0], best, AcqRel, Relaxed);
            }
            let mut l = Line::new(); l.put(b"Refresh rate setting stood at "); l.num(now as u64 / 100); l.put(b" Hz, now "); l.num(rate_at(&s, best) as u64 / 100); l.put(b" Hz."); l.write();
        }
    }
}

unsafe extern "system" fn settings_work(_: H) -> u32 {
    unsafe {
        let mut names = [[0usize; 2]; KINDS];
        setting_names(&mut names);
        MENU_FOV.store(if names[CG][0] != 0 && names[UI][0] != 0 { 1 } else { 2 }, Release);
        for i in 0..KINDS { if names[i][0] == 0 { let mut l = Line::new(); l.put(b"Setting "); l.put(SETTING_NAMES[i]); l.put(b": this game has none."); l.write(); } }
        let kept = kept_fov();
        let wanted = if kept != 0 { kept } else { chosen_fov(read_volatile(addr_of!(CONFIG.fov))) };
        let mut fov = Fov { goal: fov_goal(if wanted == 0 { FOV_STOCK as u32 } else { wanted }), changes: 0, held: [(0, 0); 2], menu: 0.0, menu_time: 0, menu_moved: false, raised: false };
        let mut rate = Rate { next: 0, low: false, fixed: 0 };
        let (mut found, mut round, mut next) = ([0usize; KINDS], 0u32, 0u64);
        loop {
            let time = GetTickCount64();
            if round < 200 && time >= next && (0..KINDS).any(|i| found[i] == 0 && names[i][0] != 0) {
                setting_search(&names, &mut found, round);
                round += 1; next = GetTickCount64() + if round < 60 { 2000 } else { 10_000 };
            }
            for i in 0..KINDS {
                if found[i] == 0 { continue; }
                let name = word(BASE + found[i]);
                if !names[i].contains(&name) || name == 0 {
                    let mut l = Line::new(); l.put(b"Setting "); l.put(SETTING_NAMES[i]); l.put(b" is gone."); l.write();
                    found[i] = 0; names[i] = [0; 2];
                }
            }
            if found[CG] != 0 { fov.tick(found[CG], found[UI]); }
            if found[RATE] != 0 { rate.tick(found[RATE]); }
            Sleep(5);
        }
    }
}

unsafe fn watch_settings() {
    unsafe {
        let t = CreateThread(null(), 0, settings_work, null_mut(), 0, null_mut());
        SETTINGS_THREAD.store(t as usize, Release);
    }
}
