use std::ffi::CString;
use std::os::raw::{c_char, c_int, c_void};

type ConnectCb = extern "C" fn(u64);
type DisconnectCb = extern "C" fn(u64);
type PacketCb = extern "C" fn(u64, *const u8, usize, c_int);

extern "C" {
    fn rak_create(ip: *const c_char, port: u16, max_players: c_int) -> *mut c_void;
    fn rak_destroy(h: *mut c_void);
    fn rak_set_callbacks(h: *mut c_void, c: ConnectCb, d: DisconnectCb, p: PacketCb);
    fn rak_tick(h: *mut c_void);
    fn rak_send(h: *mut c_void, sid: u64, data: *const u8, len: usize, ordered: c_int);
    fn rak_disconnect(h: *mut c_void, sid: u64);
}

static mut HANDLE: *mut c_void = std::ptr::null_mut();

extern "C" fn on_connect(sid: u64) {
    crate::log::info(&format!("[New Connection] session id -> {}", sid));
}

extern "C" fn on_disconnect(sid: u64) {
    crate::mobile::on_disconnect(sid);
    crate::log::info(&format!("[Disconnected] session id -> {}", sid));
}

extern "C" fn on_packet(sid: u64, data: *const u8, len: usize, mobile: c_int) {
    if mobile == 0 || data.is_null() || len == 0 {
        return;
    }
    let slice = unsafe { std::slice::from_raw_parts(data, len) };
    crate::mobile::handle_packet(sid, slice);
}

pub fn init(ip: &str, port: u16, max_players: i32) -> bool {
    let cip = CString::new(ip).unwrap_or_else(|_| CString::new("0.0.0.0").unwrap());
    unsafe {
        let h = rak_create(cip.as_ptr(), port, max_players as c_int);
        if h.is_null() {
            return false;
        }
        HANDLE = h;
        rak_set_callbacks(h, on_connect, on_disconnect, on_packet);
        true
    }
}

pub fn tick() {
    unsafe {
        if !HANDLE.is_null() {
            rak_tick(HANDLE);
        }
    }
}

pub fn send(sid: u64, data: &[u8], ordered: bool) {
    if data.is_empty() {
        return;
    }
    unsafe {
        if !HANDLE.is_null() {
            rak_send(HANDLE, sid, data.as_ptr(), data.len(), if ordered { 1 } else { 0 });
        }
    }
}

pub fn disconnect(sid: u64) {
    unsafe {
        if !HANDLE.is_null() {
            rak_disconnect(HANDLE, sid);
        }
    }
}
