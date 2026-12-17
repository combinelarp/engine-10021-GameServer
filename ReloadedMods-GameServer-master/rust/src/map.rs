// Minimal Anvil (.mca) block lookup for grenade collision.
use std::collections::HashMap;
use std::fs;

static mut CHUNKS: Option<HashMap<(i32, i32), Vec<u8>>> = None;

#[link(name = "z")]
extern "C" {
    fn uncompress(
        dest: *mut u8,
        dest_len: *mut usize,
        source: *const u8,
        source_len: usize,
    ) -> i32;
}

fn zlib_decompress(data: &[u8]) -> Option<Vec<u8>> {
    for &cap in &[1usize << 20, 4 << 20, 16 << 20] {
        let mut out = vec![0u8; cap];
        let mut out_len = cap;
        let rc = unsafe {
            uncompress(
                out.as_mut_ptr(),
                &mut out_len,
                data.as_ptr(),
                data.len(),
            )
        };
        if rc == 0 {
            out.truncate(out_len);
            return Some(out);
        }
        if rc != -5 {
            return None;
        }
    }
    None
}

struct Reader<'a> {
    buf: &'a [u8],
    pos: usize,
}

impl<'a> Reader<'a> {
    fn u8(&mut self) -> u8 {
        let v = *self.buf.get(self.pos).unwrap_or(&0);
        self.pos += 1;
        v
    }
    fn u16(&mut self) -> u16 {
        let a = self.u8() as u16;
        let b = self.u8() as u16;
        (a << 8) | b
    }
    fn i32(&mut self) -> i32 {
        let mut v = 0i32;
        for _ in 0..4 {
            v = (v << 8) | self.u8() as i32;
        }
        v
    }
    fn i64(&mut self) -> i64 {
        let mut v = 0i64;
        for _ in 0..8 {
            v = (v << 8) | self.u8() as i64;
        }
        v
    }
    fn f32(&mut self) -> f32 {
        f32::from_bits(self.i32() as u32)
    }
    fn f64(&mut self) -> f64 {
        f64::from_bits(self.i64() as u64)
    }
    fn string(&mut self) -> String {
        let n = self.u16() as usize;
        let end = (self.pos + n).min(self.buf.len());
        let s = String::from_utf8_lossy(&self.buf[self.pos.min(end)..end]).to_string();
        self.pos = end;
        s
    }
    fn skip_payload(&mut self, ty: u8) {
        match ty {
            1 => self.pos += 1,
            2 => self.pos += 2,
            3 => self.pos += 4,
            4 => self.pos += 8,
            5 => self.pos += 4,
            6 => self.pos += 8,
            7 => {
                let n = self.i32().max(0) as usize;
                self.pos += n;
            }
            8 => {
                let n = self.u16() as usize;
                self.pos += n;
            }
            9 => {
                let et = self.u8();
                let n = self.i32().max(0);
                for _ in 0..n {
                    self.skip_payload(et);
                }
            }
            10 => loop {
                let t = self.u8();
                if t == 0 {
                    break;
                }
                self.string();
                self.skip_payload(t);
            },
            11 => {
                let n = self.i32().max(0) as usize;
                self.pos += n * 4;
            }
            12 => {
                let n = self.i32().max(0) as usize;
                self.pos += n * 8;
            }
            _ => {}
        }
        if self.pos > self.buf.len() {
            self.pos = self.buf.len();
        }
    }
    fn named_tags(&mut self, f: &mut dyn FnMut(&str, u8, &mut Reader<'a>)) {
        loop {
            let t = self.u8();
            if t == 0 || self.pos >= self.buf.len() {
                break;
            }
            let name = self.string();
            if t == 10 {
                // Descend into compound: caller handles via named_tags callback only for direct fields.
                f(&name, t, self);
            } else {
                f(&name, t, self);
            }
        }
    }
}

fn parse_chunk_sections(raw: &[u8]) -> Option<Vec<u8>> {
    let mut r = Reader { buf: raw, pos: 0 };
    let root_ty = r.u8();
    if root_ty != 10 {
        return None;
    }
    r.string(); // root name
    let mut blocks = vec![0u8; 256 * 256];
    find_level(&mut r, &mut blocks);
    Some(blocks)
}

fn find_level(r: &mut Reader, blocks: &mut Vec<u8>) {
    loop {
        let t = r.u8();
        if t == 0 || r.pos >= r.buf.len() {
            return;
        }
        let name = r.string();
        if name == "Level" && t == 10 {
            parse_level(r, blocks);
            return;
        }
        r.skip_payload(t);
    }
}

fn parse_level(r: &mut Reader, blocks: &mut Vec<u8>) {
    loop {
        let t = r.u8();
        if t == 0 || r.pos >= r.buf.len() {
            return;
        }
        let name = r.string();
        if name == "Sections" && t == 9 {
            let et = r.u8();
            let n = r.i32().max(0);
            for _ in 0..n {
                if et == 10 {
                    parse_section(r, blocks);
                } else {
                    r.skip_payload(et);
                }
            }
        } else {
            r.skip_payload(t);
        }
    }
}

fn parse_section(r: &mut Reader, blocks: &mut Vec<u8>) {
    let mut sec_y: i32 = 0;
    let mut sec_blocks: Option<Vec<u8>> = None;
    loop {
        let t = r.u8();
        if t == 0 || r.pos >= r.buf.len() {
            break;
        }
        let name = r.string();
        match (name.as_str(), t) {
            ("Y", 1) => {
                sec_y = r.u8() as i8 as i32;
            }
            ("Blocks", 7) => {
                let n = r.i32().max(0) as usize;
                let end = (r.pos + n).min(r.buf.len());
                sec_blocks = Some(r.buf[r.pos..end].to_vec());
                r.pos = end;
            }
            _ => r.skip_payload(t),
        }
    }
    if let Some(sb) = sec_blocks {
        let base = (sec_y * 16).max(0) as usize * 256;
        for i in 0..4096usize {
            if base + i < blocks.len() {
                blocks[base + i] = sb.get(i).copied().unwrap_or(0);
            }
        }
    }
}

fn load_chunk(folder: &str, cx: i32, cz: i32) -> Option<Vec<u8>> {
    let rx = cx >> 5;
    let rz = cz >> 5;
    let path = format!("{}/r.{}.{}.mca", folder, rx, rz);
    let data = fs::read(&path).ok()?;
    if data.len() < 8 {
        return None;
    }
    let idx = ((cx & 31) + (cz & 31) * 32) as usize;
    let loc = idx * 4;
    if loc + 4 > data.len() {
        return None;
    }
    let off = ((data[loc] as u32) << 24
        | (data[loc + 1] as u32) << 16
        | (data[loc + 2] as u32) << 8
        | data[loc + 3] as u32) as usize;
    let sector = off >> 8;
    if sector == 0 {
        return None;
    }
    let p = sector * 4096;
    if p + 5 > data.len() {
        return None;
    }
    let len = ((data[p] as usize) << 24
        | (data[p + 1] as usize) << 16
        | (data[p + 2] as usize) << 8
        | data[p + 3] as usize) as usize;
    let comp = data[p + 4];
    if len < 1 || p + 4 + len > data.len() {
        return None;
    }
    let payload = &data[p + 5..p + 4 + len];
    let raw = match comp {
        1 | 2 => zlib_decompress(payload)?,
        3 => payload.to_vec(),
        _ => return None,
    };
    parse_chunk_sections(&raw)
}

pub fn block_id(x: i32, y: i32, z: i32) -> u8 {
    if !(0..256).contains(&y) {
        return 0;
    }
    let key = (x >> 4, z >> 4);
    unsafe {
        if CHUNKS.is_none() {
            CHUNKS = Some(HashMap::new());
        }
        let map = CHUNKS.as_mut().unwrap();
        if !map.contains_key(&key) {
            let folder = crate::config::global().map_folder.clone();
            let c = load_chunk(&folder, key.0, key.1).unwrap_or_else(|| vec![0u8; 256 * 256]);
            map.insert(key, c);
        }
        let c = map.get(&key).unwrap();
        let idx = ((y as usize) << 8) | (((z & 15) as usize) << 4) | ((x & 15) as usize);
        c.get(idx).copied().unwrap_or(0)
    }
}

pub fn is_solid(x: i32, y: i32, z: i32) -> bool {
    let id = block_id(x, y, z);
    // air, water, lava, flowing variants do not stop throwables
    !matches!(id, 0 | 8 | 9 | 10 | 11)
}

/// Trace from start to end. Returns the hit point if a solid block is hit.
pub fn ray_trace_blocks(start: [f32; 3], end: [f32; 3]) -> Option<[f32; 3]> {
    let dx = end[0] - start[0];
    let dy = end[1] - start[1];
    let dz = end[2] - start[2];
    let len = (dx * dx + dy * dy + dz * dz).sqrt();
    if len <= 0.0001 {
        return None;
    }
    let steps = ((len / 0.05).ceil() as i32).max(1);
    for i in 0..=steps {
        let t = i as f32 / steps as f32;
        let px = start[0] + dx * t;
        let py = start[1] + dy * t;
        let pz = start[2] + dz * t;
        if is_solid(px.floor() as i32, py.floor() as i32, pz.floor() as i32) {
            return Some([px, py, pz]);
        }
    }
    None
}

