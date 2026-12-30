use core::sync::atomic::AtomicU32;

const FOV_STOCK: f32 = 65.0;
const FOV_TOP: f32 = 105.0;
const FOV_MARK: u32 = 4;
const FOV_OLD_MARK: f32 = 0.002;
const FOV_STEADY: u64 = 1000;
const FOV_STEPPING: u64 = 60_000;
const FOV_HOLDING: u64 = 500;
#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" { fn ReadFile(h: H, b: *mut u8, n: u32, r: *mut u32, o: *mut c_void) -> i32; }

#[repr(C)] struct Setting { name: usize, flags: u32, kind: u8, modified: u8, gap: u16, current: [u32; 4], latched: [u32; 4], reset: [u32; 4], least: f32, most: f32 }
const _: () = assert!(size_of::<Setting>() == 72);

fn chosen_fov(value: f32) -> u32 { if value >= FOV_STOCK && value <= FOV_TOP { (value + 0.5) as u32 } else { 0 } }
fn fov_goal(wanted: u32) -> f32 { let whole = wanted as f32; if whole == FOV_STOCK { whole } else { f32::from_bits(whole.to_bits() + FOV_MARK) } }
fn fov_near(a: f32, b: f32, gap: f32) -> bool { a - b < gap && b - a < gap }
fn fov_whole(value: f32) -> u32 { if value >= FOV_STOCK && value <= FOV_TOP && value == value as u32 as f32 { value as u32 } else { 0 } }
fn fov_ours(value: f32) -> bool {
    let whole = value as u32 as f32;
    value > FOV_STOCK && value < FOV_TOP + 1.0 && (value.to_bits() == whole.to_bits() + FOV_MARK || fov_near(value, whole + FOV_OLD_MARK, 0.0005))
}

static mut FOV_BUFFER: [u64; 0x2002] = [0; 0x2002];
static FOV_SHOWN: AtomicU32 = AtomicU32::new(0);

unsafe fn fov_walk(area: (usize, usize), step: usize, f: &mut dyn FnMut(usize, u64)) {
    unsafe {
        let (mut p, stop) = (area.0, area.0 + area.1);
        while p < stop {
            let body = (stop - p).min(0x1_0000);
            let tail = (stop - p - body).min(8);
            let buffer = addr_of_mut!(FOV_BUFFER) as *mut u8;
            memset(buffer as H, 0, 0x1_0010);
            if peek(p, buffer, body + tail) || (tail > 0 && peek(p, buffer, body)) {
                let mut i = 0;
                while i < body { f(p + i, buffer.add(i).cast::<u64>().read_unaligned()); i += step; }
            }
            p += body;
        }
    }
}
unsafe fn fov_names(text: &[u8]) -> [usize; 2] {
    unsafe {
        let (mut total, mut places) = (0, [0; 2]);
        let first = u32::from_le_bytes([text[0], text[1], text[2], text[3]]);
        fov_walk(RDATA, 1, &mut |a, v| {
            let mut before = 1u8;
            if v as u32 == first && is_text(a, text) && peek(a - 1, &mut before, 1) && before == 0 { if total < 2 { places[total] = a; } total += 1; }
        });
        if total <= 2 { places } else { [0; 2] }
    }
}
unsafe fn fov_read(at: usize) -> Option<Setting> {
    unsafe {
        let mut s: Setting = core::mem::zeroed();
        if peek(at, &mut s as *mut Setting as *mut u8, size_of::<Setting>()) { Some(s) } else { None }
    }
}
unsafe fn fov_text(s: &Setting) -> u32 {
    unsafe {
        let mut b = [0u8; 8];
        if s.kind == 1 { return fov_whole(f32::from_bits(s.current[0])); }
        if !peek(s.current[0] as usize | (s.current[1] as usize) << 32, b.as_mut_ptr(), 8) { return 0; }
        let (mut n, mut v) = (0, 0u32);
        while n < 4 && b[n].is_ascii_digit() { v = v * 10 + (b[n] - b'0') as u32; n += 1; }
        if n == 0 || b[n] != 0 { 0 } else { fov_whole(v as f32) }
    }
}
fn fov_matches(s: &Setting) -> bool {
    let now = f32::from_bits(s.current[0]);
    s.kind == 1 && s.modified < 2 && s.current[0] == s.latched[0] && s.reset[0] == FOV_STOCK.to_bits()
        && s.least >= 1.0 && s.least <= FOV_STOCK && s.most >= FOV_STOCK && s.most <= 180.0 && now >= s.least && now <= s.most
}
unsafe fn fov_writable(at: usize) -> bool {
    unsafe {
        let mut r: Region = core::mem::zeroed();
        VirtualQuery(at, &mut r, size_of::<Region>()) != 0 && r.state == 0x1000 && matches!(r.protect, 4 | 8 | 0x40) && r.base + r.size >= at + size_of::<Setting>()
    }
}
unsafe fn fov_users(at: usize) -> usize {
    unsafe {
        let mut total = 0;
        fov_walk(DATA, 8, &mut |_, v| if v == at as u64 { total += 1; });
        total
    }
}
unsafe fn fov_describe(l: &mut Line, s: &Setting) {
    unsafe {
        l.put(b" type "); l.num(s.kind as u64); l.put(b", flags "); l.num(s.flags as u64);
        for (text, v) in [(&b", now "[..], f32::from_bits(s.current[0])), (b", waiting ", f32::from_bits(s.latched[0])), (b", own value ", f32::from_bits(s.reset[0])), (b", from ", s.least), (b" to ", s.most)] {
            l.put(text);
            if v > -1.0e6 && v < 1.0e6 { l.decimal(v); } else { l.put(b"?"); }
        }
    }
}

