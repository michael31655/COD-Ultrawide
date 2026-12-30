#[repr(C)] #[derive(Clone, Copy)]
struct Buffers { total: i32, yw: u32, yh: u32, cw: u32, ch: u32, current: u32, plane: [[Plane; PLANES]; FRAMES] }
const NO_PLANE: Plane = Plane { allocate: 0, data: null_mut(), pitch: 0 };

#[derive(Clone, Copy)]
struct Wide { movie: *mut u32, width: u32, real_yw: u32, real_cw: u32, yw: u32, cw: u32, ypad: u32, cpad: u32, style: u8, game: *mut Buffers, own: H, inner: Buffers }
const EMPTY: Wide = Wide { movie: null_mut(), width: 0, real_yw: 0, real_cw: 0, yw: 0, cw: 0, ypad: 0, cpad: 0, style: 0, game: null_mut(), own: null_mut(),
    inner: Buffers { total: 0, yw: 0, yh: 0, cw: 0, ch: 0, current: 0, plane: [[NO_PLANE; PLANES]; FRAMES] } };
static mut WIDE: [Wide; 4] = [EMPTY; 4];

const IMPORTS: usize = 6;
const IMPORT_NAMES: [&[u8]; IMPORTS] = [b"BinkGetFrameBuffersInfo\0", b"BinkRegisterFrameBuffers\0", b"BinkClose\0",
    b"BinkDoFrame\0", b"BinkGoto\0", b"BinkOpen\0"];
static mut BINK: [usize; IMPORTS] = [0; IMPORTS];

struct Line { text: [u8; 400], used: usize }
impl Line {
    unsafe fn new() -> Line { unsafe { let mut l = Line { text: [0; 400], used: 0 }; l.num(GetTickCount64() - START); l.put(b" ms  "); l } }
    fn put(&mut self, s: &[u8]) { for c in s { if self.used < 396 { self.text[self.used] = *c; self.used += 1; } } }
    fn num(&mut self, mut v: u64) {
        let mut b = [0u8; 20]; let mut i = 20;
        loop { i -= 1; b[i] = b'0' + (v % 10) as u8; v /= 10; if v == 0 || i == 0 { break; } }
        self.put(&b[i..]);
    }
    unsafe fn write(mut self) {
        unsafe {
            self.put(b"\r\n"); let mut n = 0;
            if !LOG.is_null() { WriteFile(LOG, self.text.as_ptr(), self.used as u32, &mut n, null_mut()); }
        }
    }
}

unsafe fn wide_of(movie: *mut u32) -> Option<&'static mut Wide> {
    unsafe {
        if movie.is_null() { return None; }
        for i in 0..4 { let w = &mut *addr_of_mut!(WIDE[i]); if w.movie == movie { return Some(w); } }
        None
    }
}

unsafe fn peek(from: usize, to: *mut u8, count: usize) -> bool {
    unsafe { let mut got = 0; from != 0 && ReadProcessMemory(GetCurrentProcess(), from as H, to as H, count, &mut got) != 0 && got == count }
}

unsafe fn movie_name(source: usize, flags: u32, name: &mut [u8; 64]) -> usize {
    unsafe {
        let mut path = [0u8; 600];
        let mut end = 0;
        if flags & 0x0400_0000 != 0 { return 0; }
        if flags & 0x0080_0000 != 0 {
            let mut wide = [0u16; 600];
            let n = GetFinalPathNameByHandleW(source as H, wide.as_mut_ptr(), 599, 0) as usize;
            if n >= 599 { return 0; }
            while end < n { path[end] = if wide[end] < 128 { wide[end] as u8 } else { b'?' }; end += 1; }
        } else {
            while end < 599 && peek(source + end, path.as_mut_ptr().add(end), 1) && path[end] != 0 { end += 1; }
        }
        let mut start = end;
        while start > 0 && path[start - 1] != b'\\' && path[start - 1] != b'/' { start -= 1; }
        if end >= start + 4 && path[end - 4] == b'.' { end -= 4; }
        if end - start > 63 { return 0; }
        for i in start..end { name[i - start] = path[i].to_ascii_lowercase(); }
        end - start
    }
}

unsafe fn story_in_memory(source: usize, flags: u32) -> bool {
    unsafe {
        let mut head = [0u32; 11];
        flags & 0x0400_0000 != 0 && peek(source, head.as_mut_ptr() as *mut u8, 44)
            && matches!(&head[0].to_le_bytes()[..3], b"KB2" | b"BIK") && head[9] & 0x10_0000 == 0 && (head[10] >= 22 || head[10] == 4)
    }
}

