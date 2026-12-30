const PAGE_MAIN: (&[u8], u32, u64) = (b"ui/lui/advancedvideo.lua", 17_914, 0x165F_DDC9_C361_8AFA);
const PAGE_PAUSE: (&[u8], u32, u64) = (b"ui/lui/sp_hud/ingameadvancedvideo.lua", 15_452, 0x2489_CACF_5E31_F95B);
const PAGE_SWAPS: [(usize, u32, u32); 8] = [
    (0x202C, 0x3900_3F00, 0x38FF_FF00), (0x2074, 0x5406_0403, 0x3200_9403), (0x2108, 0x3200_3D09, 0x3412_0009),
    (0x0FF0, 0x3900_0700, 0x38FF_FF00), (0x0FFC, 0x9220_1910, 0x9220_1510),
    (0x16F8, 0x3900_0E00, 0x38FF_FF00), (0x1704, 0x9204_0D02, 0x9204_0802),
    (0x33D0, 0x776F_6873, 0x6564_6968),
];
const PAGE_DIRECT: (usize, u32, u32) = (0x20FC, 0x3200_3B06, 0x3200_3D06);
const LIST_COUNT: (usize, u32) = (0x27F4, 148);
const LIST_END: usize = 0x3360;
const LAST_COUNT: (usize, u32) = (0x342C, 5);
const LAST_END: usize = 0x348B;
const PARTS: (usize, usize) = (0xE74, 0x3493);
const PAUSE_COUNT: (usize, u32) = (0xBCC, 6);
const PAUSE_END: usize = 0xC46;
const PAUSE_PARTS: (usize, usize) = (0xC4E, 0x2BD0);
const STEPS: [u8; 8] = [3, 0, 0, 0x20, 0x42, 0, 0, 0];
const _: () = assert!(FOV_TOP - FOV_STOCK == 40.0);

static PAGE_SEEN: [AtomicUsize; 2] = [AtomicUsize::new(0), AtomicUsize::new(0)];
const PAGE_KEYS: [u64; 2] = [PAGE_MAIN.1 as u64 | 2 << 32, PAGE_PAUSE.1 as u64 | 2 << 32];

struct Page { entry: usize, ours: usize, size: u32, bad: bool }
struct Pages { main: Page, pause: Page, original: *mut u8, told: u32, direct: bool }

struct Out { at: *mut u8, used: usize }
impl Out {
    unsafe fn add(&mut self, from: *const u8, count: usize) { unsafe { for i in 0..count { *self.at.add(self.used + i) = *from.add(i); } self.used += count; } }
    unsafe fn piece(&mut self, from: *const u8, first: usize, end: usize) { unsafe { self.add(from.add(first), end - first); } }
}
unsafe fn raise(copy: *mut u8, place: (usize, u32), more: u32) -> bool {
    unsafe {
        let p = copy.add(place.0) as *mut u32;
        if p.read_unaligned() != place.1 { return false; }
        p.write_unaligned(place.1 + more);
        true
    }
}
unsafe fn page_copy(entry: usize, page: (&[u8], u32, u64)) -> *mut u8 {
    unsafe {
        let n = page.1 as usize;
        let copy = VirtualAlloc(null_mut(), n, 0x3000, 4) as *mut u8;
        if copy.is_null() { return copy; }
        let mut sum = 0xCBF2_9CE4_8422_2325u64;
        if peek(word(entry + 16), copy, n) { for i in 0..n { sum = (sum ^ *copy.add(i) as u64).wrapping_mul(0x100_0000_01B3); } }
        if sum != page.2 { VirtualFree(copy as H, 0, 0x8000); return null_mut(); }
        copy
    }
}
unsafe fn page_put(page: &mut Page, name: &[u8]) {
    unsafe {
        let head = [page.size as u64 | 2 << 32, page.ours as u64];
        let good = poke(page.entry + 8, head.as_ptr() as *const u8, 16);
        let mut l = Line::new(); l.put(b"Menu "); l.put(name);
        l.put(if good { b" shows the field of view." } else { b" could not be changed." });
        l.write();
        page.bad = !good;
    }
}