struct Fov { goal: f32, past: [u32; 8], next: usize, changes: u32, held: [(u32, u64); 2], picked: u64, wrapped: u64, menu: u32 }
impl Fov {
    unsafe fn log(&mut self, old: f32, why: &[u8]) {
        unsafe {
            self.changes += 1;
            if self.changes > 16 { return; }
            let mut l = Line::new(); l.put(b"Field of view "); l.decimal(old); l.put(b", now "); l.num(self.goal as u64); l.put(why);
            if self.changes == 16 { l.put(b" Later changes are not listed."); }
            l.write();
        }
    }
    fn remember(&mut self, number: u32) {
        if number as f32 > FOV_STOCK && !self.past.contains(&number) { self.past[self.next & 7] = number; self.next += 1; }
    }
    unsafe fn pick(&mut self, number: u32, time: u64) {
        unsafe {
            let old = self.goal;
            self.remember(old as u32);
            self.goal = fov_goal(number);
            self.picked = time;
            FOV_SHOWN.store(number, Release);
            self.log(old, b", chosen in the menu.");
            keep_fov(number);
        }
    }
    fn reach(&self, time: u64) -> u32 { if self.picked != 0 && time - self.picked < FOV_HOLDING { 3 } else { 1 } }
    fn stepped(&self, value: f32, time: u64) -> bool {
        let (number, now) = (fov_whole(value), self.goal as u32);
        let (low, high) = (FOV_STOCK as u32, FOV_TOP as u32);
        if number == 0 || number == now { return false; }
        if number == low { return now <= low + 3 && self.picked != 0 && time - self.picked < FOV_STEPPING; }
        number.abs_diff(now) <= self.reach(time) || (now == low && number == high)
            || (now == high && number <= low + 3 && self.wrapped != 0 && time - self.wrapped < FOV_STEPPING)
    }
    fn replaces(&self, value: f32, steady: u64, recent: bool) -> bool {
        if value.to_bits() == self.goal.to_bits() { return false; }
        if value == FOV_STOCK || fov_near(value, self.goal, 0.003) { return true; }
        (steady >= FOV_STEADY || recent) && (fov_ours(value) || self.past.contains(&fov_whole(value)) && fov_whole(value) != 0)
    }
    unsafe fn tick(&mut self, cg: usize, ui: usize, direct: bool) {
        unsafe {
            let s = cg as *mut Setting;
            let time = GetTickCount64();
            if read_volatile(addr_of!((*s).most)) < FOV_TOP + 1.0 { write_volatile(addr_of_mut!((*s).most), FOV_TOP + 1.0); }
            if ui != 0 {
                let number = if let Some(m) = fov_read(ui) { fov_text(&m) } else { 0 };
                let before = self.menu;
                if number != 0 { self.menu = number; }
                let step = number.abs_diff(before) <= self.reach(time) || number.abs_diff(before) == (FOV_TOP - FOV_STOCK) as u32;
                if number != 0 && before != 0 && number != before && step && number != self.goal as u32 { self.pick(number, time); }
            }
            let current = &*(addr_of!((*s).current) as *const AtomicU32);
            let latched = &*(addr_of!((*s).latched) as *const AtomicU32);
            for (i, cell) in [current, latched].iter().enumerate() {
                let old = cell.load(Acquire);
                let value = f32::from_bits(old);
                if self.held[i].0 != old { self.held[i] = (old, time); }
                if i == 0 && direct && self.stepped(value, time) { self.pick(value as u32, time); }
                if !self.replaces(value, time - self.held[i].1, self.picked != 0 && time - self.picked < FOV_HOLDING) { continue; }
                if value == FOV_STOCK && self.goal as u32 == FOV_TOP as u32 && self.picked != 0 && time - self.picked < FOV_STEPPING { self.wrapped = time; }
                let near = fov_near(value, self.goal, 0.003);
                if cell.compare_exchange(old, self.goal.to_bits(), AcqRel, Relaxed).is_err() || i != 0 || near { continue; }
                self.log(value, b".");
            }
        }
    }
}