unsafe extern "system" fn on_open(source: usize, flags: u32) -> *mut u32 {
    unsafe {
        let open: unsafe extern "system" fn(usize, u32) -> *mut u32 = core::mem::transmute(BINK[5]);
        let movie = open(source, flags);
        if movie.is_null() { return movie; }
        let mut name = [0u8; 64];
        let n = movie_name(source, flags, &mut name);
        let (width, height, frames) = (*movie, *movie.add(1), *movie.add(2));
        let ratio = read_volatile(addr_of!(CONFIG.ratio));
        let feed = feed_scale(&name[..n], width, height);
        let mut chosen = ratio > 1.8 && ratio < 6.0 && (feed > 0.0 || width >= 1280 && width * 9 == height * 16
            && (chosen_name(&name[..n]) || menu_style(&name[..n]) != 0 || story_in_memory(source, flags)));
        if chosen {
            chosen = false;
            for i in 0..4 {
                let w = &mut *addr_of_mut!(WIDE[i]);
                if w.movie.is_null() || w.movie == movie {
                    *w = EMPTY; w.movie = movie; chosen = true;
                    w.width = width;
                    w.style = menu_style(&name[..n]);
                    let scale = ratio * if feed > 0.0 { feed } else { 9.0 / 16.0 };
                    w.cpad = (width as f32 / 2.0 * (scale - 1.0) / 2.0 / 16.0 + 0.5) as u32 * 16;
                    w.ypad = w.cpad * 2;
                    if SHOW_WIDTH { write_volatile(movie, width + 2 * w.ypad); }
                    break;
                }
            }
        }
        let mut l = Line::new();
        l.put(b"Movie "); l.put(if n > 0 { &name[..n] } else { b"in memory" });
        l.put(b", "); l.num(width as u64); l.put(b" x "); l.num(height as u64);
        l.put(b", frames "); l.num(frames as u64); l.put(b", flags "); l.num(flags as u64);
        l.put(if !chosen { b", unchanged" } else if feed > 0.0 { b", feed, real shape" } else if menu_style(&name[..n]) != 0 { b", menu, soft sides" } else { b", black sides" }); l.write();
        movie
    }
}

unsafe extern "system" fn on_close(movie: *mut u32) {
    unsafe {
        let close: unsafe extern "system" fn(*mut u32) = core::mem::transmute(BINK[2]);
        let mut own = null_mut();
        if let Some(w) = wide_of(movie) { write_volatile(movie, w.width); own = w.own; w.own = null_mut(); w.movie = null_mut(); }
        close(movie);
        if !own.is_null() { VirtualFree(own, 0, 0x8000); }
    }
}

unsafe extern "system" fn on_info(movie: *mut u32, info: *mut Buffers) {
    unsafe {
        let get: unsafe extern "system" fn(*mut u32, *mut Buffers) = core::mem::transmute(BINK[0]);
        let Some(w) = wide_of(movie) else { get(movie, info); return };
        write_volatile(movie, w.width);
        get(movie, info);
        let i = &mut *info;
        if i.cw == 0 || i.yw != i.cw * 2 || i.yw > 4096 || i.total < 1 || i.total > FRAMES as i32 {
            let mut l = Line::new(); l.put(b"Unexpected movie buffer "); l.num(i.yw as u64); l.put(b", "); l.num(i.cw as u64); l.write();
            w.movie = null_mut();
            return;
        }
        w.real_yw = i.yw;
        w.real_cw = i.cw;
        w.cw = w.real_cw + 2 * w.cpad; i.cw = w.cw;
        w.yw = w.real_yw + 2 * w.ypad; i.yw = w.yw;
        if !i.plane[0][0].data.is_null() && !own_buffers(w, i) {
            i.yw = w.real_yw; i.cw = w.real_cw; w.movie = null_mut();
            let mut l = Line::new(); l.put(b"No memory for a wider movie. Unchanged."); l.write();
            return;
        }
        if SHOW_WIDTH { write_volatile(movie, w.width + 2 * w.ypad); }
        let mut l = Line::new();
        l.put(b"Movie buffer "); l.num(w.real_yw as u64); l.put(b" x "); l.num(i.yh as u64); l.put(b", now "); l.num(w.yw as u64); l.put(b" wide");
        l.write();
    }
}

