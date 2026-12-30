#[repr(C)] struct Memory { size: u32, faults: u32, most: usize, now: usize, pools: [usize; 4], page: usize, page_most: usize, own: usize }
#[repr(C)] struct Computer { size: u32, load: u32, all: u64, free: u64, more: [u64; 5] }
#[link(name = "kernel32", kind = "raw-dylib")]
unsafe extern "system" {
    fn QueryPerformanceCounter(t: *mut i64) -> i32;
    fn QueryPerformanceFrequency(t: *mut i64) -> i32;
    fn GetProcessIoCounters(p: H, c: *mut u64) -> i32;
    fn GetProcessTimes(p: H, made: *mut u64, ended: *mut u64, kernel: *mut u64, user: *mut u64) -> i32;
    fn GetProcessHandleCount(p: H, n: *mut u32) -> i32;
    fn K32GetProcessMemoryInfo(p: H, m: *mut Memory, n: u32) -> i32;
    fn GlobalMemoryStatusEx(c: *mut Computer) -> i32;
    fn QueryThreadCycleTime(t: H, c: *mut u64) -> i32;
}
#[link(name = "user32", kind = "raw-dylib")]
unsafe extern "system" {
    fn GetForegroundWindow() -> H;
    fn IsIconic(h: H) -> i32;
}

const LONG_MS: u32 = 40;
const LONG_ROOM: usize = 16;
const LONG_LINES: u32 = 600;
const LONG_MINUTE: u32 = 5;
const MINUTE: u64 = 60_000;
const MINUTES: u32 = 720;
const FOCUS_LINES: u32 = 240;
const SCREEN_LINES: u32 = 80;
const LOADING_US: i64 = 250_000;
const TICKS: usize = 41;
const DEVICE: [u32; 4] = [0x54EC_77FA, 0x44E6_1377, 0xFD88_328C, 0x4CC8_445F];
const ADAPTER_3: [u32; 4] = [0x6459_67A4, 0x4310_1392, 0x5380_98A7, 0xFD93_3ECE];

#[derive(Clone, Copy)] struct Long { time: u64, ms: u32, inside: u32, usual: u32, read: u32, own: bool }
static mut LONG: [Long; LONG_ROOM] = [Long { time: 0, ms: 0, inside: 0, usual: 0, read: 0, own: false }; LONG_ROOM];
static LONG_IN: AtomicUsize = AtomicUsize::new(0);
static LONG_OUT: AtomicUsize = AtomicUsize::new(0);
static SEARCHING: AtomicUsize = AtomicUsize::new(0);
static FRAMES_SEEN: AtomicUsize = AtomicUsize::new(0);
static LONG_SEEN: AtomicUsize = AtomicUsize::new(0);
static LONGEST: AtomicUsize = AtomicUsize::new(0);
static LONGEST_BACK: AtomicUsize = AtomicUsize::new(0);
static INTERVAL: AtomicUsize = AtomicUsize::new(9);
static mut CLOCK: (i64, i64) = (0, 0);
static mut USUAL: f32 = 0.0;
static mut READ_BEFORE: u64 = 0;

static COUNTED: AtomicUsize = AtomicUsize::new(0);
static INSIDE: AtomicUsize = AtomicUsize::new(0);
static OUTSIDE: AtomicUsize = AtomicUsize::new(0);
static OURS: AtomicUsize = AtomicUsize::new(0);
static mut INNER: (i64, i64) = (0, 0);
static mut ENDED: i64 = 0;
static mut INSIDE_US: u32 = 0;

static REAL_PRESENT: AtomicUsize = AtomicUsize::new(0);
static REAL_RESIZE: AtomicUsize = AtomicUsize::new(0);
static REAL_FULL: AtomicUsize = AtomicUsize::new(0);
static ASK: AtomicUsize = AtomicUsize::new(0);
static TOLD: AtomicUsize = AtomicUsize::new(0);
static ADAPTER: AtomicUsize = AtomicUsize::new(0);
static mut SHAPE: [u32; 18] = [0; 18];
static RESIZES: AtomicUsize = AtomicUsize::new(0);
static SWITCHES: AtomicUsize = AtomicUsize::new(0);
static LAST_RESULT: AtomicUsize = AtomicUsize::new(0);