static mut OWN_MODULE: usize = 0;
unsafe fn fov_file(path: &mut [u16; 600]) -> bool {
    unsafe {
        let n = GetModuleFileNameW(OWN_MODULE as H, path.as_mut_ptr(), 520) as usize;
        if n == 0 || n >= 520 { return false; }
        let mut cut = n;
        while cut > 0 && path[cut - 1] != b'\\' as u16 { cut -= 1; }
        for (i, c) in b"COD-Ultrawide-FOV-2013.txt\0".iter().enumerate() { path[cut + i] = *c as u16; }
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

struct Search { names: [[usize; 2]; 2], found: [usize; 2], round: u32, told: bool }
impl Search {
    unsafe fn run(&mut self, pages: &mut Pages) {
        unsafe {
            let (mut places, mut totals) = ([[0usize; 8]; 2], [0usize; 2]);
            let (names, found) = (self.names, self.found);
            fov_walk(DATA, 8, &mut |a, v| {
                if v == PAGE_KEYS[0] || v == PAGE_KEYS[1] { pages.seen(a, v); }
                if v < RDATA.0 as u64 || v >= (RDATA.0 + RDATA.1) as u64 { return; }
                for i in 0..2 { if found[i] == 0 && names[i].contains(&(v as usize)) { if totals[i] < 8 { places[i][totals[i]] = a; } totals[i] += 1; } }
            });
            for i in 0..2 {
                if self.found[i] != 0 || totals[i] == 0 || totals[i] > 8 { continue; }
                let (mut good, mut count) = (0, 0);
                for p in &places[i][..totals[i]] {
                    if let Some(s) = fov_read(*p) { if if i == 0 { fov_matches(&s) } else { matches!(s.kind, 1 | 7) && s.modified < 2 && fov_text(&s) != 0 } { good = *p; count += 1; } }
                }
                if count == 1 && fov_writable(good) && (i == 1 || fov_users(good) > 0) {
                    self.found[i] = good;
                    let mut l = Line::new(); l.put(if i == 0 { b"Field of view setting found," } else { b"Setting ui_cg_fov found," });
                    if let Some(s) = fov_read(good) { if i == 0 { fov_describe(&mut l, &s); } else { l.put(b" type "); l.num(s.kind as u64); l.put(b", now "); l.num(fov_text(&s) as u64); } }
                    l.write();
                } else if i == 0 && self.round >= 40 && !self.told {
                    self.told = true;
                    for p in &places[0][..totals[0].min(4)] {
                        if let Some(s) = fov_read(*p) { let mut l = Line::new(); l.put(b"Field of view: not the expected structure,"); fov_describe(&mut l, &s); l.write(); }
                    }
                }
            }
            self.round += 1;
        }
    }
}

unsafe extern "system" fn fov_work(_: H) -> u32 {
    unsafe {
        let own = chosen_fov(read_volatile(addr_of!(CONFIG.fov)));
        let kept = kept_fov();
        let wanted = if kept != 0 { kept } else if own != 0 { own } else { FOV_STOCK as u32 };
        let mut find = Search { names: [fov_names(b"cg_fov"), fov_names(b"ui_cg_fov")], found: [0; 2], round: 0, told: false };
        if find.names[0][0] == 0 { say(b"Field of view: name not found. Unchanged."); return 0; }
        if find.names[1][0] == 0 { say(b"This campaign has no ui_cg_fov. The menu sets cg_fov."); }
        let mut fov = Fov { goal: fov_goal(wanted), past: [0; 8], next: 0, changes: 0, held: [(0, 0); 2], picked: 0, wrapped: 0, menu: 0 };
        fov.remember(own);
        let mut pages = Pages::new();
        let (mut next, mut check, mut lost) = (0u64, 0u64, false);
        loop {
            let time = GetTickCount64();
            let need = find.found[0] == 0 || pages.wanted();
            if !lost && pages.wanted() && time - START > 180_000 { lost = true; say(b"Menus: the video pages were not found so far."); }
            if need && time >= next && find.round < 3000 {
                find.run(&mut pages);
                next = GetTickCount64() + if time - START < 60_000 { 100 } else if time - START < 180_000 { 2000 } else { 10_000 };
            }
            if find.found[0] != 0 {
                if word(find.found[0]) != find.names[0][0] && word(find.found[0]) != find.names[0][1] { say(b"Field of view: the setting is gone. Stopped."); return 0; }
                if FOV_SHOWN.load(Relaxed) == 0 { FOV_SHOWN.store(fov.goal as u32, Release); }
                if time >= check { check = time + 50; pages.seen_elsewhere(); pages.tick(find.found[1] == 0); }
                fov.tick(find.found[0], find.found[1], pages.direct);
            }
            Sleep(5);
        }
    }
}

unsafe fn watch_fov() {
    unsafe {
        let t = CreateThread(null(), 0, fov_work, null_mut(), 0, null_mut());
        if !t.is_null() { CloseHandle(t); }
    }
}

static mut SCENE_FOV: u32 = 0;
unsafe fn fov_rescale() {
    unsafe {
        let now = FOV_SHOWN.load(Acquire);
        if now == SCENE_FOV { return; }
        let old = near_scale();
        SCENE_FOV = now;
        let change = near_scale() / old;
        for slot in addr_of_mut!(CHANGED).as_mut().unwrap() {
            if slot.0 == 0 { break; }
            let mut have = [[0f32; 4]; 64];
            for count in 1..=64 {
                match sizes(slot.0, count, &mut have) { None => break, Some(sum) if sum != slot.1 => continue, _ => {} }
                let mut good = true;
                for (i, v) in have.iter().enumerate().take(count) {
                    let (first, new) = (slot.0 + i * SAMPLE + SAMPLE_SIZE, [v[0] * change, v[1] * change, v[2] * change, v[3] * change]);
                    good &= poke(first, new.as_ptr() as *const u8, 8) && poke(first + SAMPLE / 2, new.as_ptr().add(2) as *const u8, 8);
                }
                if let (true, Some(sum)) = (good, sizes(slot.0, count, &mut have)) { slot.1 = sum; }
                break;
            }
        }
    }
}

unsafe fn near_scale() -> f32 {
    let x = unsafe { SCENE_FOV } as f32;
    if x <= FOV_STOCK { return 1.0; }
    let half = x * 0.008_726_646;
    let (mut term, mut sine, mut cosine, mut n) = (1.0f32, 0.0f32, 1.0f32, 1);
    while n < 12 {
        term *= half / n as f32;
        match n & 3 { 1 => sine += term, 2 => cosine -= term, 3 => sine -= term, _ => cosine += term }
        n += 1;
    }
    sine / cosine / 0.637_070_26
}