unsafe fn own_buffers(w: &mut Wide, i: &mut Buffers) -> bool {
    unsafe {
        let pitch = |p: usize| (if p == 1 || p == 2 { w.cw } else { w.yw } as usize + 63) & !63;
        let size = |p: usize| pitch(p) * (if p == 1 || p == 2 { i.ch } else { i.yh } as usize) + 4096;
        let mut total = 0;
        for f in 0..FRAMES { for p in 0..PLANES { if !i.plane[f][p].data.is_null() { total += size(p); } } }
        if !w.own.is_null() { VirtualFree(w.own, 0, 0x8000); }
        w.own = VirtualAlloc(null_mut(), total, 0x3000, 4);
        if w.own.is_null() { return false; }
        let mut next = w.own as *mut u8;
        for f in 0..FRAMES { for p in 0..PLANES {
            if i.plane[f][p].data.is_null() { continue; }
            let step = size(p) & !63;
            i.plane[f][p].data = next;
            i.plane[f][p].pitch = pitch(p) as u32;
            next = next.add(step);
        } }
        true
    }
}

impl Wide {
    fn left(&self, p: usize) -> u32 { if self.style == MENU_LEFT { 0 } else if p == 1 || p == 2 { self.cpad } else { self.ypad } }
}

unsafe fn place(w: &mut Wide) {
    unsafe {
        w.inner = *w.game;
        w.inner.yw = w.real_yw;
        w.inner.cw = w.real_cw;
        for f in 0..FRAMES { for p in 0..PLANES {
            let left = w.left(p) as usize;
            let plane = &mut w.inner.plane[f][p];
            if !plane.data.is_null() { plane.data = plane.data.add(left); }
        } }
    }
}

unsafe extern "system" fn on_register(movie: *mut u32, info: *mut Buffers) {
    unsafe {
        let register: unsafe extern "system" fn(*mut u32, *mut Buffers) = core::mem::transmute(BINK[1]);
        if let Some(w) = wide_of(movie) && !info.is_null() && (*info).yw == w.yw && (*info).cw == w.cw {
            w.game = info;
            place(w);
            register(movie, &mut w.inner);
            return;
        }
        register(movie, info);
    }
}

const MENU_LEFT: u8 = 1;
static SIDES_COST: AtomicUsize = AtomicUsize::new(0);
const MENU_CENTER: u8 = 2;

unsafe fn soft_sides(w: &Wide) {
    unsafe {
        const COLS: usize = 32; const ROWS: usize = 20;
        let g = &*w.game;
        let f = w.inner.current as usize;
        if f >= FRAMES { return; }
        for p in 0..3 {
            let plane = &g.plane[f][p];
            let (width, height, full) = if p > 0 { (w.real_cw as usize, g.ch as usize, w.cw as usize) } else { (w.real_yw as usize, g.yh as usize, w.yw as usize) };
            let left = w.left(p) as usize;
            if plane.data.is_null() || (plane.pitch as usize) < full || width < COLS * 8 || height < ROWS * 8 { continue; }
            let mut grid = [[0i16; COLS]; ROWS];
            for (r, line) in grid.iter_mut().enumerate() { for (c, cell) in line.iter_mut().enumerate() {
                let mut sum = 0;
                for a in 0..6 { for b in 0..6 {
                    let y = (r * 6 + a) * height / (ROWS * 6); let x = (c * 6 + b) * width / (COLS * 6);
                    sum += *plane.data.add(y * plane.pitch as usize + left + x) as i32;
                } }
                *cell = (sum * 64 / 36) as i16;
            } }
            for _ in 0..2 {
                let old = grid;
                for r in 0..ROWS { for c in 0..COLS {
                    let (u, d, l, e) = (r.saturating_sub(1), (r + 1).min(ROWS - 1), c.saturating_sub(1), (c + 1).min(COLS - 1));
                    let o = |a: usize, b: usize| old[a][b] as i32;
                    grid[r][c] = ((o(r, c) * 4 + (o(u, c) + o(d, c) + o(r, l) + o(r, e)) * 2 + o(u, l) + o(u, e) + o(d, l) + o(d, e)) / 16) as i16;
                } }
            }
            let zero = if p > 0 { 128 * 256 } else { 0 };
            let cell = width / COLS;
            for y in 0..height {
                let row = plane.data.add(y * plane.pitch as usize);
                let at = (y * ROWS * 256 / height) as i32 - 128;
                let (r, v) = if at < 0 { (0, 0) } else { ((at >> 8) as usize, at & 255) };
                let below = (r + 1).min(ROWS - 1);
                let mut line = [0i32; COLS];
                for c in 0..COLS { line[c] = (grid[r][c] as i32 * (256 - v) + grid[below][c] as i32 * v) >> 6; }
                for side in 0..2 {
                    let room = if side == 0 { left } else { full - left - width };
                    let (mut from, mut c) = (0, 0);
                    let shade = |c: usize| {
                        let away = c.min(COLS - 1);
                        let value = line[if side == 0 { away } else { COLS - 1 - away }];
                        let keep = 205 - 141 * ((c * cell).min(room) as i32) / room.max(1) as i32;
                        zero + (((value - zero) * keep) >> 8)
                    };
                    while from < room {
                        let (a, b) = (shade(c), shade(c + 1));
                        let count = cell.min(room - from);
                        let step = (b - a) * 256 / cell as i32;
                        let mut value = a * 256;
                        for i in 0..count {
                            let noise = (((from + i) * 7 + y * 13) & 15) as i32 * 4096;
                            let out = ((value + noise) >> 16).clamp(0, 255) as u8;
                            *row.add(if side == 0 { left - 1 - from - i } else { left + width + from + i }) = out;
                            value += step;
                        }
                        from += count; c += 1;
                    }
                }
            }
        }
    }
}