unsafe fn clock() -> i64 { unsafe { let mut t = 0; QueryPerformanceCounter(&mut t); t } }
unsafe fn per_second() -> i64 { unsafe { let mut t = 0; QueryPerformanceFrequency(&mut t); t.max(1) } }

unsafe fn on_shown(interval: u32) {
    unsafe {
        let now = clock();
        if CLOCK.1 == 0 { CLOCK = (now, per_second()); return; }
        let us = ((now - CLOCK.0) as f64 * 1.0e6 / CLOCK.1 as f64) as u32;
        CLOCK.0 = now;
        let mut io = [0u64; 6];
        GetProcessIoCounters(GetCurrentProcess(), io.as_mut_ptr());
        let read = io[3] - READ_BEFORE;
        READ_BEFORE = io[3];
        INTERVAL.store(interval as usize, Relaxed);
        FRAMES_SEEN.fetch_add(1, Relaxed);
        LONGEST.fetch_max(us as usize / 1000, Relaxed);
        LONGEST_BACK.fetch_max(us as usize / 1000, Relaxed);
        if us >= LONG_MS * 1000 && us as f32 > USUAL * 2.5 {
            LONG_SEEN.fetch_add(1, Relaxed);
            let i = LONG_IN.load(Relaxed);
            if i - LONG_OUT.load(Acquire) < LONG_ROOM {
                LONG[i % LONG_ROOM] = Long { time: GetTickCount64() - START, ms: us / 1000, inside: INSIDE_US / 1000, usual: USUAL as u32 / 100, read: (read >> 10) as u32, own: SEARCHING.load(Relaxed) != 0 };
                LONG_IN.store(i + 1, Release);
            }
        } else { USUAL += (us as f32 - USUAL) * 0.05; }
    }
}

unsafe extern "system" fn timed_present(chain: Com, interval: u32, flags: u32) -> i32 {
    unsafe {
        if flags & 1 != 0 { return on_present(chain, interval, flags); }
        if ASK.load(Relaxed) != 0 { ASK.store(0, Relaxed); ask_screen(chain); }
        let start = clock();
        INNER = (start, start);
        let result = on_present(chain, interval, flags);
        let end = clock();
        let (from, to) = INNER;
        let (inside, outside) = (to - from, if ENDED == 0 { 0 } else { start - ENDED });
        ENDED = end;
        let second = CLOCK.1.max(1);
        INSIDE_US = (inside * 1_000_000 / second) as u32;
        OURS.fetch_add((end - start - inside) as usize, Relaxed);
        if (inside + outside) * 1_000_000 / second < LOADING_US {
            INSIDE.fetch_add(inside as usize, Relaxed);
            OUTSIDE.fetch_add(outside as usize, Relaxed);
            COUNTED.fetch_add(1, Relaxed);
        }
        result
    }
}
unsafe extern "system" fn inner_present(chain: Com, interval: u32, flags: u32) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(Com, u32, u32) -> i32 = core::mem::transmute(REAL_PRESENT.load(Acquire));
        let from = clock();
        let result = real(chain, interval, flags);
        INNER = (from, clock());
        result
    }
}
unsafe extern "system" fn on_resize(chain: Com, count: u32, w: u32, h: u32, format: u32, flags: u32) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(Com, u32, u32, u32, u32, u32) -> i32 = core::mem::transmute(REAL_RESIZE.load(Acquire));
        let result = real(chain, count, w, h, format, flags);
        LAST_RESULT.store(result as u32 as usize, Relaxed); RESIZES.fetch_add(1, Release); ASK.store(1, Release);
        result
    }
}
unsafe extern "system" fn on_fullscreen(chain: Com, on: i32, output: Com) -> i32 {
    unsafe {
        let real: unsafe extern "system" fn(Com, i32, Com) -> i32 = core::mem::transmute(REAL_FULL.load(Acquire));
        let result = real(chain, on, output);
        LAST_RESULT.store(result as u32 as usize, Relaxed); SWITCHES.fetch_add(1, Release); ASK.store(1, Release);
        result
    }
}
unsafe fn ask_screen(chain: Com) {
    unsafe {
        let mut shape = [0u32; 18];
        let get: unsafe extern "system" fn(Com, *mut u32) -> i32 = core::mem::transmute(method(chain, 12));
        if get(chain, shape.as_mut_ptr()) >= 0 { SHAPE = shape; TOLD.fetch_add(1, Release); }
        if ADAPTER.load(Relaxed) != 0 { return; }
        let (mut device, mut adapter): (Com, Com) = (null_mut(), null_mut());
        let get: unsafe extern "system" fn(Com, *const u32, *mut Com) -> i32 = core::mem::transmute(method(chain, 7));
        if get(chain, DEVICE.as_ptr(), &mut device) < 0 || device.is_null() { return; }
        let get: unsafe extern "system" fn(Com, *mut Com) -> i32 = core::mem::transmute(method(device, 7));
        if get(device, &mut adapter) >= 0 && !adapter.is_null() {
            ADAPTER.store(ask(adapter, &ADAPTER_3) as usize, Release);
            release(adapter);
        }
        release(device);
    }
}
unsafe fn time_present() {
    unsafe {
        if SCREEN == 0 || TABLE[1 + 8] != on_present as *const () as usize { return; }
        REAL_PRESENT.store(PRESENT, Release); REAL_RESIZE.store(TABLE[1 + 13], Release); REAL_FULL.store(TABLE[1 + 10], Release);
        write_volatile(addr_of_mut!(PRESENT), inner_present as *const () as usize);
        write_volatile(addr_of_mut!(TABLE[1 + 13]), on_resize as *const () as usize);
        write_volatile(addr_of_mut!(TABLE[1 + 10]), on_fullscreen as *const () as usize);
        write_volatile(addr_of_mut!(TABLE[1 + 8]), timed_present as *const () as usize);
        ASK.store(1, Release);
    }
}