impl Pages {
    const fn new() -> Pages {
        const NONE: Page = Page { entry: 0, ours: 0, size: 0, bad: false };
        Pages { main: NONE, pause: NONE, original: null_mut(), told: 0, direct: false }
    }
    fn wanted(&self) -> bool { (self.main.entry == 0 && !self.main.bad) || (self.pause.entry == 0 && !self.pause.bad) }
    unsafe fn seen(&mut self, at: usize, value: u64) {
        unsafe {
            if value == PAGE_KEYS[0] && self.main.entry == 0 && is_text(word(at - 8), PAGE_MAIN.0) { self.main.entry = at - 8; }
            if value == PAGE_KEYS[1] && self.pause.entry == 0 && is_text(word(at - 8), PAGE_PAUSE.0) { self.pause.entry = at - 8; }
        }
    }
    unsafe fn seen_elsewhere(&mut self) {
        unsafe { for i in 0..2 { let at = PAGE_SEEN[i].swap(0, AcqRel); if at != 0 { self.seen(at, PAGE_KEYS[i]); } } }
    }
    unsafe fn refuse(&mut self, name: &[u8]) {
        unsafe {
            self.main.bad = true; self.pause.bad = true;
            let mut l = Line::new(); l.put(b"Menu "); l.put(name); l.put(b" is not the expected one. The menus are unchanged."); l.write();
        }
    }
    unsafe fn build_main(&mut self, direct: bool) -> bool {
        unsafe {
            let copy = page_copy(self.main.entry, PAGE_MAIN);
            if copy.is_null() { return false; }
            for (place, old, new) in PAGE_SWAPS.iter().chain(if direct { Some(&PAGE_DIRECT) } else { None }) {
                let p = copy.add(*place) as *mut u32;
                if p.read_unaligned() != *old { return false; }
                p.write_unaligned(*new);
            }
            if !raise(copy, LIST_COUNT, 4) { return false; }
            let size = PAGE_MAIN.1 as usize;
            let mut out = Out { at: VirtualAlloc(null_mut(), size + STEPS.len(), 0x3000, 4) as *mut u8, used: 0 };
            if out.at.is_null() { return false; }
            out.piece(copy, 0, LIST_END); out.add(STEPS.as_ptr(), STEPS.len()); out.piece(copy, LIST_END, size);
            self.original = copy; self.direct = direct;
            self.main.ours = out.at as usize; self.main.size = out.used as u32;
            true
        }
    }
    unsafe fn build_pause(&mut self) -> bool {
        unsafe {
            let copy = page_copy(self.pause.entry, PAGE_PAUSE);
            if copy.is_null() { return false; }
            let (main, size, zero) = (self.original, PAGE_PAUSE.1 as usize, [0u8; 2]);
            if !raise(copy, PAUSE_COUNT, 2) || !raise(main, LAST_COUNT, 1) { return false; }
            let mut out = Out { at: VirtualAlloc(null_mut(), size + PAGE_MAIN.1 as usize, 0x3000, 4) as *mut u8, used: 0 };
            if out.at.is_null() { return false; }
            out.piece(copy, 0, PAUSE_END); out.add(zero.as_ptr(), 2); out.piece(copy, PAUSE_END, PAUSE_PARTS.0);
            out.piece(main, PARTS.0, LIST_END); out.add(STEPS.as_ptr(), STEPS.len()); out.piece(main, LIST_END, LAST_END);
            out.add(zero.as_ptr(), 1); out.piece(main, LAST_END, PARTS.1);
            out.piece(copy, PAUSE_PARTS.1, size);
            VirtualFree(copy as H, 0, 0x8000);
            self.pause.ours = out.at as usize; self.pause.size = out.used as u32;
            true
        }
    }
    unsafe fn tick(&mut self, direct: bool) {
        unsafe {
            if self.main.bad || self.main.entry == 0 { return; }
            if self.main.ours == 0 {
                if !self.build_main(direct) { self.refuse(b"advancedvideo"); return; }
                page_put(&mut self.main, b"advancedvideo");
            }
            if self.pause.entry != 0 && self.pause.ours == 0 && !self.pause.bad {
                if self.build_pause() { page_put(&mut self.pause, b"ingameadvancedvideo"); }
                else { self.pause.bad = true; let mut l = Line::new(); l.put(b"Menu ingameadvancedvideo is not the expected one, unchanged."); l.write(); }
            }
            for (page, about) in [(&mut self.main, PAGE_MAIN), (&mut self.pause, PAGE_PAUSE)] {
                if page.bad || page.entry == 0 || page.ours == 0 || word(page.entry + 16) == page.ours { continue; }
                if word(page.entry + 8) == (about.1 as usize | 2 << 32) && is_text(word(page.entry), about.0) {
                    let copy = page_copy(page.entry, about);
                    if copy.is_null() { page.bad = true; continue; }
                    VirtualFree(copy as H, 0, 0x8000);
                    self.told += 1;
                    if self.told > 20 { poke(page.entry + 8, [page.size as u64 | 2 << 32, page.ours as u64].as_ptr() as *const u8, 16); } else { page_put(page, about.0); }
                } else { page.entry = 0; }
            }
        }
    }
}
