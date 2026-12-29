use core::sync::atomic::AtomicU32;

const FOV_STOCK: f32 = 65.0;
const FOV_TOP: f32 = 105.0;
const FOV_MARK: f32 = 0.002;
const FOV_TOLERANCE: f32 = 0.0005;
const FOV_STEADY: u64 = 1000;

#[repr(C)] struct Setting { name: usize, flags: u32, kind: u8, modified: u8, gap: u16, current: [u32; 4], latched: [u32; 4], reset: [u32; 4], least: f32, most: f32 }
const _: () = assert!(size_of::<Setting>() == 72);

fn chosen_fov(value: f32) -> u32 { if value >= FOV_STOCK && value <= FOV_TOP { (value + 0.5) as u32 } else { 0 } }
fn fov_goal(wanted: u32) -> f32 { if wanted as f32 == FOV_STOCK { FOV_STOCK } else { wanted as f32 + FOV_MARK } }
fn fov_near(a: f32, b: f32) -> bool { a - b < FOV_TOLERANCE && b - a < FOV_TOLERANCE }
fn fov_replace(value: f32, goal: f32, steady: u64) -> bool {
    if fov_near(value, goal) { return false; }
    if value == FOV_STOCK { return true; }
    steady >= FOV_STEADY && value > FOV_STOCK && value < FOV_TOP + 1.0 && fov_near(value, value as u32 as f32 + FOV_MARK)
}

unsafe fn fov_names(names: &mut [usize; 4]) -> usize {
    unsafe {
        let mut total = 0;
        walk(RDATA, 1, &mut |a, v, next| {
            if v == 0x665F_6763 && next & 0xFF_FFFF == 0x00_766F {
                let mut before = 1u8;
                if read(a - 1, &mut before, 1) && before == 0 { if total < 4 { names[total] = BASE + a; } total += 1; }
            }
        });
        total
    }
}

unsafe fn fov_read(rva: usize) -> Option<Setting> {
    unsafe {
        let mut s: Setting = core::mem::zeroed();
        if read(rva, &mut s as *mut Setting as *mut u8, size_of::<Setting>()) { Some(s) } else { None }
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
unsafe fn fov_users(rva: usize) -> usize {
    unsafe {
        let (mut total, want) = (0, (BASE + rva) as u64);
        walk(DATA, 8, &mut |_, low, high| if (low as u64 | (high as u64) << 32) == want { total += 1; });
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

unsafe fn fov_find(names: &[usize]) -> Option<usize> {
    unsafe {
        let mut told = false;
        for round in 0..400u32 {
            let (mut places, mut total) = ([0usize; 8], 0);
            walk(DATA, 8, &mut |a, low, high| {
                let v = low as usize | (high as usize) << 32;
                if names.contains(&v) { if total < 8 { places[total] = a; } total += 1; }
            });
            let (mut good, mut count) = (0, 0);
            for p in &places[..total.min(8)] {
                if let Some(s) = fov_read(*p) { if fov_matches(&s) { good = *p; count += 1; } }
            }
            if total <= 8 && count == 1 && fov_users(good) > 0 && fov_writable(BASE + good) { return Some(good); }
            if total > 0 && round >= 10 && !told {
                told = true;
                for p in &places[..total.min(4)] {
                    if let Some(s) = fov_read(*p) { let mut l = Line::new(); l.put(b"Field of view: not the expected structure,"); fov_describe(&mut l, &s); l.write(); }
                }
            }
            Sleep(if round < 60 { 2000 } else { 10_000 });
        }
        None
    }
}

unsafe extern "system" fn fov_work(wanted: H) -> u32 {
    unsafe {
        let wanted = wanted as usize as u32;
        let goal = fov_goal(wanted);
        let mut names = [0usize; 4];
        let total = fov_names(&mut names);
        if total == 0 || total > 4 { let mut l = Line::new(); l.put(b"Field of view: name found "); l.num(total as u64); l.put(b" times. Unchanged."); l.write(); return 0; }
        let Some(rva) = fov_find(&names[..total]) else {
            let mut l = Line::new(); l.put(b"Field of view: setting not found. Unchanged."); l.write(); return 0;
        };
        let s = (BASE + rva) as *mut Setting;
        let mut l = Line::new(); l.put(b"Field of view setting found,"); fov_describe(&mut l, &*s); l.write();
        let name = read_volatile(addr_of!((*s).name));
        if read_volatile(addr_of!((*s).most)) < goal {
            write_volatile(addr_of_mut!((*s).most), goal);
            let mut l = Line::new(); l.put(b"Field of view: maximum raised."); l.write();
        }
        let current = &*(addr_of!((*s).current) as *const AtomicU32);
        let latched = &*(addr_of!((*s).latched) as *const AtomicU32);
        let mut changes = 0u32;
        let mut held = [(0u32, 0u64); 2];
        loop {
            if read_volatile(addr_of!((*s).name)) != name || read_volatile(addr_of!((*s).kind)) != 1 {
                let mut l = Line::new(); l.put(b"Field of view: the setting is gone. Stopped."); l.write(); return 0;
            }
            for (i, cell) in [current, latched].iter().enumerate() {
                let old = cell.load(Acquire);
                let time = GetTickCount64();
                if held[i].0 != old { held[i] = (old, time); }
                if !fov_replace(f32::from_bits(old), goal, time - held[i].1) || cell.compare_exchange(old, goal.to_bits(), AcqRel, Relaxed).is_err() || i != 0 { continue; }
                changes += 1;
                if changes <= 10 {
                    let mut l = Line::new(); l.put(b"Field of view "); l.decimal(f32::from_bits(old)); l.put(b", now "); l.num(wanted as u64); l.put(b".");
                    if changes == 10 { l.put(b" Later changes are not listed."); }
                    l.write();
                }
            }
            Sleep(5);
        }
    }
}

unsafe fn watch_fov() {
    unsafe {
        let wanted = chosen_fov(read_volatile(addr_of!(CONFIG.fov)));
        if wanted == 0 { return; }
        let t = CreateThread(null(), 0, fov_work, wanted as usize as H, 0, null_mut());
        if !t.is_null() { CloseHandle(t); }
    }
}