#[derive(Clone, Copy)] struct Sample { time: u64, frames: usize, inside: usize, outside: usize }
const NO_SAMPLE: Sample = Sample { time: 0, frames: 0, inside: 0, outside: 0 };
struct Health { ring: [Sample; TICKS], next: usize, minute: Sample, cpu: u64, tsc: u64, cycles: [u64; 2], away: bool, away_since: u64, away_ms: u64, small: bool, back: u64, before: u64,
    focus_lines: u32, screen_lines: u32, long_now: u32, told: usize, resizes: usize, switches: usize, shape: [u32; 18], window: (i32, i32) }
static mut HEALTH: Health = Health { ring: [NO_SAMPLE; TICKS], next: 0, minute: NO_SAMPLE, cpu: 0, tsc: 0, cycles: [0; 2], away: false, away_since: 0, away_ms: 0, small: false, back: 0, before: 0,
    focus_lines: 0, screen_lines: 0, long_now: 0, told: 0, resizes: 0, switches: 0, shape: [0; 18], window: (0, 0) };

impl Line {
    fn part(&mut self, name: &[u8], v: u64, unit: &[u8]) { self.put(name); self.num(v); self.put(unit); }
    fn tenths(&mut self, v: u64) { self.num(v / 10); self.put(b"."); self.num(v % 10); }
    unsafe fn split(&mut self, from: &Sample, to: &Sample) {
        unsafe {
            let n = (to.frames - from.frames) as u64;
            if n == 0 { return; }
            let tenths = |ticks: usize| (ticks as u64) * 10_000 / (per_second() as u64 * n);
            self.put(b" A frame spends "); self.tenths(tenths(to.outside - from.outside)); self.put(b" ms outside Present and ");
            self.tenths(tenths(to.inside - from.inside)); self.put(b" ms inside.");
        }
    }
    unsafe fn memory(&mut self) {
        unsafe {
            let mut m: Memory = core::mem::zeroed();
            m.size = size_of::<Memory>() as u32;
            if K32GetProcessMemoryInfo(GetCurrentProcess(), &mut m, m.size) != 0 { self.part(b"Memory: game ", m.own as u64 >> 20, b" MB, "); self.part(b"in RAM ", m.now as u64 >> 20, b" MB, "); }
            let mut c: Computer = core::mem::zeroed();
            c.size = size_of::<Computer>() as u32;
            if GlobalMemoryStatusEx(&mut c) != 0 { self.part(b"free RAM ", c.free >> 20, b" MB"); }
            let a = ADAPTER.load(Acquire) as Com;
            if !a.is_null() && KEPT_AT != 0 && word(KEPT_AT) != 0 {
                let get: unsafe extern "system" fn(Com, u32, u32, *mut u64) -> i32 = core::mem::transmute(method(a, 14));
                let (mut card, mut shared) = ([0u64; 4], [0u64; 4]);
                if get(a, 0, 0, card.as_mut_ptr()) >= 0 { self.part(b", video ", card[1] >> 20, b" of "); self.num(card[0] >> 20); self.put(b" MB"); }
                if get(a, 0, 1, shared.as_mut_ptr()) >= 0 { self.part(b", video in RAM ", shared[1] >> 20, b" MB"); }
            } else { self.put(b", video unknown"); }
            let mut n = 0;
            if GetProcessHandleCount(GetCurrentProcess(), &mut n) != 0 { self.part(b", handles ", n as u64, b"."); }
        }
    }
}
unsafe fn sample(time: u64) -> Sample { Sample { time, frames: COUNTED.load(Relaxed), inside: INSIDE.load(Relaxed), outside: OUTSIDE.load(Relaxed) } }
unsafe fn rate(from: &Sample, to: &Sample) -> u64 { if to.time > from.time && from.time != 0 { (to.frames - from.frames) as u64 * 1000 / (to.time - from.time) } else { 0 } }
unsafe fn cpu_time() -> u64 { unsafe { let mut t = [0u64; 4]; let p = t.as_mut_ptr(); GetProcessTimes(GetCurrentProcess(), p, p.add(1), p.add(2), p.add(3)); (t[2] + t[3]) / 10_000 } }
unsafe fn cycles(t: H) -> u64 { unsafe { let mut c = 0; if t.is_null() || QueryThreadCycleTime(t, &mut c) == 0 { 0 } else { c } } }