unsafe fn blacken(w: &Wide) {
    unsafe {
        if w.style != 0 { soft_sides(w); return; }
        let g = &*w.game;
        for f in 0..(g.total.clamp(0, FRAMES as i32) as usize) { for p in 0..3 {
            let plane = &g.plane[f][p];
            let (pad, width, height) = if p > 0 { (w.cpad, w.real_cw, g.ch) } else { (w.ypad, w.real_yw, g.yh) };
            if plane.data.is_null() || plane.pitch < width + 2 * pad { continue; }
            for y in 0..height as usize {
                let row = plane.data.add(y * plane.pitch as usize);
                memset(row as H, if p > 0 { 128 } else { 0 }, pad as usize);
                memset(row.add((pad + width) as usize) as H, if p > 0 { 128 } else { 0 }, pad as usize);
            }
        } }
    }
}

unsafe extern "system" fn on_doframe(movie: *mut u32) -> i32 {
    unsafe {
        let run: unsafe extern "system" fn(*mut u32) -> i32 = core::mem::transmute(BINK[3]);
        let Some(w) = wide_of(movie) else { return run(movie) };
        if w.game.is_null() { return run(movie); }
        place(w);
        let result = run(movie);
        let began = core::arch::x86_64::_rdtsc();
        blacken(w);
        SIDES_COST.fetch_add((core::arch::x86_64::_rdtsc() - began) as usize, Relaxed);
        (*w.game).current = w.inner.current;
        result
    }
}

unsafe extern "system" fn on_goto(movie: *mut u32, frame: u32, flags: i32) {
    unsafe {
        let go: unsafe extern "system" fn(*mut u32, u32, i32) = core::mem::transmute(BINK[4]);
        let Some(w) = wide_of(movie) else { go(movie, frame, flags); return };
        if w.game.is_null() { go(movie, frame, flags); return; }
        place(w);
        go(movie, frame, flags);
        blacken(w);
        (*w.game).current = w.inner.current;
    }
}

unsafe fn watch_movies(slots: [usize; IMPORTS]) -> bool {
    unsafe {
        let ours: [usize; IMPORTS] = [on_info as *const () as usize, on_register as *const () as usize, on_close as *const () as usize,
            on_doframe as *const () as usize, on_goto as *const () as usize, on_open as *const () as usize];
        let mut file = [0u16; 13];
        for (i, c) in b"bink2w64.dll\0".iter().enumerate() { file[i] = *c as u16; }
        let library = GetModuleHandleW(file.as_ptr());
        for i in 0..IMPORTS {
            BINK[i] = if library.is_null() { 0 } else { GetProcAddress(library, IMPORT_NAMES[i].as_ptr()) as usize };
            let mut now = 0usize;
            if BINK[i] == 0 || !peek(slots[i], &mut now as *mut usize as *mut u8, 8) || now != BINK[i] {
                let mut l = Line::new();
                l.put(b"The movie library is not where it should be ("); l.put(&IMPORT_NAMES[i][..IMPORT_NAMES[i].len() - 1]); l.put(b"). Movies are unchanged.");
                l.write();
                return false;
            }
        }
        for i in 0..IMPORTS {
            let (mut old, mut unused) = (0, 0);
            if VirtualProtect(slots[i] as H, 8, 4, &mut old) == 0 { Line::new().fail(); return false; }
            write_volatile(slots[i] as *mut usize, ours[i]);
            VirtualProtect(slots[i] as H, 8, old, &mut unused);
        }
        let mut l = Line::new(); l.put(b"Movies are watched."); l.write();
        true
    }
}
impl Line { unsafe fn fail(mut self) { unsafe { self.put(b"The import table is locked. Movies are unchanged."); self.write(); } } }