impl Health {
    unsafe fn screen(&mut self) {
        unsafe {
            time_present();
            let (resizes, switches, told) = (RESIZES.load(Acquire), SWITCHES.load(Acquire), TOLD.load(Acquire));
            for (name, now, old) in [(&b"The game resized its screen, "[..], resizes, self.resizes), (b"The game switched between window and fullscreen, ", switches, self.switches)] {
                if now == old { continue; }
                self.screen_lines += 1;
                if self.screen_lines <= SCREEN_LINES { let mut l = Line::new(); l.put(name); l.num((now - old) as u64); l.put(b" times, last result "); l.num(LAST_RESULT.load(Relaxed) as u64); l.put(b"."); l.write(); }
            }
            self.resizes = resizes; self.switches = switches;
            if told != self.told {
                self.told = told;
                let s = SHAPE;
                if s != self.shape {
                    self.shape = s;
                    self.screen_lines += 1;
                    if self.screen_lines <= SCREEN_LINES {
                        let mut l = Line::new(); l.part(b"Screen: ", s[0] as u64, b" x "); l.num(s[1] as u64); l.put(if s[14] != 0 { b", in a window, " } else { b", fullscreen, " });
                        l.num(s[10] as u64); l.put(b" buffers, swap effect "); l.num(s[15] as u64); l.put(if ADAPTER.load(Acquire) != 0 { b", video memory can be read." } else { b", video memory cannot be read." }); l.write();
                    }
                }
            }
            let window = (self.shape[12] as usize | (self.shape[13] as usize) << 32) as H;
            let mut r = Rect { l: 0, t: 0, r: 0, b: 0 };
            if !window.is_null() && IsIconic(window) == 0 && GetClientRect(window, &mut r) != 0 && r.r > 0 && (r.r, r.b) != self.window {
                self.window = (r.r, r.b);
                self.screen_lines += 1;
                if self.screen_lines <= SCREEN_LINES { let mut l = Line::new(); l.part(b"Window: ", r.r as u64, b" x "); l.num(r.b as u64); l.put(b"."); l.write(); }
            }
        }
    }
    unsafe fn focus(&mut self, now: &Sample) {
        unsafe {
            let oldest = self.ring[self.next];
            let front = GetForegroundWindow();
            if front.is_null() { return; }
            let mut owner = 0;
            GetWindowThreadProcessId(front, &mut owner);
            let away = owner != GetCurrentProcessId();
            let window = (self.shape[12] as usize | (self.shape[13] as usize) << 32) as H;
            if away && !window.is_null() && IsIconic(window) != 0 { self.small = true; }
            if away != self.away {
                self.away = away;
                self.focus_lines += 1;
                let show = self.focus_lines <= FOCUS_LINES;
                let mut l = Line::new();
                if away {
                    if self.back == 0 { self.before = rate(&oldest, now); }
                    self.away_since = now.time; self.back = 0; self.small = false;
                    l.put(b"The game lost the focus. "); l.num(self.before); l.put(b" frames per second before. ");
                } else {
                    let ms = now.time - self.away_since;
                    self.away_ms += ms.min(now.time - self.minute.time.min(now.time));
                    self.back = now.time; LONGEST_BACK.store(0, Relaxed);
                    l.part(b"The game has the focus again after ", ms / 1000, b" seconds"); l.put(if self.small { b", it was minimized. " } else { b". " });
                }
                if show { l.memory(); l.write(); }
            }
            if self.back != 0 && now.time - self.back >= 10_000 {
                self.back = 0;
                if self.focus_lines <= FOCUS_LINES {
                    let mut l = Line::new(); l.part(b"10 seconds after coming back: ", rate(&oldest, now), b" per second, before "); l.num(self.before); l.part(b", longest frame ", LONGEST_BACK.load(Relaxed) as u64, b" ms.");
                    l.split(&oldest, now); l.write();
                }
            }
        }
    }
}

struct Pace { minute: u64, lines: u32, minutes: u32 }
impl Pace {
    unsafe fn tick(&mut self) {
        unsafe {
            let h = &mut *addr_of_mut!(HEALTH);
            while LONG_OUT.load(Relaxed) != LONG_IN.load(Acquire) {
                let i = LONG_OUT.load(Relaxed);
                let f = LONG[i % LONG_ROOM];
                LONG_OUT.store(i + 1, Release);
                h.long_now += 1;
                if h.long_now > LONG_MINUTE || self.lines >= LONG_LINES { continue; }
                self.lines += 1;
                let mut l = Line::new(); l.put(b"Long frame at "); l.num(f.time); l.put(b": "); l.num(f.ms as u64); l.put(b" ms, "); l.num(f.inside as u64); l.put(b" of it in Present, usual "); l.tenths(f.usual as u64);
                l.put(b" ms, "); l.num(f.read as u64); l.put(b" KB read");
                if f.own { l.put(b", during our own search"); }
                if self.lines == LONG_LINES { l.put(b". Later ones are only counted"); }
                l.put(b"."); l.write();
            }
            let time = GetTickCount64();
            let now = sample(time);
            h.screen();
            h.focus(&now);
            h.ring[h.next] = now;
            h.next = (h.next + 1) % TICKS;
            let search = cycles(GetCurrentThread());
            let settings = cycles(SETTINGS_THREAD.load(Acquire) as H);
            if self.minute == 0 { self.minute = time; h.minute = now; h.cpu = cpu_time(); h.tsc = core::arch::x86_64::_rdtsc(); h.cycles = [search, settings]; }
            let passed = time - self.minute;
            if passed < MINUTE || self.minutes >= MINUTES { return; }
            if h.away { h.away_ms += (time - h.away_since).min(passed); }
            self.minute = time; self.minutes += 1; h.long_now = 0;
            let (n, long, longest) = (FRAMES_SEEN.swap(0, Relaxed) as u64, LONG_SEEN.swap(0, Relaxed), LONGEST.swap(0, Relaxed));
            let mut l = Line::new(); l.put(b"Frames: "); l.num(n * 1000 / passed); l.put(b" per second, "); l.num(long as u64); l.put(b" long, longest "); l.num(longest as u64);
            l.put(b" ms, wait for the screen "); l.num(INTERVAL.load(Relaxed) as u64); l.put(b".");
            l.split(&h.minute, &now);
            if h.away_ms > 0 { l.part(b" In the background for ", h.away_ms.div_ceil(1000), b" seconds."); }
            l.write();
            let (cpu, tsc) = (cpu_time(), core::arch::x86_64::_rdtsc());
            let per_ms = ((tsc - h.tsc) / passed).max(1);
            let mut l = Line::new(); l.memory();
            l.part(b" Processor ", (cpu - h.cpu) * 100 / passed, b"% of one core.");
            l.part(b" Our share in ms: search ", (search - h.cycles[0]) / per_ms, b""); l.part(b", settings ", (settings - h.cycles[1]) / per_ms, b"");
            l.part(b", in frames ", OURS.swap(0, Relaxed) as u64 * 1000 / per_second() as u64, b""); l.part(b", movies ", SIDES_COST.swap(0, Relaxed) as u64 / per_ms, b"."); l.write();
            h.minute = now; h.cpu = cpu; h.tsc = tsc; h.cycles = [search, settings]; h.away_ms = 0;
        }
    }
}
