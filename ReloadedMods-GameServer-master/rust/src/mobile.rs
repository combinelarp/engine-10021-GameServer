#![allow(unsafe_op_in_unsafe_fn)]
use serde_json::{json, Value};
use std::collections::{HashMap, HashSet, VecDeque};
use std::collections::BTreeMap;

pub const DB_SUBKEY_PLAYER_DATA: i32 = 1;
pub const DB_GAME_TYPE: &str = "mobilegame";

pub const ID_LOGIN: u8 = 0x01;
pub const ID_POSITION: u8 = 0x07;
pub const ID_PLAYER_ACTION: u8 = 0x0a;
pub const ID_ANIMATE: u8 = 0x06;
pub const ID_BLOCK_BREAK: u8 = 0x14;
pub const ID_BLOCK_ABORT: u8 = 0x15;
pub const ID_BLOCK_FINISH: u8 = 0x16;
pub const ID_BLOCK_PLACE: u8 = 0x17;
pub const ID_CHAT: u8 = 0x18;
pub const ID_BLOCK_UPDATE: u8 = 0x04;
pub const ID_PLAYER_SPAWN: u8 = 0x0c;
pub const ID_POSITION_UPDATE: u8 = 0x08;
pub const ID_CHAT_S2C: u8 = 0x1b;
pub const ID_PING_C2S: u8 = 0x1d;
pub const ID_LOGIN_SUCC: u8 = 34;
pub const ID_CHAT_NOTIFICATION: u8 = 0x27;

impl Default for Peer {
    fn default() -> Self {
        Peer {
            name: String::new(),
            open_id: String::new(),
            entity_id: 0,
            platform_user_id: 0,
            modern2018: false,
            has_position: false,
            x: 0.0,
            y: 0.0,
            z: 0.0,
            yaw: 0.0,
            pitch: 0.0,
            introduced_to: HashSet::new(),
            has_break_pos: false,
            break_x: 0,
            break_y: 0,
            break_z: 0,
            team_id: 0,
            vehicle_id: 0,
            money: 0,
            in_currency_notify: false,
            diamonds: 0,
            golds: 0,
            inv_item: [0; 36],
            inv_count: [0; 36],
            inv_clip: [0; 36],
            inv_total: [0; 36],
            held_item: 0,
            shop_sent: false,
            face_id: 0,
            hair_id: 0,
            tops_id: 0,
            pants_id: 0,
            shoes_id: 0,
            glasses_id: 0,
            scarf_id: 0,
            wing_id: 0,
            hat_id: 0,
            decorate_hat_id: 0,
            arm_id: 0,
            tail_id: 0,
            extra_wing_id: 0,
            foot_halo_id: 0,
            back_effect_id: 0,
            crown_id: 0,
            head_effect_id: 0,
            bag_id: 0,
            skin_r: 1.0,
            skin_g: 1.0,
            skin_b: 1.0,
            skin_a: 1.0,
            health: 20.0,
            air: 300,
            food_level: 20,
            food_saturation: 5.0,
            food_exhaustion: 0.0,
            food_timer: 0,
            food_last_ms: 0,
            on_ground: true,
            sprinting: false,
        }
    }
}

pub const POS_SCALE: f32 = 32.0;
pub const ANGLE_SCALE: f32 = 1.40625;

#[derive(Clone)]
pub struct Peer {
    pub name: String,
    pub open_id: String,
    pub entity_id: i32,
    pub platform_user_id: u64,
    pub modern2018: bool,
    pub has_position: bool,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub yaw: f32,
    pub pitch: f32,
    pub introduced_to: HashSet<u64>,
    pub has_break_pos: bool,
    pub break_x: i32,
    pub break_y: i32,
    pub break_z: i32,
    pub team_id: i32,
    pub vehicle_id: i32,
    pub money: i64,
    pub in_currency_notify: bool,
    pub diamonds: i64,
    pub golds: i64,
    pub inv_item: [i32; 36],
    pub inv_count: [i32; 36],
    pub inv_clip: [i32; 36],
    pub inv_total: [i32; 36],
    pub held_item: i32,
    pub shop_sent: bool,
    pub face_id: i32,
    pub hair_id: i32,
    pub tops_id: i32,
    pub pants_id: i32,
    pub shoes_id: i32,
    pub glasses_id: i32,
    pub scarf_id: i32,
    pub wing_id: i32,
    pub hat_id: i32,
    pub decorate_hat_id: i32,
    pub arm_id: i32,
    pub tail_id: i32,
    pub extra_wing_id: i32,
    pub foot_halo_id: i32,
    pub back_effect_id: i32,
    pub crown_id: i32,
    pub head_effect_id: i32,
    pub bag_id: i32,
    pub skin_r: f32,
    pub skin_g: f32,
    pub skin_b: f32,
    pub skin_a: f32,
    pub health: f32,
    pub air: i32,
    pub food_level: i32,
    pub food_saturation: f32,
    pub food_exhaustion: f32,
    pub food_timer: i32,
    pub food_last_ms: u64,
    pub on_ground: bool,
    pub sprinting: bool,
}

#[derive(Clone, Default)]
pub struct Good {
    pub unique_id: i32,
    pub index: i32,
    pub item_id: i32,
    pub item_meta: i32,
    pub item_num: i32,
    pub coin_id: i32,
    pub blockymods_price: i32,
    pub blockman_price: i32,
    pub limit: i32,
    pub icon: String,
    pub desc: String,
}

#[derive(Clone, Default)]
pub struct GoodsGroup {
    pub index: i32,
    pub category: i32,
    pub icon: String,
    pub name: String,
    pub goods: Vec<Good>,
}

#[derive(Clone, Default)]
pub struct RespawnGood {
    pub unique_id: i32,
    pub index: i32,
    pub time: i32,
    pub coin_id: i32,
    pub blockymods_price: i32,
    pub blockman_price: i32,
    pub times: i32,
}

#[derive(Clone, Default)]
pub struct ScriptedBlock {
    pub x: i32,
    pub y: i32,
    pub z: i32,
    pub id: i32,
    pub meta: i32,
}

#[derive(Clone, Default)]
pub struct MerchantSpawn {
    pub entity_id: i32,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub yaw: f32,
    pub name: String,
}

#[derive(Clone, Default)]
pub struct EntitySpawn {
    pub entity_id: i32,
    pub ty: i32,
    pub param: i32,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub yaw: f32,
    pub name: String,
}

#[derive(Clone, Default)]
pub struct ActiveGrenade {
    pub entity_id: i32,
    pub item_id: i32,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub vx: f32,
    pub vy: f32,
    pub vz: f32,
    pub created_ms: u64,
    pub last_ms: u64,
    pub active: bool,
}

#[derive(Clone, Default)]
pub struct Vehicle {
    pub entity_id: i32,
    pub car_id: i32,
    pub owner_sid: u64,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub yaw: f32,
    pub locked: bool,
}

#[derive(Clone, Default)]
pub struct ChestItem {
    pub slot: i32,
    pub id: i32,
    pub num: i32,
    pub meta: i32,
}

pub struct MobileProtocol {
    pub peers: HashMap<u64, Peer>,
    pub gun_max_bullet: HashMap<i32, i32>,
    pub bullet_capacity: HashMap<i32, i32>,
    pub next_entity_id: i32,
    pub scripted_blocks: Vec<ScriptedBlock>,
    pub merchants: Vec<MerchantSpawn>,
    pub entities: Vec<EntitySpawn>,
    pub next_npc_entity_id: i32,
    pub vehicles: BTreeMap<i32, Vehicle>,
    pub next_vehicle_entity_id: i32,
    pub goods_groups: Vec<GoodsGroup>,
    pub respawn_goods: Vec<RespawnGood>,
    pub next_goods_unique_id: i32,
    pub merchant_commodities: BTreeMap<i32, Vec<GoodsGroup>>,
    pub merchant_commodity_index: BTreeMap<i32, HashMap<u64, i32>>,
    pub open_chests: BTreeMap<String, Vec<ChestItem>>,
    pub grenades: Vec<ActiveGrenade>,
}

static mut MP_PTR: *mut MobileProtocol = std::ptr::null_mut();

pub fn set_instance(p: *mut MobileProtocol) {
    unsafe {
        MP_PTR = p;
    }
}

pub fn mp() -> *mut MobileProtocol {
    unsafe { MP_PTR }
}

pub fn on_disconnect(sid: u64) {
    unsafe {
        MobileProtocol::on_disconnect(sid);
    }
}

pub fn handle_packet(sid: u64, data: &[u8]) {
    unsafe {
        MobileProtocol::handle_packet(sid, data);
    }
}

impl MobileProtocol {
    pub fn new() -> Self {
        MobileProtocol {
            peers: HashMap::new(),
            gun_max_bullet: HashMap::new(),
            bullet_capacity: HashMap::new(),
            next_entity_id: 1,
            scripted_blocks: Vec::new(),
            merchants: Vec::new(),
            entities: Vec::new(),
            next_npc_entity_id: 100000,
            vehicles: BTreeMap::new(),
            next_vehicle_entity_id: 50000,
            goods_groups: Vec::new(),
            respawn_goods: Vec::new(),
            next_goods_unique_id: 1,
            merchant_commodities: BTreeMap::new(),
            merchant_commodity_index: BTreeMap::new(),
            open_chests: BTreeMap::new(),
            grenades: Vec::new(),
        }
    }
}

// ---------------------------------------------------------------------------
// varint / string helpers
// ---------------------------------------------------------------------------
pub fn put_uvarint(out: &mut Vec<u8>, mut value: u32) {
    loop {
        let b = (value & 0x7f) as u8;
        value >>= 7;
        if value != 0 {
            out.push(b | 0x80);
        } else {
            out.push(b);
            break;
        }
    }
}

pub fn put_svarint(out: &mut Vec<u8>, value: i32) {
    let zigzag = ((value as u32) << 1) ^ ((value >> 31) as u32);
    put_uvarint(out, zigzag);
}

pub fn put_uvarint64(out: &mut Vec<u8>, mut value: u64) {
    loop {
        let b = (value & 0x7f) as u8;
        value >>= 7;
        if value != 0 {
            out.push(b | 0x80);
        } else {
            out.push(b);
            break;
        }
    }
}

pub fn put_svarint64(out: &mut Vec<u8>, value: i64) {
    let zigzag = ((value as u64) << 1) ^ ((value >> 63) as u64);
    put_uvarint64(out, zigzag);
}

pub fn put_float(out: &mut Vec<u8>, value: f32) {
    out.extend_from_slice(&value.to_le_bytes());
}

pub fn put_string(out: &mut Vec<u8>, text: &str) {
    put_uvarint(out, (text.len() as u32) * 2);
    out.extend_from_slice(text.as_bytes());
}

pub fn get_uvarint(data: &[u8], offset: &mut usize) -> Option<u32> {
    let mut value: u32 = 0;
    let mut shift = 0;
    while *offset < data.len() {
        let b = data[*offset];
        *offset += 1;
        value |= ((b & 0x7f) as u32) << shift;
        if (b & 0x80) == 0 {
            return Some(value);
        }
        shift += 7;
        if shift > 28 {
            return None;
        }
    }
    None
}

pub fn get_svarint(data: &[u8], offset: &mut usize) -> Option<i32> {
    let zigzag = get_uvarint(data, offset)?;
    Some(((zigzag >> 1) as i32) ^ -((zigzag & 1) as i32))
}

pub fn get_uvarint64(data: &[u8], offset: &mut usize) -> Option<u64> {
    let mut value: u64 = 0;
    let mut shift = 0;
    while *offset < data.len() && shift < 64 {
        let b = data[*offset];
        *offset += 1;
        value |= ((b & 0x7f) as u64) << shift;
        if (b & 0x80) == 0 {
            return Some(value);
        }
        shift += 7;
    }
    None
}

pub fn unzigzag64(raw: u64) -> i64 {
    ((raw >> 1) as i64) ^ -((raw & 1) as i64)
}

pub fn get_string(data: &[u8], offset: &mut usize) -> Option<String> {
    let raw_len = get_uvarint(data, offset)?;
    let len = (raw_len >> 1) as usize;
    if *offset + len > data.len() {
        return None;
    }
    let s = String::from_utf8_lossy(&data[*offset..*offset + len]).to_string();
    *offset += len;
    Some(s)
}

pub fn hex_dump(data: &[u8]) -> String {
    if data.is_empty() {
        return "(empty)".to_string();
    }
    data.iter()
        .map(|b| format!("{:02x}", b))
        .collect::<Vec<_>>()
        .join(" ")
}

fn convert_color_markers(input: &str) -> String {
    let bytes = input.as_bytes();
    let mut out = String::with_capacity(input.len());
    let mut i = 0;
    while i < bytes.len() {
        if i + 2 < bytes.len() && bytes[i] == 0xE2 && bytes[i + 1] == 0x96 {
            let third = bytes[i + 2];
            if third == 0xA2 {
                i += 3;
                if i + 8 <= bytes.len() {
                    let hex = &input[i..i + 8];
                    if hex.chars().all(|c| c.is_ascii_hexdigit()) {
                        out.push('^');
                        out.push_str(&hex[2..8]);
                        i += 8;
                        continue;
                    }
                }
                continue;
            }
            if third == 0xA5 {
                i += 3;
                continue;
            }
        }
        let ch = input[i..].chars().next().unwrap();
        out.push(ch);
        i += ch.len_utf8();
    }
    out
}

// ---------------------------------------------------------------------------
// player data persistence
// ---------------------------------------------------------------------------
pub fn serialize_player_data(p: &Peer) -> String {
    let mut inv = Vec::new();
    for s in 0..36 {
        if p.inv_item[s] != 0 && p.inv_count[s] > 0 {
            inv.push(json!([s as i32, p.inv_item[s], p.inv_count[s]]));
        }
    }
    json!({
        "money": p.money,
        "diamonds": p.diamonds,
        "golds": p.golds,
        "inv": inv,
    })
    .to_string()
}

pub fn deserialize_player_data(s: &str, p: &mut Peer) -> bool {
    for i in 0..36 {
        p.inv_item[i] = 0;
        p.inv_count[i] = 0;
        p.inv_clip[i] = 0;
        p.inv_total[i] = 0;
    }
    let Ok(v) = serde_json::from_str::<Value>(s) else {
        return false;
    };
    p.money = v.get("money").and_then(|x| x.as_i64()).unwrap_or(0);
    p.diamonds = v.get("diamonds").and_then(|x| x.as_i64()).unwrap_or(0);
    p.golds = v.get("golds").and_then(|x| x.as_i64()).unwrap_or(0);
    if let Some(inv) = v.get("inv").and_then(|x| x.as_array()) {
        for e in inv {
            let Some(a) = e.as_array() else { continue };
            if a.len() < 3 {
                continue;
            }
            let slot = a[0].as_i64().unwrap_or(-1);
            let id = a[1].as_i64().unwrap_or(0) as i32;
            let count = a[2].as_i64().unwrap_or(0) as i32;
            if (0..36).contains(&slot) && id != 0 && count > 0 {
                let slot = slot as usize;
                p.inv_item[slot] = id;
                p.inv_count[slot] = count;
                p.inv_clip[slot] = 0;
                p.inv_total[slot] = 0;
            }
        }
    }
    true
}

pub fn try_pay(peer: &mut Peer, _coin_id: i32, price: i32) -> (bool, bool) {
    if price <= 0 {
        return (true, false);
    }
    if peer.diamonds >= price as i64 {
        peer.diamonds -= price as i64;
        return (true, true);
    }
    if peer.money >= price as i64 {
        peer.money -= price as i64;
        return (true, false);
    }
    (false, true)
}

// ---------------------------------------------------------------------------
// packet builders
// ---------------------------------------------------------------------------
pub fn build_login_response(entity_id: i32, spawn: [i32; 3], names: &[String]) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(ID_LOGIN);
    put_svarint(&mut out, entity_id);
    for v in spawn {
        put_svarint(&mut out, v);
    }
    put_uvarint(&mut out, (names.len() as u32) * 2);
    for n in names {
        put_string(&mut out, n);
    }
    put_uvarint(&mut out, 1);
    out
}

pub fn build_game_info_2018(entity_id: i32, spawn: [i32; 3], game_type: &str) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(ID_LOGIN);
    put_svarint(&mut out, entity_id);
    for v in spawn {
        put_svarint(&mut out, v);
    }
    put_uvarint(&mut out, 0);
    put_uvarint(&mut out, 0);
    put_svarint(&mut out, 0);
    put_string(&mut out, game_type);
    // This field is m_mainInventorySize for the mobile client.
    put_svarint(&mut out, 36);
    put_uvarint(&mut out, 0);
    out.extend(std::iter::repeat(0u8).take(128));
    out
}

pub fn build_user_attr_2018(peer: &Peer) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(0x36);
    put_svarint(&mut out, peer.entity_id);
    for v in [
        peer.face_id,
        peer.hair_id,
        peer.tops_id,
        peer.pants_id,
        peer.shoes_id,
        peer.glasses_id,
        peer.scarf_id,
        peer.wing_id,
        peer.hat_id,
        peer.decorate_hat_id,
        peer.arm_id,
        peer.tail_id,
        peer.extra_wing_id,
        peer.foot_halo_id,
        peer.back_effect_id,
        peer.crown_id,
        peer.bag_id,
        peer.head_effect_id,
    ] {
        put_svarint(&mut out, v);
    }
    put_float(&mut out, peer.skin_r);
    put_float(&mut out, peer.skin_g);
    put_float(&mut out, peer.skin_b);
    put_float(&mut out, peer.skin_a);
    out
}

pub fn build_chat_2018(sender_entity_id: i32, text: &str, sender_name: &str) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(0x1b);
    put_svarint(&mut out, 0);
    put_uvarint(&mut out, 0);
    put_svarint(&mut out, sender_entity_id);
    put_string(&mut out, text);
    put_string(&mut out, sender_name);
    out
}

pub fn build_notification_2018(chat_type: i32, message: &str) -> Vec<u8> {
    let ty = if (1..=3).contains(&chat_type) { chat_type } else { 0 };
    let mut out = Vec::new();
    out.push(0x27);
    put_svarint(&mut out, chat_type);
    put_uvarint(&mut out, 0);
    put_uvarint(&mut out, ty as u32);
    put_svarint(&mut out, 5);
    put_string(&mut out, message);
    out
}

pub fn build_player_spawn(
    entity_id: i32,
    name: &str,
    x: f32,
    y: f32,
    z: f32,
    yaw: f32,
    pitch: f32,
    flag: u8,
) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(ID_PLAYER_SPAWN);
    put_svarint(&mut out, entity_id);
    put_string(&mut out, name);
    put_string(&mut out, "");
    put_svarint(&mut out, (x * POS_SCALE).round() as i32);
    put_svarint(&mut out, (y * POS_SCALE).round() as i32);
    put_svarint(&mut out, (z * POS_SCALE).round() as i32);
    put_svarint(&mut out, (yaw / ANGLE_SCALE).round() as i32);
    put_svarint(&mut out, (pitch / ANGLE_SCALE).round() as i32);
    put_uvarint(&mut out, flag as u32);
    out
}

pub fn build_position_update(
    entity_id: i32,
    x: f32,
    y: f32,
    z: f32,
    yaw: f32,
    pitch: f32,
) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(ID_POSITION_UPDATE);
    put_svarint(&mut out, entity_id);
    put_svarint(&mut out, (x * POS_SCALE).round() as i32);
    put_svarint(&mut out, (y * POS_SCALE).round() as i32);
    put_svarint(&mut out, (z * POS_SCALE).round() as i32);
    put_svarint(&mut out, (yaw / ANGLE_SCALE).round() as i32);
    put_svarint(&mut out, (pitch / ANGLE_SCALE).round() as i32);
    out
}

pub fn build_block_update(x: i32, y: i32, z: i32, block_id: i32, block_data: i32) -> Vec<u8> {
    let mut out = Vec::new();
    out.push(ID_BLOCK_UPDATE);
    put_uvarint(&mut out, 2);
    put_svarint(&mut out, x);
    put_svarint(&mut out, y);
    put_svarint(&mut out, z);
    let packed = (((block_data & 0xF) << 12) | (block_id & 0xFFF)) as u16;
    let zigzag = (packed << 1) ^ (packed >> 15);
    put_uvarint(&mut out, zigzag as u32);
    out
}

pub fn build_spawn_common(
    entity_id: i32,
    ty: i32,
    x: f32,
    y: f32,
    z: f32,
    yaw: f32,
    param: i32,
) -> Vec<u8> {
    let mut pkt = Vec::new();
    pkt.push(0x0b);
    put_svarint(&mut pkt, entity_id);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_float(&mut pkt, x);
    put_float(&mut pkt, y);
    put_float(&mut pkt, z);
    put_float(&mut pkt, 0.0);
    put_float(&mut pkt, 0.0);
    put_float(&mut pkt, 0.0);
    put_float(&mut pkt, 0.0);
    put_float(&mut pkt, yaw);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, ty);
    put_svarint(&mut pkt, param);
    put_uvarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    pkt
}

#[allow(clippy::too_many_arguments)]
pub fn build_spawn_common_full(
    entity_id: i32,
    item_id: i32,
    ty: i32,
    x: f32,
    y: f32,
    z: f32,
    vx: f32,
    vy: f32,
    vz: f32,
    yaw: f32,
    pitch: f32,
    param: i32,
) -> Vec<u8> {
    let mut pkt = Vec::new();
    pkt.push(0x0b);
    put_svarint(&mut pkt, entity_id);
    put_svarint(&mut pkt, item_id);
    put_svarint(&mut pkt, 0);
    put_float(&mut pkt, x);
    put_float(&mut pkt, y);
    put_float(&mut pkt, z);
    put_float(&mut pkt, vx);
    put_float(&mut pkt, vy);
    put_float(&mut pkt, vz);
    put_float(&mut pkt, pitch);
    put_float(&mut pkt, yaw);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, ty);
    put_svarint(&mut pkt, param);
    put_uvarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_svarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    put_uvarint(&mut pkt, 0);
    pkt
}

pub fn build_explosion(size: f32, poss: &[(i32, i32, i32)], pos: [f32; 3], motion: [f32; 3], customsize: f32, smoke: bool) -> Vec<u8> {
    let mut pkt = Vec::new();
    pkt.push(0x2c);
    put_float(&mut pkt, size);
    put_svarint(&mut pkt, poss.len() as i32);
    for (x, y, z) in poss {
        put_svarint(&mut pkt, *x);
        put_svarint(&mut pkt, *y);
        put_svarint(&mut pkt, *z);
    }
    for v in pos {
        put_float(&mut pkt, v);
    }
    for v in motion {
        put_float(&mut pkt, v);
    }
    put_float(&mut pkt, customsize);
    pkt.push(if smoke { 1 } else { 0 });
    pkt
}

pub fn build_update_attribute(
    entity_id: i32,
    health: f32,
    air: i32,
    food_level: i32,
    food_saturation: f32,
) -> Vec<u8> {
    let mut pkt = Vec::new();
    pkt.push(17);
    put_svarint(&mut pkt, entity_id);
    put_float(&mut pkt, health);
    put_svarint(&mut pkt, air);
    put_svarint(&mut pkt, food_level);
    put_float(&mut pkt, food_saturation);
    pkt
}

fn chest_key(x: i32, y: i32, z: i32) -> String {
    format!("{},{},{}", x, y, z)
}

// ---------------------------------------------------------------------------
// core implementation
// ---------------------------------------------------------------------------
impl MobileProtocol {
    pub unsafe fn get_spawn(mp: *mut Self) -> [i32; 3] {
        let cfg = crate::config::global();
        let _ = mp;
        [cfg.spawn_x, cfg.spawn_y, cfg.spawn_z]
    }

    pub unsafe fn send(mp: *mut Self, sid: u64, packet: &[u8], ordered: bool) {
        let _ = mp;
        crate::net::send(sid, packet, ordered);
    }

    pub unsafe fn on_disconnect(sid: u64) {
        let mp = mp();
        if mp.is_null() {
            return;
        }
        MobileProtocol::save_player_data(mp, sid);
        if !(*mp).peers.contains_key(&sid) {
            return;
        }
        let entity_id = (*mp).peers.get(&sid).map(|p| p.entity_id).unwrap_or(0);
        let platform_id = (*mp)
            .peers
            .get(&sid)
            .map(|p| p.platform_user_id)
            .unwrap_or(0);
        let vehicle_id = (*mp).peers.get(&sid).map(|p| p.vehicle_id).unwrap_or(0);

        if platform_id != 0 {
            crate::lua::fire_event_ints("PlayerLogoutEvent", &[platform_id as i64]);
        }

        if entity_id != 0 {
            let mut despawn = Vec::new();
            despawn.push(0x0f);
            put_svarint(&mut despawn, entity_id);
            let sids: Vec<u64> = (*mp)
                .peers
                .iter()
                .filter(|(s, p)| **s != sid && p.entity_id != 0)
                .map(|(s, _)| *s)
                .collect();
            for s in sids {
                MobileProtocol::send(mp, s, &despawn, true);
            }
        }

        if vehicle_id != 0 {
            if let Some(v) = (*mp).vehicles.remove(&vehicle_id) {
                let mut despawn = Vec::new();
                despawn.push(0x0f);
                put_svarint(&mut despawn, v.entity_id);
                let sids: Vec<u64> = (*mp)
                    .peers
                    .iter()
                    .filter(|(s, p)| **s != sid && p.entity_id != 0)
                    .map(|(s, _)| *s)
                    .collect();
                for s in sids {
                    MobileProtocol::send(mp, s, &despawn, true);
                }
            }
        }

        (*mp).peers.remove(&sid);
    }

    pub unsafe fn save_player_data(mp: *mut Self, sid: u64) {
        let Some(peer) = (*mp).peers.get(&sid) else {
            return;
        };
        if peer.entity_id == 0 || peer.platform_user_id == 0 {
            return;
        }
        let data = serialize_player_data(peer);
        let uid = peer.platform_user_id as i64;
        let money = peer.money;
        let diamonds = peer.diamonds;
        if crate::db::set_db_data(DB_GAME_TYPE, uid, DB_SUBKEY_PLAYER_DATA, &data) {
            crate::log::info(&format!(
                "[MobileGame] saved player data for {}: money={} diamonds={}",
                sid, money, diamonds
            ));
        }
    }

    pub unsafe fn load_player_data(mp: *mut Self, sid: u64) -> bool {
        let Some(peer) = (*mp).peers.get(&sid) else {
            return false;
        };
        if peer.platform_user_id == 0 {
            return false;
        }
        let uid = peer.platform_user_id as i64;
        let Some(saved) = crate::db::get_db_data(DB_GAME_TYPE, uid, DB_SUBKEY_PLAYER_DATA) else {
            return false;
        };
        let Some(peer) = (*mp).peers.get_mut(&sid) else {
            return false;
        };
        deserialize_player_data(&saved, peer)
    }

    pub unsafe fn send_init_money(mp: *mut Self, sid: u64) {
        let (d, g) = (*mp)
            .peers
            .get(&sid)
            .map(|p| (p.diamonds.max(0), p.golds.max(0)))
            .unwrap_or((0, 0));
        let mut money = Vec::new();
        money.push(69);
        put_svarint64(&mut money, d);
        put_svarint64(&mut money, g);
        MobileProtocol::send(mp, sid, &money, true);
        crate::log::info(&format!(
            "[MobileGame] -> InitMoney diamonds={} golds={} to {}",
            d, g, sid
        ));
    }

    pub unsafe fn send_diamonds(mp: *mut Self, sid: u64) {
        let Some(p) = (*mp).peers.get(&sid) else { return };
        let d = p.diamonds.max(0);
        let g = p.golds.max(0);
        let mut pkt = Vec::new();
        pkt.push(69);
        put_svarint64(&mut pkt, d);
        put_svarint64(&mut pkt, g);
        MobileProtocol::send(mp, sid, &pkt, true);
        crate::log::info(&format!(
            "[MobileGame] -> diamonds={} golds={} to {}",
            d, g, sid
        ));
    }

    pub unsafe fn send_login_response(mp: *mut Self, sid: u64, names: &[String]) {
        let spawn = MobileProtocol::get_spawn(mp);
        let (entity_id, name) = (*mp)
            .peers
            .get(&sid)
            .map(|p| (p.entity_id, p.name.clone()))
            .unwrap_or((0, String::new()));
        let login = build_login_response(entity_id, spawn, names);
        MobileProtocol::send(mp, sid, &login, true);
        crate::log::info(&format!(
            "[MobileGame] -> login response to {} (entityId={} spawn={},{},{} players={})",
            sid,
            entity_id,
            spawn[0],
            spawn[1],
            spawn[2],
            names.len()
        ));
        let login_succ = vec![ID_LOGIN_SUCC, 0, 0, 0, 0];
        MobileProtocol::send(mp, sid, &login_succ, true);
        crate::log::info(&format!("[MobileGame] -> LoginSuccEvent to {}", sid));
        let _ = name;
    }

    pub unsafe fn broadcast_new_player(mp: *mut Self, new_sid: u64) {
        let spawn = MobileProtocol::get_spawn(mp);
        let Some(p) = (*mp).peers.get(&new_sid).cloned() else { return };
        let x = if p.has_position { p.x.round() as i32 } else { spawn[0] };
        let y = if p.has_position { p.y.round() as i32 } else { spawn[1] };
        let z = if p.has_position { p.z.round() as i32 } else { spawn[2] };
        let yaw = if p.has_position { p.yaw } else { 0.0 };
        let pitch = if p.has_position { p.pitch } else { 0.0 };
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(s, o)| **s != new_sid && o.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        let pkt = build_player_spawn(p.entity_id, &p.name, x as f32, y as f32, z as f32, yaw, pitch, 1);
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
            if let Some(peer) = (*mp).peers.get_mut(&new_sid) {
                peer.introduced_to.insert(s);
            }
            crate::log::info(&format!(
                "[MobileGame] -> spawn of {} (entityId={}) to {}",
                p.name, p.entity_id, s
            ));
        }
    }

    pub unsafe fn notify_new_peer_of_existing_players(mp: *mut Self, new_sid: u64) {
        let spawn = MobileProtocol::get_spawn(mp);
        let others: Vec<(u64, Peer)> = (*mp)
            .peers
            .iter()
            .filter(|(s, o)| **s != new_sid && o.entity_id != 0)
            .map(|(s, o)| (*s, o.clone()))
            .collect();
        for (osid, other) in others {
            let x = if other.has_position { other.x.round() as i32 } else { spawn[0] };
            let y = if other.has_position { other.y.round() as i32 } else { spawn[1] };
            let z = if other.has_position { other.z.round() as i32 } else { spawn[2] };
            let yaw = if other.has_position { other.yaw } else { 0.0 };
            let pitch = if other.has_position { other.pitch } else { 0.0 };
            let pkt = build_player_spawn(
                other.entity_id,
                &other.name,
                x as f32,
                y as f32,
                z as f32,
                yaw,
                pitch,
                1,
            );
            MobileProtocol::send(mp, new_sid, &pkt, true);
            if let Some(o) = (*mp).peers.get_mut(&osid) {
                o.introduced_to.insert(new_sid);
            }
            crate::log::info(&format!(
                "[MobileGame] -> existing player {} (entityId={}) to {}",
                other.name, other.entity_id, new_sid
            ));
        }
    }

    pub unsafe fn handle_packet(sid: u64, data: &[u8]) {
        let mp = mp();
        if mp.is_null() || data.is_empty() {
            return;
        }
        let pid = data[0];
        let body = &data[1..];
        let body_len = body.len();
        match pid {
            ID_LOGIN => {
                if body_len < 34 {
                    MobileProtocol::handle_check_cs_version(mp, sid, body);
                } else {
                    MobileProtocol::handle_login(mp, sid, body);
                }
            }
            0x02 => MobileProtocol::handle_login_2018(mp, sid, body),
            ID_POSITION => MobileProtocol::handle_position(mp, sid, body),
            ID_CHAT => MobileProtocol::handle_chat(mp, sid, body),
            ID_PLAYER_ACTION => MobileProtocol::handle_player_action(mp, sid, body),
            ID_ANIMATE => {}
            0x2c => MobileProtocol::handle_select_role(mp, sid, body),
            0x0d => MobileProtocol::handle_swap_item_position(mp, sid, body),
            0x0e => MobileProtocol::handle_drop_item_position(mp, sid, body),
            0x0f | 0x10 => MobileProtocol::handle_armor_change(mp, sid, body),
            0x11 => MobileProtocol::handle_change_item_in_hand(mp, sid, body),
            0x13 => MobileProtocol::handle_use_item(mp, sid, body),
            0x23 => MobileProtocol::handle_use_throwable_item(mp, sid, body),
            0x04 => {
                let blocks: Vec<ScriptedBlock> = (*mp).scripted_blocks.clone();
                for b in &blocks {
                    let pkt = build_block_update(b.x, b.y, b.z, b.id, b.meta);
                    MobileProtocol::send(mp, sid, &pkt, false);
                }
                MobileProtocol::send_shop_to(mp, sid);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::send_currency(mp, sid);
                crate::log::info(&format!(
                    "[MobileGame] client ready from {} -> re-sent {} blocks, shop+logic+inventory+cash",
                    sid,
                    blocks.len()
                ));
            }
            ID_BLOCK_BREAK => MobileProtocol::handle_block_break(mp, sid, body),
            ID_BLOCK_ABORT => {}
            ID_BLOCK_FINISH => {
                if let Some(p) = (*mp).peers.get(&sid).cloned() {
                    MobileProtocol::confirm_block_break(mp, sid, &p);
                }
            }
            ID_BLOCK_PLACE => MobileProtocol::handle_block_action(mp, sid, body),
            0x1a => MobileProtocol::handle_activate_block(mp, sid, body),
            0x1b => MobileProtocol::handle_exchange_item_stack(mp, sid, body),
            0x31 => {
                if body_len >= 16 {
                    let mut v = [0f32; 4];
                    for i in 0..4 {
                        v[i] = f32::from_le_bytes([
                            body[i * 4],
                            body[i * 4 + 1],
                            body[i * 4 + 2],
                            body[i * 4 + 3],
                        ]);
                    }
                    let (px, py, pz) = (v[1], v[2], v[3]);
                    let mut best = 1e9f32;
                    let mut nearest: Option<MerchantSpawn> = None;
                    for m in &(*mp).merchants {
                        let dx = m.x - px;
                        let dy = m.y - py;
                        let dz = m.z - pz;
                        let d = dx * dx + dy * dy + dz * dz;
                        if d < best {
                            best = d;
                            nearest = Some(m.clone());
                        }
                    }
                    if let Some(m) = nearest {
                        MobileProtocol::send_merchant_shop_to(mp, sid, m.entity_id, -1);
                        crate::log::info(&format!(
                            "[MobileGame] -> merchant shop {} on GoNpcMerchant from {}",
                            m.entity_id, sid
                        ));
                    }
                }
            }
            0x26 => MobileProtocol::handle_buy_commodity(mp, sid, body, false),
            0x2a => MobileProtocol::handle_buy_goods(mp, sid, body),
            0x5e => MobileProtocol::handle_buy_commodity(mp, sid, body, true),
            0x55 => {
                let mut off = 0usize;
                let merchant_id = get_svarint(body, &mut off).unwrap_or(0);
                let found = (*mp).merchants.iter().find(|m| m.entity_id == merchant_id).cloned();
                if let Some(m) = found {
                    MobileProtocol::send_merchant_shop_to(mp, sid, m.entity_id, -1);
                } else {
                    MobileProtocol::send_merchants_to(mp, sid);
                }
                crate::log::info(&format!(
                    "[MobileGame] merchant commodities requested by {} (id={})",
                    sid, merchant_id
                ));
            }
            0x20 => MobileProtocol::handle_spawn_vehicle(mp, sid, body),
            0x08 => MobileProtocol::handle_vehicle_movement(mp, sid, body),
            0x27 => MobileProtocol::handle_take_vehicle(mp, sid, body),
            0x2d => MobileProtocol::handle_buy_vehicle(mp, sid, body),
            0x2e => MobileProtocol::handle_lock_vehicle(mp, sid, body),
            0x2f => MobileProtocol::handle_vehicle_action(mp, sid, body),
            0x33 => MobileProtocol::handle_take_vehicle(mp, sid, body),
            0x21 => MobileProtocol::handle_gun_fire(mp, sid, body),
            0x50 | 0x51 | 0x52 => {}
            0x53 => MobileProtocol::handle_player_rotation(mp, sid, body),
            ID_PING_C2S => {
                let mut off = 0usize;
                let send_time = get_svarint(body, &mut off).unwrap_or(0);
                let mut pong = Vec::new();
                pong.push(0x25);
                put_svarint(&mut pong, send_time);
                MobileProtocol::send(mp, sid, &pong, true);
            }
            _ => {
                // silently drop unrecognized C2S packets
            }
        }
    }

    unsafe fn handle_login(mp: *mut Self, sid: u64, body: &[u8]) {
        if body.len() < 34 {
            crate::log::info(&format!(
                "[MobileGame] short login packet from {} ({} bytes): {}",
                sid,
                body.len(),
                hex_dump(body)
            ));
            return;
        }
        let marker = body[0];
        let open_id = String::from_utf8_lossy(&body[1..33]).to_string();
        let name_len = body[33];
        let tail = &body[34..];
        let end = tail.iter().position(|c| !(*c >= 32 && *c < 127)).unwrap_or(tail.len());
        let name = String::from_utf8_lossy(&tail[..end]).to_string();
        crate::log::info(&format!(
            "[MobileGame] login from {}: openId={} name={} (marker=0x{:02x} nameLenByte={} realNameLen={})",
            sid, open_id, name, marker, name_len, name.len()
        ));
        MobileProtocol::complete_login(mp, sid, &open_id, &name);
    }

    unsafe fn handle_check_cs_version(mp: *mut Self, sid: u64, body: &[u8]) {
        (*mp).peers.entry(sid).or_default().modern2018 = true;
        let mut off = 0usize;
        let client_version = match get_svarint(body, &mut off) {
            Some(v) => v,
            None => {
                if body.len() >= 4 {
                    i32::from_le_bytes([body[0], body[1], body[2], body[3]])
                } else {
                    crate::log::warn(&format!(
                        "[MobileGame] failed to parse version check from {} ({} bytes): {}",
                        sid,
                        body.len(),
                        hex_dump(body)
                    ));
                    return;
                }
            }
        };
        crate::log::info(&format!(
            "[MobileGame] version check from {}: clientVersion={} accepted (bypass)",
            sid, client_version
        ));
        let mut result = vec![0x3b, 1];
        put_svarint(&mut result, client_version);
        MobileProtocol::send(mp, sid, &result, true);
        crate::log::info(&format!(
            "[MobileGame] -> version check result to {} (success, version={})",
            sid, client_version
        ));
    }

    unsafe fn handle_login_2018(mp: *mut Self, sid: u64, body: &[u8]) {
        crate::log::info(&format!(
            "[MobileGame] 2018 login from {} ({} bytes): {}",
            sid,
            body.len(),
            hex_dump(body)
        ));
        let mut off = 0usize;
        let Some(token) = get_string(body, &mut off) else {
            crate::log::warn(&format!("[MobileGame] failed to parse 2018 login from {}", sid));
            return;
        };
        let Some(mut name) = get_string(body, &mut off) else {
            crate::log::warn(&format!("[MobileGame] failed to parse 2018 login from {}", sid));
            return;
        };
        if name.is_empty() {
            name = "Player".to_string();
        }
        if let (Some(net_raw), Some(platform_raw)) = (
            get_uvarint64(body, &mut off),
            get_uvarint64(body, &mut off),
        ) {
            let net_version = unzigzag64(net_raw);
            let platform_id = unzigzag64(platform_raw) as u64;
            (*mp).peers.entry(sid).or_default().platform_user_id = platform_id;
            crate::log::info(&format!(
                "[MobileGame] 2018 login platformUserId={} netVersion={}",
                platform_id, net_version
            ));
        }
        crate::log::info(&format!(
            "[MobileGame] 2018 login parsed: tokenLen={} name={}",
            token.len(),
            name
        ));
        MobileProtocol::complete_login(mp, sid, &token, &name);
    }

    unsafe fn complete_login(mp: *mut Self, sid: u64, open_id: &str, name: &str) {
        {
            let peer = (*mp).peers.entry(sid).or_default();
            peer.open_id = open_id.to_string();
            if !name.is_empty() {
                peer.name = name.to_string();
            } else {
                peer.name = "Player".to_string();
            }
            if peer.entity_id == 0 {
                peer.entity_id = (*mp).next_entity_id;
                (*mp).next_entity_id += 1;
            }
        }
        let mut platform_user_id = (*mp)
            .peers
            .get(&sid)
            .map(|p| p.platform_user_id)
            .unwrap_or(0);
        if platform_user_id == 0 {
            platform_user_id = 1469598103934665603u64;
            for c in open_id.bytes() {
                platform_user_id ^= c as u64;
                platform_user_id = platform_user_id.wrapping_mul(1099511628211);
            }
        }
        if let Some(p) = (*mp).peers.get_mut(&sid) {
            p.platform_user_id = platform_user_id;
        }

        // Close stale sessions of the same account.
        let stale: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(s, p)| **s != sid && p.entity_id != 0 && p.platform_user_id == platform_user_id)
            .map(|(s, _)| *s)
            .collect();
        for old in stale {
            crate::log::info(&format!(
                "[MobileGame] closing stale session {} for account {} (new session {})",
                old, platform_user_id, sid
            ));
            MobileProtocol::on_disconnect(old);
            crate::net::disconnect(old);
        }

        if MobileProtocol::load_player_data(mp, sid) {
            let p = (*mp).peers.get(&sid).cloned().unwrap_or_default();
            crate::log::info(&format!(
                "[MobileGame] loaded player data for {}: money={} diamonds={}",
                platform_user_id, p.money, p.diamonds
            ));
        } else {
            if let Some(p) = (*mp).peers.get_mut(&sid) {
                p.diamonds = 999000000;
                p.golds = 0;
                crate::log::info(&format!(
                    "[MobileGame] new player {} granted {} diamonds",
                    platform_user_id, p.diamonds
                ));
            }
        }

        let other_names: Vec<String> = (*mp)
            .peers
            .iter()
            .filter(|(s, p)| **s != sid && p.entity_id != 0)
            .map(|(_, p)| p.name.clone())
            .collect();

        let modern = (*mp).peers.get(&sid).map(|p| p.modern2018).unwrap_or(false);
        if modern {
            let spawn = MobileProtocol::get_spawn(mp);
            let p = (*mp).peers.get(&sid).cloned().unwrap();
            let game_type = "g1014";
            let game_info = build_game_info_2018(p.entity_id, spawn, game_type);
            MobileProtocol::send(mp, sid, &game_info, true);
            crate::log::info(&format!(
                "[MobileGame] -> 2018 GameInfo to {} (entityId={} spawn={},{},{})",
                sid, p.entity_id, spawn[0], spawn[1], spawn[2]
            ));
            let user_attr = build_user_attr_2018(&p);
            MobileProtocol::send(mp, sid, &user_attr, true);
            crate::log::info(&format!(
                "[MobileGame] -> 2018 UserAttr to {} (entityId={})",
                sid, p.entity_id
            ));
            let mut login_result = vec![0x24];
            put_svarint(&mut login_result, 0);
            MobileProtocol::send(mp, sid, &login_result, true);
            crate::log::info(&format!("[MobileGame] -> LoginResult to {} (id=36, success)", sid));
            let mut user_in = vec![0x22];
            put_svarint64(&mut user_in, platform_user_id as i64);
            put_string(&mut user_in, &p.name);
            put_svarint(&mut user_in, 0);
            put_string(&mut user_in, "");
            put_svarint(&mut user_in, 1);
            put_svarint(&mut user_in, 20);
            MobileProtocol::send(mp, sid, &user_in, true);
            crate::log::info(&format!(
                "[MobileGame] -> UserIn to {} (name={})",
                sid, p.name
            ));
            let sync_time = vec![0x26, 0, 0, 0, 0, 0, 0, 0, 0];
            MobileProtocol::send(mp, sid, &sync_time, true);
            crate::log::info(&format!("[MobileGame] -> SyncWorldTime to {} (id=38)", sid));
        } else {
            MobileProtocol::send_login_response(mp, sid, &other_names);
        }

        MobileProtocol::broadcast_new_player(mp, sid);
        MobileProtocol::notify_new_peer_of_existing_players(mp, sid);

        let name_copy = (*mp).peers.get(&sid).map(|p| p.name.clone()).unwrap_or_default();
        crate::lua::handle_mobile_login(sid, &name_copy, platform_user_id);

        let blocks = (*mp).scripted_blocks.clone();
        for b in &blocks {
            let pkt = build_block_update(b.x, b.y, b.z, b.id, b.meta);
            MobileProtocol::send(mp, sid, &pkt, false);
        }
        if !blocks.is_empty() {
            crate::log::info(&format!(
                "[MobileGame] -> replayed {} blocks to {}",
                blocks.len(),
                sid
            ));
        }
        MobileProtocol::send_merchants_to(mp, sid);
        MobileProtocol::send_entities_to(mp, sid);
        MobileProtocol::send_shop_to(mp, sid);
        MobileProtocol::send_init_money(mp, sid);
        MobileProtocol::send_update_attribute(mp, sid);
    }

    unsafe fn handle_position(mp: *mut Self, sid: u64, body: &[u8]) {
        if body.len() < 21 {
            crate::log::info(&format!(
                "[MobileGame] short position packet from {} ({} bytes)",
                sid,
                body.len()
            ));
            return;
        }
        let mut values = [0f32; 5];
        for i in 0..5 {
            let o = 1 + i * 4;
            values[i] = f32::from_le_bytes([body[o], body[o + 1], body[o + 2], body[o + 3]]);
        }
        let (x, y, z, yaw, pitch) = (values[0], values[1], values[2], values[3], values[4]);
        // C2SPacketPlayerMovement: onGround, moving, rotating follow the floats.
        let on_ground = if body.len() >= 22 { body[21] != 0 } else { true };
        let send_shop = {
            let peer = (*mp).peers.entry(sid).or_default();
            let s = !peer.shop_sent && peer.entity_id != 0;
            if s {
                peer.shop_sent = true;
            }
            s
        };
        if send_shop {
            MobileProtocol::send_shop_to(mp, sid);
            crate::log::info(&format!(
                "[MobileGame] -> shop sent on first movement to {}",
                sid
            ));
        }
        if x == 0.0 && y == 0.0 && z == 0.0 {
            return;
        }
        let (entity_id, name, introduced, has_pos) = {
            let peer = (*mp).peers.entry(sid).or_default();
            let had_pos = peer.has_position;
            let old_x = peer.x;
            let old_y = peer.y;
            let old_z = peer.z;
            let old_on_ground = peer.on_ground;
            let sprinting = peer.sprinting;
            peer.x = x;
            peer.y = y;
            peer.z = z;
            peer.yaw = yaw;
            peer.pitch = pitch;
            peer.has_position = true;
            if had_pos {
                let dx = x - old_x;
                let dy = y - old_y;
                let dz = z - old_z;
                let horiz = (dx * dx + dz * dz).sqrt();
                // Teleports should not add exhaustion.
                if horiz < 10.0 {
                    // BMGO ClientPeer::movePlayer: jump exhaustion
                    if old_on_ground && !on_ground && dy > 0.0 {
                        peer.food_exhaustion += if sprinting { 0.8 } else { 0.2 };
                    }
                    // BMGO EntityPlayer::addMovementStat
                    let amount = (horiz * 100.0).round() as f32;
                    if on_ground && amount > 0.0 {
                        let factor = if sprinting { 0.099999994 } else { 0.01 };
                        peer.food_exhaustion += factor * amount * 0.01;
                    }
                }
            }
            peer.on_ground = on_ground;
            (peer.entity_id, peer.name.clone(), peer.introduced_to.clone(), peer.entity_id != 0)
        };
        if !has_pos {
            return;
        }
        let other_sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(s, p)| **s != sid && p.entity_id != 0 && !introduced.contains(s))
            .map(|(s, _)| *s)
            .collect();
        for s in other_sids {
            let spawn_pkt = build_player_spawn(entity_id, &name, x, y, z, yaw, pitch, 1);
            MobileProtocol::send(mp, s, &spawn_pkt, true);
            if let Some(peer) = (*mp).peers.get_mut(&sid) {
                peer.introduced_to.insert(s);
            }
        }
        let pkt = build_position_update(entity_id, x, y, z, yaw, pitch);
        let introduced_set: HashSet<u64> = (*mp)
            .peers
            .get(&sid)
            .map(|p| p.introduced_to.clone())
            .unwrap_or_default();
        let targets: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(s, p)| **s != sid && p.entity_id != 0 && introduced_set.contains(s))
            .map(|(s, _)| *s)
            .collect();
        for s in targets {
            MobileProtocol::send(mp, s, &pkt, true);
        }
    }

    unsafe fn handle_chat(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let Some(leading) = get_svarint(body, &mut off) else { return };
        let Some(extra_count) = get_uvarint(body, &mut off) else { return };
        let Some(flag) = get_svarint(body, &mut off) else { return };
        let Some(text) = get_string(body, &mut off) else { return };
        let Some(text_b) = get_string(body, &mut off) else { return };
        let (entity_id, name, modern) = (*mp)
            .peers
            .get(&sid)
            .map(|p| (p.entity_id, p.name.clone(), p.modern2018))
            .unwrap_or((1, String::new(), true));
        let sender_id = if entity_id != 0 { entity_id } else { 1 };
        crate::log::info(&format!(
            "[MobileGame] chat from {}: \"{}\" (leading={} flag={} textB=\"{}\")",
            name, text, leading, flag, text_b
        ));
        let mut pkt = Vec::new();
        pkt.push(ID_CHAT_S2C);
        put_svarint(&mut pkt, 1);
        put_uvarint(&mut pkt, 0);
        put_svarint(&mut pkt, sender_id);
        put_string(&mut pkt, &text);
        put_string(&mut pkt, &name);
        let pkt2018 = build_chat_2018(sender_id, &text, &name);
        let targets: Vec<(u64, bool)> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, p)| (*s, p.modern2018))
            .collect();
        for (s, m) in targets {
            if m {
                MobileProtocol::send(mp, s, &pkt2018, true);
            } else {
                MobileProtocol::send(mp, s, &pkt, true);
            }
        }
        crate::log::info(&format!(
            "[MobileGame] -> chat \"{}\" relayed to {} peer(s)",
            text,
            (*mp).peers.len()
        ));
    }

    pub unsafe fn send_chat_relay(mp: *mut Self, sender_name: &str, message: &str) {
        let text = convert_color_markers(message);
        let mut pkt = Vec::new();
        pkt.push(ID_CHAT_S2C);
        put_svarint(&mut pkt, 1);
        put_uvarint(&mut pkt, 0);
        put_svarint(&mut pkt, 0);
        put_string(&mut pkt, &text);
        put_string(&mut pkt, sender_name);
        let pkt2018 = build_chat_2018(0, &text, sender_name);
        let targets: Vec<(u64, bool)> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, p)| (*s, p.modern2018))
            .collect();
        for (s, m) in targets {
            if m {
                MobileProtocol::send(mp, s, &pkt2018, true);
            } else {
                MobileProtocol::send(mp, s, &pkt, true);
            }
        }
        crate::log::info(&format!(
            "[MobileGame] -> chat relay \"{}\" from {} to {} peer(s)",
            message,
            sender_name,
            (*mp).peers.len()
        ));
    }

    pub unsafe fn send_chat_relay_to(mp: *mut Self, sid: u64, sender_name: &str, message: &str) {
        if !MobileProtocol::has_peer(mp, sid) {
            return;
        }
        let modern = (*mp).peers.get(&sid).map(|p| p.modern2018).unwrap_or(true);
        let text = convert_color_markers(message);
        if modern {
            let pkt = build_chat_2018(0, &text, sender_name);
            MobileProtocol::send(mp, sid, &pkt, true);
        } else {
            let mut pkt = Vec::new();
            pkt.push(ID_CHAT_S2C);
            put_svarint(&mut pkt, 1);
            put_uvarint(&mut pkt, 0);
            put_svarint(&mut pkt, 0);
            put_string(&mut pkt, &text);
            put_string(&mut pkt, sender_name);
            MobileProtocol::send(mp, sid, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] -> chat relay \"{}\" from {} to {}",
            message, sender_name, sid
        ));
    }

    pub unsafe fn has_peer(mp: *mut Self, sid: u64) -> bool {
        (*mp).peers.get(&sid).map(|p| p.entity_id != 0).unwrap_or(false)
    }

    pub unsafe fn send_system_notification(mp: *mut Self, sid: u64, chat_type: i32, message: &str) {
        if !MobileProtocol::has_peer(mp, sid) {
            return;
        }
        let peer_name = (*mp).peers.get(&sid).map(|p| p.name.clone()).unwrap_or_default();
        let modern = (*mp).peers.get(&sid).map(|p| p.modern2018).unwrap_or(true);
        if modern {
            let pkt = build_notification_2018(chat_type, message);
            MobileProtocol::send(mp, sid, &pkt, true);
        } else {
            let mut pkt = Vec::new();
            pkt.push(ID_CHAT_NOTIFICATION);
            put_svarint(&mut pkt, chat_type);
            put_uvarint(&mut pkt, 0);
            put_uvarint(&mut pkt, chat_type as u32);
            put_svarint(&mut pkt, 5);
            put_string(&mut pkt, message);
            MobileProtocol::send(mp, sid, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] -> system notification chatType={} to {}: {}",
            chat_type, peer_name, message
        ));
    }

    pub unsafe fn send_system_notification_to_all(mp: *mut Self, chat_type: i32, message: &str) {
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send_system_notification(mp, s, chat_type, message);
        }
    }

    pub unsafe fn send_select_role_data(mp: *mut Self, sid: u64, result: &str) {
        let mut pkt = Vec::new();
        pkt.push(74);
        put_string(&mut pkt, result);
        MobileProtocol::send(mp, sid, &pkt, true);
        crate::log::info(&format!("[MobileGame] -> SelectRoleData to {}", sid));
    }

    pub unsafe fn teleport_player(
        mp: *mut Self,
        sid: u64,
        x: f32,
        y: f32,
        z: f32,
        yaw: f32,
        pitch: f32,
    ) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        peer.x = x;
        peer.y = y;
        peer.z = z;
        peer.yaw = yaw;
        peer.pitch = pitch;
        let entity_id = peer.entity_id;
        let has_position = peer.has_position;
        if entity_id == 0 {
            crate::log::info(&format!(
                "[MobileGame] -> teleport deferred for {} ({:.1},{:.1},{:.1}) (no entity)",
                sid, x, y, z
            ));
            return;
        }
        let mut pkt = Vec::new();
        pkt.push(0x8a);
        put_svarint(&mut pkt, entity_id);
        put_float(&mut pkt, x);
        put_float(&mut pkt, y);
        put_float(&mut pkt, z);
        MobileProtocol::send(mp, sid, &pkt, true);
        if has_position {
            let other = build_position_update(entity_id, x, y, z, yaw, pitch);
            let targets: Vec<u64> = (*mp)
                .peers
                .iter()
                .filter(|(s, p)| **s != sid && p.entity_id != 0)
                .map(|(s, _)| *s)
                .collect();
            for s in targets {
                MobileProtocol::send(mp, s, &other, true);
            }
        }
        crate::log::info(&format!(
            "[MobileGame] -> teleport to {} ({:.1},{:.1},{:.1}) [EntityPlayerTeleport]",
            sid, x, y, z
        ));
    }

    pub unsafe fn send_team_info(mp: *mut Self, json_text: &str) {
        let mut pkt = Vec::new();
        pkt.push(0x3d);
        put_string(&mut pkt, json_text);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] -> team info ({}) to {} peer(s)",
            json_text,
            (*mp).peers.len()
        ));
    }

    pub unsafe fn add_scripted_block(mp: *mut Self, x: i32, y: i32, z: i32, id: i32, meta: i32) {
        if let Some(b) = (*mp)
            .scripted_blocks
            .iter_mut()
            .find(|b| b.x == x && b.y == y && b.z == z)
        {
            b.id = id;
            b.meta = meta;
        } else if id != 0 {
            (*mp).scripted_blocks.push(ScriptedBlock { x, y, z, id, meta });
        }
        if id == 0 {
            if let Some(pos) = (*mp)
                .scripted_blocks
                .iter()
                .position(|b| b.x == x && b.y == y && b.z == z)
            {
                (*mp).scripted_blocks.remove(pos);
            }
        }
        crate::log::info(&format!(
            "[MobileGame] scripted block ({},{},{}) id={} meta={} (total={})",
            x, y, z, id, meta, (*mp).scripted_blocks.len()
        ));
        let pkt = build_block_update(x, y, z, id, meta);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
    }

    pub unsafe fn add_merchant(mp: *mut Self, x: f32, y: f32, z: f32, yaw: f32, name: &str) -> i32 {
        let entity_id = (*mp).next_npc_entity_id;
        (*mp).next_npc_entity_id += 1;
        let m = MerchantSpawn { entity_id, x, y, z, yaw, name: name.to_string() };
        (*mp).merchants.push(m);
        let pkt = build_spawn_common(entity_id, 11, x, y, z, yaw, 0);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in &sids {
            MobileProtocol::send(mp, *s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] -> merchant npc {} at ({:.1},{:.1},{:.1}) to {} peer(s)",
            entity_id,
            x,
            y,
            z,
            (*mp).peers.len()
        ));
        for s in sids {
            MobileProtocol::send_merchant_shop_to(mp, s, entity_id, -1);
        }
        entity_id
    }

    pub unsafe fn send_merchants_to(mp: *mut Self, sid: u64) {
        let merchants = (*mp).merchants.clone();
        for m in &merchants {
            let pkt = build_spawn_common(m.entity_id, 11, m.x, m.y, m.z, m.yaw, 0);
            MobileProtocol::send(mp, sid, &pkt, false);
            MobileProtocol::send_merchant_shop_to(mp, sid, m.entity_id, -1);
        }
        if !merchants.is_empty() {
            crate::log::info(&format!(
                "[MobileGame] -> replayed {} merchants to {}",
                merchants.len(),
                sid
            ));
        }
    }

    pub unsafe fn add_entity(
        mp: *mut Self,
        ty: i32,
        x: f32,
        y: f32,
        z: f32,
        yaw: f32,
        param: i32,
        name: &str,
    ) -> i32 {
        let entity_id = (*mp).next_npc_entity_id;
        (*mp).next_npc_entity_id += 1;
        (*mp).entities.push(EntitySpawn {
            entity_id,
            ty,
            param,
            x,
            y,
            z,
            yaw,
            name: name.to_string(),
        });
        let pkt = build_spawn_common(entity_id, ty, x, y, z, yaw, param);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] -> entity {} type={} param={} at ({:.1},{:.1},{:.1}) to {} peer(s)",
            entity_id,
            ty,
            param,
            x,
            y,
            z,
            (*mp).peers.len()
        ));
        entity_id
    }

    pub unsafe fn send_entities_to(mp: *mut Self, sid: u64) {
        let entities = (*mp).entities.clone();
        for e in &entities {
            let pkt = build_spawn_common(e.entity_id, e.ty, e.x, e.y, e.z, e.yaw, e.param);
            MobileProtocol::send(mp, sid, &pkt, false);
        }
        if !entities.is_empty() {
            crate::log::info(&format!(
                "[MobileGame] -> replayed {} entities to {}",
                entities.len(),
                sid
            ));
        }
    }

    pub unsafe fn send_inventory_to(mp: *mut Self, sid: u64) {
        let Some(peer) = (*mp).peers.get(&sid) else { return };
        let mut pkt = Vec::new();
        pkt.push(26);
        put_uvarint(&mut pkt, 36 * 2);
        for slot in 0..36 {
            let valid = peer.inv_item[slot] != 0 && peer.inv_count[slot] > 0;
            put_uvarint(&mut pkt, if valid { 2 } else { 0 });
            put_svarint(&mut pkt, peer.inv_item[slot]);
            put_svarint(&mut pkt, peer.inv_count[slot]);
            put_svarint(&mut pkt, 0);
            put_svarint(&mut pkt, peer.inv_clip[slot]);
            put_svarint(&mut pkt, peer.inv_total[slot]);
            put_svarint(&mut pkt, slot as i32);
            put_uvarint(&mut pkt, 0);
        }
        MobileProtocol::send(mp, sid, &pkt, true);
    }

    pub unsafe fn give_item(peer: &mut Peer, item_id: i32, count: i32) -> bool {
        if item_id == 0 || count <= 0 {
            crate::log::warn(&format!(
                "[MobileGame] giveItem: invalid itemId={} count={}",
                item_id, count
            ));
            return false;
        }
        for slot in 0..36 {
            if peer.inv_item[slot] == item_id && peer.inv_count[slot] > 0 {
                peer.inv_count[slot] += count;
                peer.inv_clip[slot] = 0;
                peer.inv_total[slot] = 0;
                crate::log::info(&format!(
                    "[MobileGame] giveItem: stacked itemId={} count={} on slot {}",
                    item_id, count, slot
                ));
                return true;
            }
        }
        for slot in 0..36 {
            if peer.inv_item[slot] == 0 || peer.inv_count[slot] <= 0 {
                peer.inv_item[slot] = item_id;
                peer.inv_count[slot] = count;
                peer.inv_clip[slot] = 0;
                peer.inv_total[slot] = 0;
                crate::log::info(&format!(
                    "[MobileGame] giveItem: put itemId={} count={} in free slot {}",
                    item_id, count, slot
                ));
                return true;
            }
        }
        crate::log::warn(&format!(
            "[MobileGame] giveItem: inventory FULL (36 slots used), cannot add itemId={} count={}",
            item_id, count
        ));
        false
    }

    pub unsafe fn give_item_to(mp: *mut Self, sid: u64, item_id: i32, count: i32) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else {
            crate::log::warn(&format!(
                "[MobileGame] giveItemTo: no peer for sid={}",
                sid
            ));
            return;
        };
        crate::log::info(&format!(
            "[MobileGame] giveItemTo sid={} itemId={} count={}",
            sid, item_id, count
        ));
        let _ = MobileProtocol::give_item(peer, item_id, count);
    }

    pub unsafe fn give_gun_item_to(mp: *mut Self, sid: u64, item_id: i32, count: i32, clip_bullet: i32) {
        let max_bullet = (*mp).gun_max_bullet.get(&item_id).copied().unwrap_or(0);
        let Some(peer) = (*mp).peers.get_mut(&sid) else {
            crate::log::warn(&format!(
                "[MobileGame] giveGunItemTo: no peer for sid={}",
                sid
            ));
            return;
        };
        let mut total = clip_bullet;
        if max_bullet > 0 {
            total = max_bullet;
        }
        if total <= 0 {
            total = if clip_bullet > 0 { clip_bullet } else { 1 };
        }
        let mut clip = if clip_bullet > 0 { clip_bullet } else { total };
        if clip > total {
            clip = total;
        }
        crate::log::info(&format!(
            "[MobileGame] giveGunItemTo sid={} itemId={} count={} clip={} total={}",
            sid, item_id, count, clip, total
        ));
        for slot in 0..36 {
            if peer.inv_item[slot] == item_id {
                peer.inv_count[slot] += count;
                peer.inv_clip[slot] = clip;
                peer.inv_total[slot] = total;
                return;
            }
        }
        for slot in 0..36 {
            if peer.inv_item[slot] == 0 {
                peer.inv_item[slot] = item_id;
                peer.inv_count[slot] = if count > 0 { count } else { 1 };
                peer.inv_clip[slot] = clip;
                peer.inv_total[slot] = total;
                return;
            }
        }
    }

    pub unsafe fn clear_inventory(mp: *mut Self, sid: u64) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        for slot in 0..36 {
            peer.inv_item[slot] = 0;
            peer.inv_count[slot] = 0;
            peer.inv_clip[slot] = 0;
            peer.inv_total[slot] = 0;
        }
    }

    pub unsafe fn set_gun_max_bullet(mp: *mut Self, gun_id: i32, max_bullet: i32) {
        if gun_id != 0 {
            (*mp).gun_max_bullet.insert(gun_id, max_bullet);
        }
    }

    pub unsafe fn set_bullet_capacity(mp: *mut Self, bullet_id: i32, capacity: i32) {
        if bullet_id != 0 {
            (*mp).bullet_capacity.insert(bullet_id, capacity);
        }
    }

    pub unsafe fn has_inventory_items(mp: *mut Self, sid: u64) -> bool {
        let Some(peer) = (*mp).peers.get(&sid) else { return false };
        (0..36).any(|s| peer.inv_item[s] != 0 && peer.inv_count[s] > 0)
    }

    pub unsafe fn inventory_item_count(mp: *mut Self, sid: u64, item_id: i32) -> i32 {
        let Some(peer) = (*mp).peers.get(&sid) else { return 0 };
        let mut total = 0;
        for slot in 0..36 {
            if peer.inv_item[slot] == item_id && peer.inv_count[slot] > 0 {
                total += peer.inv_count[slot];
            }
        }
        total
    }

    pub unsafe fn remove_item_from_inventory(mp: *mut Self, sid: u64, item_id: i32, mut count: i32) -> i32 {
        if count <= 0 {
            return 0;
        }
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return 0 };
        let mut removed = 0;
        for slot in 0..36 {
            if count <= 0 {
                break;
            }
            if peer.inv_item[slot] == item_id && peer.inv_count[slot] > 0 {
                let take = peer.inv_count[slot].min(count);
                peer.inv_count[slot] -= take;
                count -= take;
                removed += take;
                if peer.inv_count[slot] <= 0 {
                    peer.inv_item[slot] = 0;
                    peer.inv_count[slot] = 0;
                    peer.inv_clip[slot] = 0;
                    peer.inv_total[slot] = 0;
                }
            }
        }
        removed
    }

    pub unsafe fn inventory_stack_info(mp: *mut Self, sid: u64, slot: i32) -> (i32, i32, i32, i32) {
        let Some(peer) = (*mp).peers.get(&sid) else {
            return (0, 0, 0, 0);
        };
        if !(0..36).contains(&slot) {
            return (0, 0, 0, 0);
        }
        let s = slot as usize;
        let id = peer.inv_item[s];
        if id == 0 || peer.inv_count[s] <= 0 {
            return (0, 0, 0, 0);
        }
        let bullets = if peer.inv_clip[s] > 0 {
            peer.inv_clip[s]
        } else {
            peer.inv_total[s]
        };
        (id, 0, peer.inv_count[s], bullets)
    }

    pub unsafe fn set_inventory_slot(mp: *mut Self, sid: u64, slot: i32, item_id: i32, count: i32) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        if !(0..36).contains(&slot) {
            return;
        }
        let s = slot as usize;
        if item_id == 0 || count <= 0 {
            peer.inv_item[s] = 0;
            peer.inv_count[s] = 0;
            peer.inv_clip[s] = 0;
            peer.inv_total[s] = 0;
        } else {
            peer.inv_item[s] = item_id;
            peer.inv_count[s] = count;
        }
    }

    pub unsafe fn swap_inventory_slots(mp: *mut Self, sid: u64, a: i32, b: i32) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        if !(0..36).contains(&a) || !(0..36).contains(&b) || a == b {
            return;
        }
        let (a, b) = (a as usize, b as usize);
        peer.inv_item.swap(a, b);
        peer.inv_count.swap(a, b);
        peer.inv_clip.swap(a, b);
        peer.inv_total.swap(a, b);
    }

    pub unsafe fn clear_inventory_slot(mp: *mut Self, sid: u64, slot: i32) {
        MobileProtocol::set_inventory_slot(mp, sid, slot, 0, 0);
    }

    pub unsafe fn held_item_of(mp: *mut Self, sid: u64) -> i32 {
        (*mp).peers.get(&sid).map(|p| p.held_item).unwrap_or(0)
    }

    unsafe fn handle_buy_commodity(mp: *mut Self, sid: u64, body: &[u8], free_commodity: bool) {
        if !(*mp).peers.contains_key(&sid) || body.is_empty() {
            return;
        }
        let mut off = 0usize;
        let Some(merchant_id) = get_svarint(body, &mut off) else { return };
        let Some(group_index) = get_svarint(body, &mut off) else { return };
        let Some(commodity_index) = get_svarint(body, &mut off) else { return };
        let Some(commodity_id) = get_svarint(body, &mut off) else { return };

        let mut groups: Vec<GoodsGroup> = (*mp).goods_groups.clone();
        if let Some(smap) = (*mp).merchant_commodity_index.get(&merchant_id) {
            if let Some(idx) = smap.get(&sid) {
                if let Some(g) = (*mp).merchant_commodities.get(idx) {
                    if !g.is_empty() {
                        groups = g.clone();
                    }
                }
            }
        }
        let mut found: Option<(Good, i32)> = None;
        for g in &groups {
            if g.index != group_index {
                continue;
            }
            for gd in &g.goods {
                if gd.unique_id == commodity_id || gd.index == commodity_index {
                    found = Some((gd.clone(), g.index));
                    break;
                }
            }
            if found.is_some() {
                break;
            }
        }
        let Some((good, _group_idx)) = found else {
            let mut pkt = vec![81];
            put_svarint(&mut pkt, 2);
            put_string(&mut pkt, "");
            MobileProtocol::send(mp, sid, &pkt, true);
            crate::log::info(&format!(
                "[MobileGame] buy: unknown commodity group={} index={} id={} from {}",
                group_index, commodity_index, commodity_id, sid
            ));
            return;
        };
        let price = if good.blockymods_price != 0 {
            good.blockymods_price
        } else {
            good.blockman_price
        };
        let mut used_diamonds = false;
        if !free_commodity {
            let paid = {
                let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
                let (ok, used) = try_pay(peer, good.coin_id, price);
                used_diamonds = used;
                ok
            };
            if !paid {
                let msg = if used_diamonds {
                    "Not enough diamonds"
                } else {
                    "Not enough cash"
                };
                let mut pkt = vec![81];
                put_svarint(&mut pkt, 2);
                put_string(&mut pkt, msg);
                MobileProtocol::send(mp, sid, &pkt, true);
                return;
            }
        }
        if good.item_id >= 10000 {
            let mut money = 0;
            if let Some(peer) = (*mp).peers.get_mut(&sid) {
                peer.money += good.item_num as i64;
                money = peer.money;
            }
            let mut ntf = vec![80];
            put_svarint(&mut ntf, good.item_id);
            put_svarint(&mut ntf, good.item_meta);
            put_svarint(&mut ntf, if good.item_num > 0 { good.item_num } else { 1 });
            MobileProtocol::send(mp, sid, &ntf, true);
            MobileProtocol::send_currency(mp, sid);
            MobileProtocol::send_diamonds(mp, sid);
            MobileProtocol::notify_currency_change(mp, sid);
            let mut pkt = vec![81];
            put_svarint(&mut pkt, 1);
            put_string(&mut pkt, "");
            MobileProtocol::send(mp, sid, &pkt, true);
            MobileProtocol::save_player_data(mp, sid);
            crate::log::info(&format!(
                "[MobileGame] buy cash: merchant={} +{} -> {} to {}",
                merchant_id, good.item_num, money, sid
            ));
            return;
        }
        if good.item_id == 0 {
            let mut pkt = vec![81];
            put_svarint(&mut pkt, 2);
            put_string(&mut pkt, "Invalid item");
            MobileProtocol::send(mp, sid, &pkt, true);
            return;
        }
        let given = {
            let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
            let count = if good.item_num > 0 { good.item_num } else { 1 };
            let ok = MobileProtocol::give_item(peer, good.item_id, count);
            if !ok {
                if used_diamonds {
                    peer.diamonds += price as i64;
                } else {
                    peer.money += price as i64;
                }
            }
            ok
        };
        if !given {
            let mut pkt = vec![81];
            put_svarint(&mut pkt, 2);
            put_string(&mut pkt, "Inventory full");
            MobileProtocol::send(mp, sid, &pkt, true);
            return;
        }
        MobileProtocol::send_inventory_to(mp, sid);
        let mut ntf = vec![80];
        put_svarint(&mut ntf, good.item_id);
        put_svarint(&mut ntf, good.item_meta);
        put_svarint(&mut ntf, if good.item_num > 0 { good.item_num } else { 1 });
        MobileProtocol::send(mp, sid, &ntf, true);
        MobileProtocol::send_currency(mp, sid);
        MobileProtocol::send_diamonds(mp, sid);
        MobileProtocol::notify_currency_change(mp, sid);
        let mut pkt = vec![81];
        put_svarint(&mut pkt, 1);
        put_string(&mut pkt, "");
        MobileProtocol::send(mp, sid, &pkt, true);
        MobileProtocol::save_player_data(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] buy OK: merchant={} group={} item={} x{} to {}{}",
            merchant_id,
            group_index,
            good.item_id,
            good.item_num,
            sid,
            if free_commodity { " (get)" } else { "" }
        ));
    }

    unsafe fn handle_buy_goods(mp: *mut Self, sid: u64, body: &[u8]) {
        if !(*mp).peers.contains_key(&sid) || body.is_empty() {
            return;
        }
        let mut off = 0usize;
        let Some(group_index) = get_svarint(body, &mut off) else { return };
        let Some(goods_index) = get_svarint(body, &mut off) else { return };
        let Some(goods_id) = get_svarint(body, &mut off) else { return };
        let mut found: Option<Good> = None;
        for g in &(*mp).goods_groups {
            if g.index != group_index {
                continue;
            }
            for gd in &g.goods {
                if gd.unique_id == goods_id || gd.index == goods_index {
                    found = Some(gd.clone());
                    break;
                }
            }
            if found.is_some() {
                break;
            }
        }
        let Some(good) = found else {
            let mut res = vec![0x44];
            put_svarint(&mut res, 5);
            put_string(&mut res, "Unknown goods");
            MobileProtocol::send(mp, sid, &res, true);
            return;
        };
        let price = if good.blockymods_price != 0 {
            good.blockymods_price
        } else {
            good.blockman_price
        };
        let mut used_diamonds = false;
        let paid = {
            let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
            let (ok, used) = try_pay(peer, good.coin_id, price);
            used_diamonds = used;
            ok
        };
        if !paid {
            let msg = if used_diamonds {
                "Not enough diamonds"
            } else {
                "Not enough cash"
            };
            let mut res = vec![0x44];
            put_svarint(&mut res, 5);
            put_string(&mut res, msg);
            MobileProtocol::send(mp, sid, &res, true);
            return;
        }
        if good.item_id >= 10000 {
            let mut money = 0;
            if let Some(peer) = (*mp).peers.get_mut(&sid) {
                peer.money += good.item_num as i64;
                money = peer.money;
            }
            let mut ntf = vec![80];
            put_svarint(&mut ntf, good.item_id);
            put_svarint(&mut ntf, good.item_meta);
            put_svarint(&mut ntf, if good.item_num > 0 { good.item_num } else { 1 });
            MobileProtocol::send(mp, sid, &ntf, true);
            MobileProtocol::send_currency(mp, sid);
            MobileProtocol::send_diamonds(mp, sid);
            MobileProtocol::notify_currency_change(mp, sid);
            let mut res = vec![0x44];
            put_svarint(&mut res, 6);
            put_string(&mut res, "");
            MobileProtocol::send(mp, sid, &res, true);
            MobileProtocol::save_player_data(mp, sid);
            crate::log::info(&format!(
                "[MobileGame] shop buy cash: group={} +{} -> {} to {}",
                group_index, good.item_num, money, sid
            ));
            return;
        }
        if good.item_id == 0 {
            let mut res = vec![0x44];
            put_svarint(&mut res, 5);
            put_string(&mut res, "Invalid item");
            MobileProtocol::send(mp, sid, &res, true);
            return;
        }
        let given = {
            let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
            let count = if good.item_num > 0 { good.item_num } else { 1 };
            let ok = MobileProtocol::give_item(peer, good.item_id, count);
            if !ok {
                if used_diamonds {
                    peer.diamonds += price as i64;
                } else {
                    peer.money += price as i64;
                }
            }
            ok
        };
        if !given {
            let mut res = vec![0x44];
            put_svarint(&mut res, 4);
            put_string(&mut res, "Inventory full");
            MobileProtocol::send(mp, sid, &res, true);
            return;
        }
        MobileProtocol::send_inventory_to(mp, sid);
        let mut ntf = vec![80];
        put_svarint(&mut ntf, good.item_id);
        put_svarint(&mut ntf, good.item_meta);
        put_svarint(&mut ntf, if good.item_num > 0 { good.item_num } else { 1 });
        MobileProtocol::send(mp, sid, &ntf, true);
        MobileProtocol::send_currency(mp, sid);
        MobileProtocol::send_diamonds(mp, sid);
        MobileProtocol::notify_currency_change(mp, sid);
        let mut res = vec![0x44];
        put_svarint(&mut res, 6);
        put_string(&mut res, "");
        MobileProtocol::send(mp, sid, &res, true);
        MobileProtocol::save_player_data(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] shop buy OK: group={} item={} x{} to {}",
            group_index, good.item_id, good.item_num, sid
        ));
    }

    pub unsafe fn add_commodity(mp: *mut Self, index: i32, ty: i32, good: Good) {
        let groups = (*mp).merchant_commodities.entry(index).or_default();
        let pos = groups.iter().position(|g| g.category == ty);
        let gi = match pos {
            Some(p) => p,
            None => {
                let ng = GoodsGroup {
                    index: groups.len() as i32,
                    category: ty,
                    icon: String::new(),
                    name: String::new(),
                    goods: Vec::new(),
                };
                groups.push(ng);
                groups.len() - 1
            }
        };
        let mut gg = good;
        let next_uid = (*mp).next_goods_unique_id;
        gg.index = groups[gi].goods.len() as i32;
        if gg.unique_id == 0 {
            gg.unique_id = next_uid;
            (*mp).next_goods_unique_id += 1;
        }
        groups[gi].goods.push(gg);
    }

    pub unsafe fn change_commodity_list(mp: *mut Self, entity_id: i32, sid: u64, index: i32) {
        (*mp).merchant_commodity_index
            .entry(entity_id)
            .or_default()
            .insert(sid, index);
        MobileProtocol::send_merchant_shop_to(mp, sid, entity_id, index);
    }

    pub unsafe fn send_merchant_shop_to(mp: *mut Self, sid: u64, entity_id: i32, index: i32) {
        let mut groups: Vec<GoodsGroup> = (*mp).goods_groups.clone();
        if index >= 0 {
            if let Some(g) = (*mp).merchant_commodities.get(&index) {
                if !g.is_empty() {
                    groups = g.clone();
                }
            }
        } else if let Some(smap) = (*mp).merchant_commodity_index.get(&entity_id) {
            if let Some(idx) = smap.get(&sid) {
                if let Some(g) = (*mp).merchant_commodities.get(idx) {
                    if !g.is_empty() {
                        groups = g.clone();
                    }
                }
            }
        }
        let mut pkt = Vec::new();
        pkt.push(0x90);
        put_svarint(&mut pkt, entity_id);
        put_uvarint(&mut pkt, (groups.len() as u32) * 2);
        for g in &groups {
            put_svarint(&mut pkt, g.index);
            put_svarint(&mut pkt, g.category);
            put_uvarint(&mut pkt, (g.goods.len() as u32) * 2);
            for gd in &g.goods {
                put_svarint(&mut pkt, gd.unique_id);
                put_svarint(&mut pkt, gd.index);
                put_svarint(&mut pkt, gd.item_id);
                put_svarint(&mut pkt, gd.item_meta);
                put_svarint(&mut pkt, gd.item_num);
                put_svarint(&mut pkt, gd.coin_id);
                put_svarint(
                    &mut pkt,
                    if gd.blockymods_price != 0 {
                        gd.blockymods_price
                    } else {
                        gd.blockman_price
                    },
                );
                put_string(&mut pkt, &gd.desc);
                put_string(&mut pkt, &gd.icon);
                put_svarint(&mut pkt, 0);
                put_string(&mut pkt, &gd.desc);
            }
        }
        MobileProtocol::send(mp, sid, &pkt, true);
        crate::log::info(&format!(
            "[MobileGame] -> merchant shop {} ({} groups) to {}",
            entity_id,
            groups.len(),
            sid
        ));
    }

    // ------------------------- vehicles -------------------------
    pub unsafe fn handle_take_vehicle(mp: *mut Self, sid: u64, body: &[u8]) {
        if !(*mp).peers.contains_key(&sid) {
            return;
        }
        let mut off = 0usize;
        let Some(onoff) = get_svarint(body, &mut off) else { return };
        let Some(vehicle_id) = get_svarint(body, &mut off) else { return };
        let (entity_id, name, x, y, z, yaw, old_vehicle) = {
            let p = (*mp).peers.get(&sid).unwrap();
            (p.entity_id, p.name.clone(), p.x, p.y, p.z, p.yaw, p.vehicle_id)
        };
        crate::log::info(&format!(
            "[MobileGame] take vehicle from {}: onoff={} vehicleId={} peer.vehicleId={}",
            sid, onoff, vehicle_id, old_vehicle
        ));
        let mut sync = vec![0x47];
        put_svarint(&mut sync, entity_id);
        put_svarint(&mut sync, onoff);
        put_svarint(&mut sync, vehicle_id);
        put_svarint(&mut sync, if onoff != 0 { 1 } else { 0 });
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &sync, true);
        }
        if onoff != 0 {
            if old_vehicle != 0 && old_vehicle != vehicle_id {
                if let Some(p) = (*mp).peers.get_mut(&sid) {
                    p.vehicle_id = 0;
                }
            }
            if let Some(v) = (*mp).vehicles.get_mut(&vehicle_id) {
                v.owner_sid = sid;
                if let Some(p) = (*mp).peers.get_mut(&sid) {
                    p.vehicle_id = vehicle_id;
                }
                crate::log::info(&format!(
                    "[MobileGame] {} entered existing vehicle {} (entityId={})",
                    name, vehicle_id, v.entity_id
                ));
                return;
            }
            let mut v = Vehicle {
                entity_id: vehicle_id,
                car_id: vehicle_id,
                owner_sid: sid,
                x,
                y,
                z,
                yaw,
                locked: false,
            };
            let mut matched = false;
            for e in &(*mp).entities {
                if e.entity_id == vehicle_id && e.ty == 5 {
                    v.entity_id = e.entity_id;
                    v.car_id = e.param;
                    v.x = e.x;
                    v.y = e.y;
                    v.z = e.z;
                    v.yaw = e.yaw;
                    matched = true;
                    break;
                }
            }
            if !matched {
                let mut best = 1e30f32;
                for e in &(*mp).entities {
                    if e.ty != 5 || e.param != vehicle_id {
                        continue;
                    }
                    let dx = e.x - x;
                    let dy = e.y - y;
                    let dz = e.z - z;
                    let d = dx * dx + dy * dy + dz * dz;
                    if d < best {
                        best = d;
                        v.entity_id = e.entity_id;
                        v.car_id = e.param;
                        v.x = e.x;
                        v.y = e.y;
                        v.z = e.z;
                        v.yaw = e.yaw;
                        matched = true;
                    }
                }
            }
            let _ = matched;
            (*mp).vehicles.insert(v.entity_id, v.clone());
            if let Some(p) = (*mp).peers.get_mut(&sid) {
                p.vehicle_id = v.entity_id;
            }
            crate::log::info(&format!(
                "[MobileGame] {} entered vehicle {} (entityId={} carId={})",
                name, vehicle_id, v.entity_id, v.car_id
            ));
        } else {
            if let Some(p) = (*mp).peers.get_mut(&sid) {
                if p.vehicle_id == vehicle_id {
                    p.vehicle_id = 0;
                }
            }
            crate::log::info(&format!("[MobileGame] {} left vehicle {}", name, vehicle_id));
        }
    }

    pub unsafe fn handle_vehicle_movement(mp: *mut Self, sid: u64, body: &[u8]) {
        let Some(peer) = (*mp).peers.get(&sid) else { return };
        if peer.vehicle_id == 0 {
            return;
        }
        let mut off = 0usize;
        let Some(vehicle_id) = get_svarint(body, &mut off) else { return };
        if off + 16 > body.len() {
            return;
        }
        let mut vals = [0f32; 4];
        for i in 0..4 {
            let o = off + i * 4;
            vals[i] = f32::from_le_bytes([body[o], body[o + 1], body[o + 2], body[o + 3]]);
        }
        let Some(v) = (*mp).vehicles.get_mut(&vehicle_id) else {
            if let Some(p) = (*mp).peers.get_mut(&sid) {
                p.vehicle_id = 0;
            }
            return;
        };
        v.x = vals[0];
        v.y = vals[1];
        v.z = vals[2];
        v.yaw = vals[3];
        let ent_id = v.entity_id;
        let pkt = build_position_update(ent_id, v.x, v.y, v.z, v.yaw, 0.0);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
    }

    pub unsafe fn handle_lock_vehicle(mp: *mut Self, sid: u64, body: &[u8]) {
        let Some(peer) = (*mp).peers.get(&sid) else { return };
        let mut off = 0usize;
        let Some(onoff) = get_svarint(body, &mut off) else { return };
        let Some(vehicle_id) = get_svarint(body, &mut off) else { return };
        let Some(v) = (*mp).vehicles.get_mut(&vehicle_id) else { return };
        v.locked = onoff != 0;
        let locked = v.locked;
        let mut pkt = vec![0x4c];
        put_svarint(&mut pkt, peer.platform_user_id as i32);
        put_svarint(&mut pkt, onoff);
        put_svarint(&mut pkt, vehicle_id);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] {} {} vehicle {}",
            peer.name,
            if locked { "locked" } else { "unlocked" },
            vehicle_id
        ));
    }

    pub unsafe fn handle_vehicle_action(mp: *mut Self, sid: u64, body: &[u8]) {
        let Some(peer) = (*mp).peers.get(&sid).cloned() else { return };
        let mut off = 0usize;
        let Some(vehicle_id) = get_svarint(body, &mut off) else { return };
        let Some(action) = get_svarint(body, &mut off) else { return };
        let Some(v) = (*mp).vehicles.get(&vehicle_id) else { return };
        let mut pkt = vec![0x4e];
        put_svarint(&mut pkt, v.entity_id);
        put_svarint(&mut pkt, action);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] {} vehicle action {} on vehicle {}",
            peer.name, action, vehicle_id
        ));
    }

    pub unsafe fn handle_buy_vehicle(mp: *mut Self, sid: u64, body: &[u8]) {
        let Some(peer) = (*mp).peers.get(&sid).cloned() else { return };
        let mut off = 0usize;
        let Some(vehicle_id) = get_svarint(body, &mut off) else { return };
        let mut found_ent: Option<EntitySpawn> = None;
        let mut best = 1e30f32;
        for e in &(*mp).entities {
            if e.ty != 5 {
                continue;
            }
            if e.entity_id == vehicle_id {
                found_ent = Some(e.clone());
                break;
            }
            if e.param == vehicle_id {
                let dx = e.x - peer.x;
                let dy = e.y - peer.y;
                let dz = e.z - peer.z;
                let d = dx * dx + dy * dy + dz * dz;
                if d < best {
                    best = d;
                    found_ent = Some(e.clone());
                }
            }
        }
        let price = 50000;
        let (paid, _used) = {
            let Some(p) = (*mp).peers.get_mut(&sid) else { return };
            try_pay(p, 2, price)
        };
        if !paid {
            crate::log::info(&format!(
                "[MobileGame] buy vehicle: insufficient diamonds for {} from {}",
                vehicle_id, sid
            ));
            return;
        }
        let mut ent_id;
        let mut v;
        if let Some(e) = found_ent {
            ent_id = e.entity_id;
            v = Vehicle {
                entity_id: ent_id,
                car_id: e.param,
                owner_sid: sid,
                x: e.x,
                y: e.y,
                z: e.z,
                yaw: e.yaw,
                locked: false,
            };
            (*mp).vehicles.insert(ent_id, v.clone());
        } else if let Some(existing) = (*mp).vehicles.get(&vehicle_id).cloned() {
            ent_id = vehicle_id;
            v = existing;
            v.owner_sid = sid;
            v.locked = false;
            (*mp).vehicles.insert(ent_id, v.clone());
        } else {
            ent_id = (*mp).next_vehicle_entity_id;
            (*mp).next_vehicle_entity_id += 1;
            v = Vehicle {
                entity_id: ent_id,
                car_id: vehicle_id,
                owner_sid: sid,
                x: peer.x,
                y: peer.y,
                z: peer.z,
                yaw: peer.yaw,
                locked: false,
            };
            (*mp).vehicles.insert(ent_id, v.clone());
            let spawn = build_spawn_common(ent_id, 5, v.x, v.y, v.z, v.yaw, v.car_id);
            let sids: Vec<u64> = (*mp)
                .peers
                .iter()
                .filter(|(_, p)| p.entity_id != 0)
                .map(|(s, _)| *s)
                .collect();
            for s in sids {
                MobileProtocol::send(mp, s, &spawn, true);
            }
        }
        if peer.vehicle_id != 0 && peer.vehicle_id != ent_id {
            if let Some(old) = (*mp).vehicles.get_mut(&peer.vehicle_id) {
                old.owner_sid = 0;
            }
        }
        if let Some(p) = (*mp).peers.get_mut(&sid) {
            p.vehicle_id = ent_id;
        }
        let entity_id = peer.entity_id;
        let mut sync = vec![0x47];
        put_svarint(&mut sync, entity_id);
        put_svarint(&mut sync, 1);
        put_svarint(&mut sync, ent_id);
        put_svarint(&mut sync, 1);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &sync, true);
        }
        let mut own = vec![0x4b];
        put_uvarint(&mut own, 2);
        put_svarint(&mut own, ent_id);
        MobileProtocol::send(mp, sid, &own, true);
        crate::lua::fire_event_ints("PlayerBuyVehicleSuccessEvent", &[sid as i64, vehicle_id as i64]);
        MobileProtocol::send_diamonds(mp, sid);
        MobileProtocol::save_player_data(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] {} bought vehicle {} -> drives existing vehicle {} (carId={})",
            peer.name, vehicle_id, ent_id, v.car_id
        ));
    }

    pub unsafe fn handle_spawn_vehicle(mp: *mut Self, sid: u64, body: &[u8]) {
        let Some(peer) = (*mp).peers.get(&sid).cloned() else { return };
        let mut off = 0usize;
        let Some(car_id) = get_svarint(body, &mut off) else { return };
        if off + 16 > body.len() {
            return;
        }
        let mut vals = [0f32; 4];
        for i in 0..4 {
            let o = off + i * 4;
            vals[i] = f32::from_le_bytes([body[o], body[o + 1], body[o + 2], body[o + 3]]);
        }
        let ent_id = (*mp).next_vehicle_entity_id;
        (*mp).next_vehicle_entity_id += 1;
        let v = Vehicle {
            entity_id: ent_id,
            car_id,
            owner_sid: sid,
            x: vals[0],
            y: vals[1],
            z: vals[2],
            yaw: vals[3],
            locked: false,
        };
        let spawn = build_spawn_common(ent_id, 5, v.x, v.y, v.z, v.yaw, car_id);
        (*mp).vehicles.insert(ent_id, v);
        if let Some(p) = (*mp).peers.get_mut(&sid) {
            p.vehicle_id = ent_id;
        }
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &spawn, true);
        }
        crate::log::info(&format!(
            "[MobileGame] {} spawned vehicle {} (entityId={})",
            peer.name, car_id, ent_id
        ));
    }

    pub unsafe fn handle_player_rotation(mp: *mut Self, sid: u64, body: &[u8]) {
        if body.len() < 8 {
            return;
        }
        let yaw = f32::from_le_bytes([body[0], body[1], body[2], body[3]]);
        let pitch = f32::from_le_bytes([body[4], body[5], body[6], body[7]]);
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        peer.yaw = yaw;
        peer.pitch = pitch;
        if peer.entity_id == 0 || !peer.has_position {
            return;
        }
        let pkt = build_position_update(peer.entity_id, peer.x, peer.y, peer.z, yaw, pitch);
        let introduced = peer.introduced_to.clone();
        let targets: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(s, p)| **s != sid && p.entity_id != 0 && introduced.contains(s))
            .map(|(s, _)| *s)
            .collect();
        for s in targets {
            MobileProtocol::send(mp, s, &pkt, true);
        }
    }

    fn is_throwable_item(item_id: i32) -> bool {
        matches!(item_id, 262 | 332 | 344 | 373 | 407 | 425 | 500 | 769 | 46)
    }

    fn throwable_entity_type(item_id: i32) -> i32 {
        match item_id {
            262 | 500 => 3,  // Arrow
            373 => 6,        // Potion
            332 | 344 => 8,  // Snowball / Egg
            425 | 769 => 9,  // Grenade
            407 | 46 => 10,  // TNTThrowable
            _ => 9,          // default to Grenade
        }
    }

    pub unsafe fn handle_use_throwable_item(mp: *mut Self, sid: u64, _body: &[u8]) {
        let Some(peer) = (*mp).peers.get(&sid).cloned() else { return };
        let mut item_id = peer.held_item;
        if !MobileProtocol::is_throwable_item(item_id) {
            for slot in 0..36 {
                let id = peer.inv_item[slot];
                if id != 0 && MobileProtocol::is_throwable_item(id) {
                    item_id = id;
                    break;
                }
            }
        }
        crate::log::info(&format!(
            "[MobileGame] UseThrowableItem from {} ({}) item={} at ({:.1},{:.1},{:.1}) yaw={:.1} pitch={:.1}",
            peer.name, sid, item_id, peer.x, peer.y, peer.z, peer.yaw, peer.pitch
        ));
        // Fire Lua event so scripts can allow/deny throwable use.
        let allowed = crate::lua::fire_event_throwable_item(sid, item_id);
        if !allowed {
            crate::log::info(&format!(
                "[MobileGame] UseThrowableItem denied by Lua for {} item={}",
                sid, item_id
            ));
            return;
        }
        if peer.entity_id == 0 {
            return;
        }
        // BMGO ItemGrenade::onItemRightClick -> inventory->consumeInventoryItem(itemID)
        let consumed = {
            if let Some(p) = (*mp).peers.get_mut(&sid) {
                let mut used_slot: Option<usize> = None;
                for slot in 0..36 {
                    if p.inv_item[slot] == item_id && p.inv_count[slot] > 0 {
                        used_slot = Some(slot);
                        break;
                    }
                }
                if let Some(slot) = used_slot {
                    p.inv_count[slot] -= 1;
                    if p.inv_count[slot] <= 0 {
                        p.inv_item[slot] = 0;
                        p.inv_count[slot] = 0;
                        p.inv_clip[slot] = 0;
                        p.inv_total[slot] = 0;
                        if p.held_item == item_id {
                            p.held_item = 0;
                        }
                    }
                    true
                } else {
                    false
                }
            } else {
                false
            }
        };
        if consumed {
            MobileProtocol::send_inventory_to(mp, sid);
        }
        // Spawn the throwable entity for everyone (including the thrower) with
        // S2C EntitySpawnCommon (type 0x0b). The client reads the thrower id
        // from the param field, yaw/pitch from the rotation fields and the
        // throw velocity from the velocity field.
        let ty = MobileProtocol::throwable_entity_type(item_id);
        let eid = {
            let id = (*mp).next_entity_id;
            (*mp).next_entity_id += 1;
            id
        };
        // BMGO ItemGrenade::onItemRightClick + EntityThrowable::setHeadingFromThrower
        let yaw_r = peer.yaw.to_radians();
        let pitch_r = peer.pitch.to_radians();
        let speed = 2.0f32;
        let mut hx = -yaw_r.sin() * pitch_r.cos();
        let mut hy = -pitch_r.sin();
        let mut hz = yaw_r.cos() * pitch_r.cos();
        let hlen = (hx * hx + hy * hy + hz * hz).sqrt();
        if hlen > 0.00001 {
            hx /= hlen;
            hy /= hlen;
            hz /= hlen;
        }
        let vx = hx * speed;
        let vy = hy * speed;
        let vz = hz * speed;
        // Server EntityGrenade spawns at player position + eye height (1.62).
        let sx = peer.x;
        let sy = peer.y + 1.62;
        let sz = peer.z;
        let pkt = build_spawn_common_full(
            eid,
            item_id,
            ty,
            sx,
            sy,
            sz,
            vx,
            vy,
            vz,
            peer.yaw,
            peer.pitch,
            peer.entity_id,
        );
        if ty == 9 {
            (*mp).grenades.push(ActiveGrenade {
                entity_id: eid,
                item_id,
                x: sx,
                y: sy,
                z: sz,
                vx,
                vy,
                vz,
                created_ms: crate::main_now_ms(),
                last_ms: crate::main_now_ms(),
                active: true,
            });
        }
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, false);
        }
        crate::log::info(&format!(
            "[MobileGame] -> spawned throwable entity={} type={} owner={} vel=({:.2},{:.2},{:.2}) to {} peer(s)",
            eid, ty, peer.entity_id, vx, vy, vz,
            (*mp).peers.values().filter(|p| p.entity_id != 0).count()
        ));
    }

    pub unsafe fn send_update_attribute(mp: *mut Self, sid: u64) {
        let Some(p) = (*mp).peers.get(&sid) else { return };
        if p.entity_id == 0 {
            return;
        }
        let pkt = build_update_attribute(
            p.entity_id,
            p.health,
            p.air,
            p.food_level,
            p.food_saturation,
        );
        MobileProtocol::send(mp, sid, &pkt, true);
    }

    // BMGO FoodStats::onUpdate, called once per player tick (50 ms).
    pub unsafe fn tick_hunger(mp_raw: *mut Self) {
        if mp_raw.is_null() {
            return;
        }
        let mp = &mut *mp_raw;
        let now = crate::main_now_ms();
        let sids: Vec<u64> = mp.peers.keys().copied().collect();
        for sid in sids {
            let Some(p) = mp.peers.get_mut(&sid) else { continue };
            if p.entity_id == 0 || !p.has_position {
                continue;
            }
            if p.food_last_ms == 0 {
                p.food_last_ms = now;
                continue;
            }
            if now.saturating_sub(p.food_last_ms) < 50 {
                continue;
            }
            p.food_last_ms = now;
            let old_food = p.food_level;
            let old_sat = p.food_saturation;
            let old_health = p.health;
            if p.food_exhaustion > 4.0 {
                p.food_exhaustion -= 4.0;
                if p.food_saturation > 0.0 {
                    p.food_saturation = (p.food_saturation - 1.0).max(0.0);
                } else {
                    p.food_level = (p.food_level - 1).max(0);
                }
            }
            if p.food_level >= 18 && p.health > 0.0 && p.health < 20.0 {
                p.food_timer += 1;
                if p.food_timer >= 80 {
                    p.health = (p.health + 1.0).min(20.0);
                    p.food_exhaustion += 3.0;
                    p.food_timer = 0;
                }
            } else if p.food_level <= 0 {
                p.food_timer += 1;
                if p.food_timer >= 80 {
                    // World difficulty is 0 in BMGO, so starve only above 10 HP.
                    if p.health > 10.0 {
                        p.health = (p.health - 1.0).max(0.0);
                    }
                    p.food_timer = 0;
                }
            } else {
                p.food_timer = 0;
            }
            let changed = p.food_level != old_food
                || (p.food_saturation - old_sat).abs() > 0.0001
                || (p.health - old_health).abs() > 0.0001;
            if changed {
                let pkt = build_update_attribute(
                    p.entity_id,
                    p.health,
                    p.air,
                    p.food_level,
                    p.food_saturation,
                );
                MobileProtocol::send(mp_raw, sid, &pkt, true);
            }
        }
    }

    pub unsafe fn tick_grenades(mp_raw: *mut Self) {
        if mp_raw.is_null() {
            return;
        }
        let mp = &mut *mp_raw;
        let now = crate::main_now_ms();
        let mut i = 0;
        while i < mp.grenades.len() {
            if !mp.grenades[i].active {
                i += 1;
                continue;
            }
            if now.saturating_sub(mp.grenades[i].last_ms) < 50 {
                i += 1;
                continue;
            }
            let g = &mut mp.grenades[i];
            g.last_ms = now;
            let start = [g.x, g.y, g.z];
            let end = [g.x + g.vx, g.y + g.vy, g.z + g.vz];
            let hit = crate::map::ray_trace_blocks(start, end);
            let despawn = hit.is_some();
            if let Some(hit_pos) = hit {
                // EntityGrenade::explode: position.y + height / 16
                let pos = [hit_pos[0], hit_pos[1] + 0.25 / 16.0, hit_pos[2]];
                let eid = g.entity_id;
                let item_id = g.item_id;
                let sids: Vec<u64> = mp
                    .peers
                    .iter()
                    .filter(|(_, p)| p.entity_id != 0)
                    .map(|(s, _)| *s)
                    .collect();
                if item_id != 758 {
                    let pkt = build_explosion(4.0, &[], pos, [0.0, 0.0, 0.0], 1.0, true);
                    for s in &sids {
                        MobileProtocol::send(mp_raw, *s, &pkt, true);
                    }
                }
                let mut remove = Vec::new();
                remove.push(0x0f);
                put_svarint(&mut remove, eid);
                for s in &sids {
                    MobileProtocol::send(mp_raw, *s, &remove, true);
                }
                mp.grenades[i].active = false;
                crate::log::info(&format!(
                    "[MobileGame] grenade {} exploded at ({:.1},{:.1},{:.1})",
                    eid, pos[0], pos[1], pos[2]
                ));
            } else {
                // EntityThrowable::onUpdate physics
                g.x = end[0];
                g.y = end[1];
                g.z = end[2];
                g.vx *= 0.99;
                g.vy *= 0.99;
                g.vz *= 0.99;
                g.vy -= 0.03;
                if g.y < -64.0 {
                    g.active = false;
                }
            }
            let _ = despawn;
            i += 1;
        }
    }

    pub unsafe fn send_play_sound(mp: *mut Self, target_sid: u64, sound_type: i32) {
        if mp.is_null() {
            return;
        }
        let mut pkt = Vec::new();
        pkt.push(0x2b);
        put_svarint(&mut pkt, sound_type);
        put_svarint(&mut pkt, 0);
        if target_sid == 0 {
            let sids: Vec<u64> = (*mp)
                .peers
                .iter()
                .map(|(s, _)| *s)
                .collect();
            for s in sids {
                MobileProtocol::send(mp, s, &pkt, true);
            }
        } else {
            MobileProtocol::send(mp, target_sid, &pkt, true);
        }
    }

    pub unsafe fn handle_use_item(mp: *mut Self, sid: u64, body: &[u8]) {
        // C2S UseItem (type 19): useType (int varint), blockPos (3 x int varint),
        // item id (int varint).
        let mut off = 0usize;
        let use_type = get_svarint(body, &mut off).unwrap_or(0);
        let _x = get_svarint(body, &mut off).unwrap_or(0);
        let _y = get_svarint(body, &mut off).unwrap_or(0);
        let _z = get_svarint(body, &mut off).unwrap_or(0);
        let mut item_id = get_svarint(body, &mut off).unwrap_or(0);
        let (peer_name, px, py, pz, held) = (*mp)
            .peers
            .get(&sid)
            .map(|p| (p.name.clone(), p.x, p.y, p.z, p.held_item))
            .unwrap_or((String::new(), 0.0, 0.0, 0.0, 0));
        if item_id == 0 {
            item_id = held;
        }
        crate::log::info(&format!(
            "[MobileGame] UseItem from {} ({}) useType={} item={} at ({:.1},{:.1},{:.1})",
            peer_name, sid, use_type, item_id, px, py, pz
        ));
        // Fire Lua event (rakssid, itemId) so scripts can allow/deny item use.
        let allowed = crate::lua::fire_event_common_item(sid, item_id);
        if !allowed {
            crate::log::info(&format!(
                "[MobileGame] UseItem denied by Lua for {} item={}",
                sid, item_id
            ));
            return;
        }
        // BMGO: useType 0 (ITEM_USE_TYPE_EASTABLE) eats the held food item.
        if use_type == 0 {
            let food_item = if MobileProtocol::food_stats(item_id).is_some() {
                item_id
            } else if MobileProtocol::food_stats(held).is_some() {
                held
            } else {
                0
            };
            if let Some((heal, sat_mod)) = MobileProtocol::food_stats(food_item) {
                let mut ate = false;
                if let Some(p) = (*mp).peers.get_mut(&sid) {
                    // canEat: only golden apple can be eaten with a full bar.
                    let client_food = MobileProtocol::client_item_id(food_item);
                    let can_eat = p.food_level < 20 || client_food == 66;
                    if can_eat {
                        if let Some(slot) = (0..36).find(|s| {
                            p.inv_item[*s] == food_item && p.inv_count[*s] > 0
                        }) {
                            p.food_level = (p.food_level + heal).min(20);
                            p.food_saturation = (p.food_saturation
                                + heal as f32 * sat_mod * 2.0)
                                .min(p.food_level as f32);
                            p.inv_count[slot] -= 1;
                            if p.inv_count[slot] <= 0 {
                                if client_food == 26 {
                                    // ItemSoup returns an empty bowl.
                                    p.inv_item[slot] = 281;
                                    p.inv_count[slot] = 1;
                                    if p.held_item == food_item {
                                        p.held_item = 281;
                                    }
                                } else {
                                    p.inv_item[slot] = 0;
                                    p.inv_count[slot] = 0;
                                    p.inv_clip[slot] = 0;
                                    p.inv_total[slot] = 0;
                                    if p.held_item == food_item {
                                        p.held_item = 0;
                                    }
                                }
                            }
                            ate = true;
                        }
                    }
                }
                if ate {
                    MobileProtocol::send_update_attribute(mp, sid);
                    MobileProtocol::send_inventory_to(mp, sid);
                    MobileProtocol::save_player_data(mp, sid);
                    crate::log::info(&format!(
                        "[MobileGame] {} ate item={} (+{} food)",
                        peer_name, food_item, heal
                    ));
                }
            }
        }
    }

    // Server item id = client item id + 256 (bread 297 -> 41, beefCooked 364 -> 108).
    fn client_item_id(item_id: i32) -> i32 {
        if item_id > 255 {
            item_id - 256
        } else {
            item_id
        }
    }

    // BMGO ItemFood stats: (healAmount, saturationModifier), keyed by client item id.
    fn food_stats(item_id: i32) -> Option<(i32, f32)> {
        match MobileProtocol::client_item_id(item_id) {
            4 => Some((4, 0.3)),
            26 => Some((6, 0.6)),
            41 => Some((5, 0.6)),
            63 => Some((3, 0.3)),
            64 => Some((8, 0.8)),
            66 => Some((4, 1.2)),
            93 => Some((2, 0.3)),
            94 => Some((5, 0.6)),
            101 => Some((2, 0.1)),
            104 => Some((2, 0.3)),
            107 => Some((3, 0.3)),
            108 => Some((8, 0.8)),
            109 => Some((2, 0.3)),
            110 => Some((6, 0.6)),
            111 => Some((4, 0.1)),
            119 => Some((2, 0.8)),
            135 => Some((4, 0.6)),
            136 => Some((1, 0.3)),
            137 => Some((6, 0.6)),
            138 => Some((2, 0.3)),
            140 => Some((6, 1.2)),
            144 => Some((8, 0.3)),
            156 => Some((5, 1.2)),
            246 => Some((6, 0.6)),
            247 => Some((6, 0.6)),
            248 => Some((6, 0.6)),
            _ => None,
        }
    }

    pub unsafe fn handle_change_item_in_hand(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let raw = get_svarint(body, &mut off).unwrap_or(0);
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        // The client sends either the slot index (0..35) or the item id.
        let item_id = if (0..36).contains(&raw) && peer.inv_item[raw as usize] != 0 {
            peer.inv_item[raw as usize]
        } else {
            raw
        };
        peer.held_item = item_id;
        let name = peer.name.clone();
        crate::log::info(&format!(
            "[MobileGame] change item in hand from {} ({}): raw={} -> item={}",
            name, sid, raw, item_id
        ));
        crate::lua::fire_event_ints(
            "PlayerChangeItemInHandEvent",
            &[sid as i64, item_id as i64, 0],
        );
    }

    pub unsafe fn handle_swap_item_position(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let Some(a) = get_svarint(body, &mut off) else { return };
        let Some(b) = get_svarint(body, &mut off) else { return };
        MobileProtocol::swap_inventory_slots(mp, sid, a, b);
        MobileProtocol::send_inventory_to(mp, sid);
        MobileProtocol::save_player_data(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] swap item slots from {}: {} <-> {}",
            sid, a, b
        ));
    }

    pub unsafe fn handle_drop_item_position(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let Some(slot) = get_svarint(body, &mut off) else { return };
        MobileProtocol::clear_inventory_slot(mp, sid, slot);
        MobileProtocol::send_inventory_to(mp, sid);
        MobileProtocol::save_player_data(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] drop item slot from {}: slot={}",
            sid, slot
        ));
    }

    pub unsafe fn handle_armor_change(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let slot = get_svarint(body, &mut off).unwrap_or(0);
        MobileProtocol::save_player_data(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] armor change from {}: arg={}",
            sid, slot
        ));
    }

    pub unsafe fn handle_gun_fire(mp: *mut Self, sid: u64, body: &[u8]) {
        let peer = (*mp).peers.get(&sid).cloned();
        let Some(peer) = peer else { return };
        // C2SPacketGunFireResult: all ints/bools are zigzag varints.
        let mut off = 0usize;
        let mut origin = [0f32; 3];
        let mut dir = [0f32; 3];
        let mut hit = [0f32; 3];
        let mut block_pos = [0i32; 3];
        for v in origin.iter_mut() {
            if off + 4 > body.len() {
                return;
            }
            *v = f32::from_le_bytes([body[off], body[off + 1], body[off + 2], body[off + 3]]);
            off += 4;
        }
        for v in dir.iter_mut() {
            if off + 4 > body.len() {
                return;
            }
            *v = f32::from_le_bytes([body[off], body[off + 1], body[off + 2], body[off + 3]]);
            off += 4;
        }
        let Some(result) = get_svarint(body, &mut off) else { return };
        for v in block_pos.iter_mut() {
            let Some(x) = get_svarint(body, &mut off) else { return };
            *v = x;
        }
        for v in hit.iter_mut() {
            if off + 4 > body.len() {
                return;
            }
            *v = f32::from_le_bytes([body[off], body[off + 1], body[off + 2], body[off + 3]]);
            off += 4;
        }
        let target_id = get_svarint(body, &mut off).unwrap_or(0);
        let _consume = get_svarint(body, &mut off).unwrap_or(0);
        let headshot = get_svarint(body, &mut off).unwrap_or(0);

        // Resolve the gun item id from the held item or inventory.
        let mut gun_item_id = peer.held_item;
        if gun_item_id == 0 || !(*mp).gun_max_bullet.contains_key(&gun_item_id) {
            for slot in 0..36 {
                let id = peer.inv_item[slot];
                if id != 0 && (*mp).gun_max_bullet.contains_key(&id) {
                    gun_item_id = id;
                    break;
                }
            }
        }
        if gun_item_id == 0 || !(*mp).gun_max_bullet.contains_key(&gun_item_id) {
            return;
        }

        // S2CPacketSyncGunFireResult (id 0x46)
        let mut pkt = vec![0x46];
        put_svarint(&mut pkt, peer.entity_id);
        put_svarint(&mut pkt, gun_item_id);
        for v in origin {
            put_float(&mut pkt, v);
        }
        for v in dir {
            put_float(&mut pkt, v);
        }
        put_svarint(&mut pkt, result);
        for v in block_pos {
            put_svarint(&mut pkt, v);
        }
        for v in hit {
            put_float(&mut pkt, v);
        }
        put_svarint(&mut pkt, target_id);
        put_svarint(&mut pkt, headshot);
        // BMGO sendPacketToTrackingPlayers(entityId, packet, true)
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] {} gun fire (gun={} result={} target={} headshot={})",
            peer.name, gun_item_id, result, target_id, headshot
        ));
    }

    unsafe fn handle_player_action(mp: *mut Self, sid: u64, body: &[u8]) {
        if body.is_empty() {
            return;
        }
        let raw_action = body[0];
        let mut act_off = 0usize;
        let action_type = get_svarint(body, &mut act_off).unwrap_or(raw_action as i32);
        if let Some(p) = (*mp).peers.get_mut(&sid) {
            match action_type {
                4 => p.sprinting = true,
                5 => p.sprinting = false,
                _ => {}
            }
        }
        let (name, has_pos) = (*mp)
            .peers
            .get(&sid)
            .map(|p| (p.name.clone(), p.has_position))
            .unwrap_or((String::new(), false));
        crate::log::info(&format!(
            "[MobileGame] player action {}: type=0x{:02x}",
            name, action_type
        ));
        if (raw_action == 0x00 || raw_action == 0x02) && has_pos {
            if let Some(p) = (*mp).peers.get(&sid).cloned() {
                MobileProtocol::confirm_block_break(mp, sid, &p);
            }
        }
    }

    unsafe fn handle_select_role(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let mut role = 0i32;
        if !body.is_empty() {
            role = match get_svarint(body, &mut off) {
                Some(v) => v,
                None => body[0] as i32,
            };
        }
        if !(1..=3).contains(&role) {
            role = 2;
        }
        let name = (*mp)
            .peers
            .get(&sid)
            .map(|p| p.name.clone())
            .unwrap_or_default();
        crate::log::info(&format!(
            "[MobileGame] select role from {}: role={} ({} bytes: {})",
            name,
            role,
            body.len(),
            hex_dump(body)
        ));
        MobileProtocol::save_player_data(mp, sid);
        crate::lua::fire_event_ints("PlayerSelectRoleEvent", &[sid as i64, role as i64]);
        MobileProtocol::send_currency(mp, sid);
        MobileProtocol::save_player_data(mp, sid);
        MobileProtocol::send_inventory_to(mp, sid);
        let vehicle_id = (*mp).peers.get(&sid).map(|p| p.vehicle_id).unwrap_or(0);
        if vehicle_id != 0 {
            if let Some(v) = (*mp).vehicles.remove(&vehicle_id) {
                let mut despawn = vec![0x0f];
                put_svarint(&mut despawn, v.entity_id);
                let sids: Vec<u64> = (*mp)
                    .peers
                    .iter()
                    .filter(|(s, p)| **s != sid && p.entity_id != 0)
                    .map(|(s, _)| *s)
                    .collect();
                for s in sids {
                    MobileProtocol::send(mp, s, &despawn, true);
                }
            }
            if let Some(p) = (*mp).peers.get_mut(&sid) {
                p.vehicle_id = 0;
            }
        }
        MobileProtocol::send_init_money(mp, sid);
    }

    unsafe fn handle_block_break(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let Some(x) = get_svarint(body, &mut off) else {
            let name = (*mp).peers.get(&sid).map(|p| p.name.clone()).unwrap_or_default();
            crate::log::info(&format!(
                "[MobileGame] block break from {} (invalid payload, {} bytes): {}",
                name,
                body.len(),
                hex_dump(body)
            ));
            return;
        };
        let Some(y) = get_svarint(body, &mut off) else { return };
        let Some(z) = get_svarint(body, &mut off) else { return };
        let name = if let Some(p) = (*mp).peers.get_mut(&sid) {
            p.has_break_pos = true;
            p.break_x = x;
            p.break_y = y;
            p.break_z = z;
            p.name.clone()
        } else {
            String::new()
        };
        crate::log::info(&format!(
            "[MobileGame] start break from {} at ({},{},{})",
            name, x, y, z
        ));
    }

    unsafe fn handle_activate_block(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let Some(x) = get_svarint(body, &mut off) else {
            let name = (*mp).peers.get(&sid).map(|p| p.name.clone()).unwrap_or_default();
            crate::log::info(&format!(
                "[MobileGame] activate block from {} (invalid payload, {} bytes): {}",
                name,
                body.len(),
                hex_dump(body)
            ));
            return;
        };
        let Some(y) = get_svarint(body, &mut off) else { return };
        let Some(z) = get_svarint(body, &mut off) else { return };
        let (name, entity_id) = (*mp)
            .peers
            .get(&sid)
            .map(|p| (p.name.clone(), p.entity_id))
            .unwrap_or((String::new(), 0));
        crate::log::info(&format!(
            "[MobileGame] activate block from {} at ({},{},{})",
            name, x, y, z
        ));
        if MobileProtocol::try_open_lua_chest(mp, sid, x, y, z) {
            return;
        }
        MobileProtocol::toggle_door(mp, x, y, z);
        if entity_id != 0 {
            crate::lua::fire_event_door(entity_id, x, y, z);
        }
    }

    unsafe fn toggle_door(mp: *mut Self, x: i32, y: i32, z: i32) {
        let hit = (*mp)
            .scripted_blocks
            .iter()
            .find(|b| b.x == x && b.y == y && b.z == z)
            .cloned();
        let Some(hit) = hit else {
            crate::log::info(&format!(
                "[MobileGame] activate: ({},{},{}) is not a door",
                x, y, z
            ));
            return;
        };
        if !(hit.id == 241 || hit.id == 242 || hit.id == 243) {
            crate::log::info(&format!(
                "[MobileGame] activate: ({},{},{}) is not a door",
                x, y, z
            ));
            return;
        }
        let base_y = if (hit.meta & 8) != 0 { y - 1 } else { y };
        let lower_pos = (*mp)
            .scripted_blocks
            .iter()
            .position(|b| b.x == x && b.y == base_y && b.z == z);
        let Some(lower_pos) = lower_pos else {
            crate::log::info(&format!(
                "[MobileGame] activate: ({},{},{}) lower half missing",
                x, base_y, z
            ));
            return;
        };
        let upper_pos = (*mp)
            .scripted_blocks
            .iter()
            .position(|b| b.x == x && b.y == base_y + 1 && b.z == z);
        (&mut (*mp).scripted_blocks)[lower_pos].meta ^= 4;
        if let Some(up) = upper_pos {
            (&mut (*mp).scripted_blocks)[up].meta ^= 4;
        }
        let lower = (&(*mp).scripted_blocks)[lower_pos].clone();
        let upper = upper_pos.map(|p| (&(*mp).scripted_blocks)[p].clone());
        let mut packet = Vec::new();
        packet.push(ID_BLOCK_UPDATE);
        put_uvarint(&mut packet, if upper.is_some() { 4 } else { 2 });
        let put_entry = |packet: &mut Vec<u8>, b: &ScriptedBlock| {
            put_svarint(packet, b.x);
            put_svarint(packet, b.y);
            put_svarint(packet, b.z);
            let packed = (((b.meta & 0xF) << 12) | (b.id & 0xFFF)) as u16;
            let zigzag = (packed << 1) ^ (packed >> 15);
            put_uvarint(packet, zigzag as u32);
        };
        put_entry(&mut packet, &lower);
        if let Some(ref up) = upper {
            put_entry(&mut packet, up);
        }
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &packet, true);
        }
        crate::log::info(&format!(
            "[MobileGame] door at ({},{},{}) toggled (lower meta={} upper meta={})",
            x,
            y,
            z,
            lower.meta,
            upper.map(|u| u.meta).unwrap_or(-1)
        ));
    }

    unsafe fn handle_block_action(mp: *mut Self, sid: u64, body: &[u8]) {
        let name = (*mp).peers.get(&sid).map(|p| p.name.clone()).unwrap_or_default();
        crate::log::info(&format!(
            "[MobileGame] block action from {} ({} bytes): {}",
            name,
            body.len(),
            hex_dump(body)
        ));
    }

    unsafe fn try_open_lua_chest(mp: *mut Self, sid: u64, x: i32, y: i32, z: i32) -> bool {
        let key = chest_key(x, y, z);
        match crate::lua::open_lua_chest(x, y, z, sid) {
            Some(items) if !items.is_empty() => {
                (*mp).open_chests.insert(key, items.clone());
                MobileProtocol::send_lua_chest_contents(mp, sid, x, y, z, &items);
                crate::log::info(&format!(
                    "[MobileGame] -> lua chest inventory to {} at ({},{},{}) with {} items",
                    sid,
                    x,
                    y,
                    z,
                    items.len()
                ));
                true
            }
            _ => {
                if let Some(cached) = (*mp).open_chests.get(&key).cloned() {
                    MobileProtocol::send_lua_chest_contents(mp, sid, x, y, z, &cached);
                    return true;
                }
                false
            }
        }
    }

    unsafe fn send_lua_chest_contents(mp: *mut Self, sid: u64, x: i32, y: i32, z: i32, items: &[ChestItem]) {
        let mut pkt = Vec::new();
        pkt.push(0x20);
        put_svarint(&mut pkt, -1);
        put_svarint(&mut pkt, x);
        put_svarint(&mut pkt, y);
        put_svarint(&mut pkt, z);
        put_svarint(&mut pkt, 0);
        put_float(&mut pkt, 0.0);
        put_float(&mut pkt, 0.0);
        put_float(&mut pkt, 0.0);
        put_uvarint(&mut pkt, (items.len() as u32) * 2);
        for it in items {
            let valid = it.id != 0 && it.num > 0;
            put_uvarint(&mut pkt, if valid { 2 } else { 0 });
            put_svarint(&mut pkt, it.id);
            put_svarint(&mut pkt, it.num);
            put_svarint(&mut pkt, it.meta);
            put_svarint(&mut pkt, 0);
            put_svarint(&mut pkt, 0);
            put_svarint(&mut pkt, it.slot);
            put_uvarint(&mut pkt, 0);
        }
        MobileProtocol::send(mp, sid, &pkt, true);
    }

    unsafe fn handle_exchange_item_stack(mp: *mut Self, sid: u64, body: &[u8]) {
        let mut off = 0usize;
        let Some(to_chest) = get_svarint(body, &mut off) else { return };
        let Some(touch_time) = get_svarint(body, &mut off) else { return };
        let Some(index) = get_svarint(body, &mut off) else { return };
        let Some(_face) = get_svarint(body, &mut off) else { return };
        if off + 12 > body.len() {
            return;
        }
        off += 12;
        let Some(x) = get_svarint(body, &mut off) else { return };
        let Some(y) = get_svarint(body, &mut off) else { return };
        let Some(z) = get_svarint(body, &mut off) else { return };
        crate::log::info(&format!(
            "[MobileGame] exchange item from {}: toChest={} index={} touch={} at ({},{},{})",
            sid, to_chest, index, touch_time, x, y, z
        ));
        let key = chest_key(x, y, z);
        if !(*mp).open_chests.contains_key(&key) {
            MobileProtocol::try_open_lua_chest(mp, sid, x, y, z);
            if !(*mp).open_chests.contains_key(&key) {
                return;
            }
        }
        if to_chest != 0 {
            return;
        }
        let amount = if touch_time == 0 {
            1
        } else {
            (touch_time / 25).max(1)
        };
        let mut took_item: Option<(i32, i32)> = None;
        if let Some(items) = (*mp).open_chests.get_mut(&key) {
            if let Some(pos) = items.iter().position(|it| it.slot == index) {
                let take = amount.min(items[pos].num);
                if take > 0 {
                    let id = items[pos].id;
                    took_item = Some((id, take));
                    if items[pos].num > take {
                        items[pos].num -= take;
                    } else {
                        items.remove(pos);
                    }
                }
            }
        }
        let items = (*mp).open_chests.get(&key).cloned().unwrap_or_default();
        MobileProtocol::send_lua_chest_contents(mp, sid, x, y, z, &items);
        if let Some((id, take)) = took_item {
            if let Some(peer) = (*mp).peers.get_mut(&sid) {
                MobileProtocol::give_item(peer, id, take);
            }
            MobileProtocol::send_inventory_to(mp, sid);
            MobileProtocol::save_player_data(mp, sid);
        }
    }

    unsafe fn confirm_block_break(mp: *mut Self, sid: u64, peer: &Peer) {
        if !peer.has_break_pos {
            return;
        }
        let (x, y, z) = (peer.break_x, peer.break_y, peer.break_z);
        let scripted = (*mp)
            .scripted_blocks
            .iter()
            .find(|b| b.x == x && b.y == y && b.z == z)
            .cloned();
        let block_id = scripted.as_ref().map(|b| b.id).unwrap_or(0);
        let allowed = crate::lua::fire_event_block_break(sid, block_id, x, y, z);
        if !allowed {
            if let Some(orig) = scripted {
                // Flash air, then restore the known block shortly after.
                MobileProtocol::broadcast_block_update(mp, x, y, z, 0, 0);
                let restore = build_block_update(x, y, z, orig.id, orig.meta);
                let pending = (restore, crate::main_now_ms() + 100);
                crate::push_delayed_block(pending);
                crate::log::info(&format!(
                    "[MobileGame] break denied from {} at ({},{},{}) (id={}), flashed block for 0.1 s",
                    peer.name, x, y, z, block_id
                ));
                return;
            }
            let mut fail = vec![0x61];
            put_uvarint(&mut fail, 0);
            put_svarint(&mut fail, 1);
            MobileProtocol::send(mp, sid, &fail, true);
            crate::log::info(&format!(
                "[MobileGame] break denied from {} at ({},{},{}) (id={}, no block data)",
                peer.name, x, y, z, block_id
            ));
            return;
        }
        MobileProtocol::add_scripted_block(mp, x, y, z, 0, 0);
        crate::log::info(&format!(
            "[MobileGame] finish break from {} at ({},{},{}) -> air (id={} allowed)",
            peer.name, x, y, z, block_id
        ));
    }

    pub unsafe fn broadcast_block_update(mp: *mut Self, x: i32, y: i32, z: i32, id: i32, meta: i32) {
        let packet = build_block_update(x, y, z, id, meta);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &packet, true);
        }
    }

    fn mobile_shop_group_name(name: &str) -> &'static str {
        if name.is_empty() {
            return "gui.shop.tab.others";
        }
        const KNOWN: &[&str] = &[
            "gui.shop.tab.tool",
            "gui.shop.tab.armor",
            "gui.shop.tab.arms",
            "gui.shop.tab.block",
            "gui.shop.tab.food",
            "gui.shop.tab.others",
            "gui.shop.tab.upgrade",
            "gui.shop.tab.color",
            "gui.shop.tab.wood",
            "gui.shop.tab.stone",
            "gui.shop.tab.metal",
            "gui.shop.tab.skill.book",
            "gui.shop.tab.skill.book.fragmentation",
            "gui.shop.tab.sell",
            "gui.shop.tab.equipment.set",
            "gui.shop.tab.enchantment",
        ];
        if KNOWN.contains(&name) {
            return KNOWN.iter().find(|k| **k == name).unwrap();
        }
        if name == "gui.shop.tab.potion" {
            return "gui.shop.tab.food";
        }
        if name == "gui.shop.tab.suit" {
            return "gui.shop.tab.equipment.set";
        }
        "gui.shop.tab.others"
    }

    pub unsafe fn add_goods_group(mp: *mut Self, category: i32, icon: &str, name: &str) {
        let g = GoodsGroup {
            index: (*mp).goods_groups.len() as i32,
            category,
            icon: icon.to_string(),
            name: MobileProtocol::mobile_shop_group_name(name).to_string(),
            goods: Vec::new(),
        };
        (*mp).goods_groups.push(g);
    }

    pub unsafe fn add_goods(mp: *mut Self, category: i32, good: Good) {
        if let Some(g) = (*mp).goods_groups.iter_mut().find(|g| g.category == category) {
            let mut gg = good;
            gg.index = g.goods.len() as i32;
            if gg.unique_id == 0 {
                gg.unique_id = (*mp).next_goods_unique_id;
                (*mp).next_goods_unique_id += 1;
            }
            g.goods.push(gg);
            return;
        }
        crate::log::warn(&format!(
            "[MobileGame] shop: addGoods for unknown category {}",
            category
        ));
    }

    pub unsafe fn add_respawn_goods(mp: *mut Self, mut good: RespawnGood) {
        if good.index == 0 && !(*mp).respawn_goods.is_empty() {
            good.index = (*mp).respawn_goods.len() as i32;
        }
        (*mp).respawn_goods.push(good);
    }

    pub unsafe fn send_shop_to(mp: *mut Self, sid: u64) {
        let mut pkt = Vec::new();
        pkt.push(0x42);
        put_uvarint(&mut pkt, ((*mp).goods_groups.len() as u32) * 2);
        for g in &(*mp).goods_groups {
            put_svarint(&mut pkt, g.index);
            put_svarint(&mut pkt, g.category);
            put_string(&mut pkt, &g.icon);
            put_string(&mut pkt, &g.name);
            put_uvarint(&mut pkt, (g.goods.len() as u32) * 2);
            for gd in &g.goods {
                put_svarint(&mut pkt, gd.unique_id);
                put_svarint(&mut pkt, gd.index);
                put_svarint(&mut pkt, gd.item_id);
                put_svarint(&mut pkt, gd.item_meta);
                put_svarint(&mut pkt, gd.item_num);
                put_svarint(&mut pkt, gd.coin_id);
                put_svarint(&mut pkt, gd.blockymods_price);
                put_svarint(&mut pkt, gd.blockman_price);
                put_svarint(&mut pkt, gd.limit);
                put_string(&mut pkt, &gd.desc);
            }
        }
        put_uvarint(&mut pkt, ((*mp).respawn_goods.len() as u32) * 2);
        for rg in &(*mp).respawn_goods {
            put_svarint(&mut pkt, rg.unique_id);
            put_svarint(&mut pkt, rg.index);
            put_svarint(&mut pkt, rg.time);
            put_svarint(&mut pkt, rg.coin_id);
            put_svarint(&mut pkt, rg.blockymods_price);
            put_svarint(&mut pkt, rg.blockman_price);
            put_svarint(&mut pkt, rg.times);
        }
        MobileProtocol::send(mp, sid, &pkt, true);
        crate::log::info(&format!(
            "[MobileGame] -> shop to {} ({} groups, {} respawn)",
            sid,
            (*mp).goods_groups.len(),
            (*mp).respawn_goods.len()
        ));
    }

    pub unsafe fn change_clothes(mp: *mut Self, sid: u64, part: &str, actor_id: i32) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        match part {
            "custom_hair" => peer.hair_id = actor_id,
            "custom_face" => peer.face_id = actor_id,
            "clothes_tops" => peer.tops_id = actor_id,
            "clothes_pants" => peer.pants_id = actor_id,
            "custom_shoes" => peer.shoes_id = actor_id,
            "custom_glasses" => peer.glasses_id = actor_id,
            "custom_scarf" => peer.scarf_id = actor_id,
            "custom_wing" => peer.wing_id = actor_id,
            "custom_hat" => peer.hat_id = actor_id,
            "custom_decorate_hat" => peer.decorate_hat_id = actor_id,
            "custom_hand" => peer.arm_id = actor_id,
            "custom_tail" => peer.tail_id = actor_id,
            "custom_wing_flag" => peer.extra_wing_id = actor_id,
            "custom_foot_halo" => peer.foot_halo_id = actor_id,
            "custom_back_effect" => peer.back_effect_id = actor_id,
            "custom_crown" => peer.crown_id = actor_id,
            "custom_head_effect" => peer.head_effect_id = actor_id,
            "custom_bag" => peer.bag_id = actor_id,
            _ => {}
        }
        MobileProtocol::send_user_attr(mp, sid);
    }

    pub unsafe fn reset_clothes(mp: *mut Self, sid: u64) {
        if let Some(peer) = (*mp).peers.get_mut(&sid) {
            peer.face_id = 0;
            peer.hair_id = 0;
            peer.tops_id = 0;
            peer.pants_id = 0;
            peer.shoes_id = 0;
            peer.glasses_id = 0;
            peer.scarf_id = 0;
            peer.wing_id = 0;
            peer.hat_id = 0;
            peer.decorate_hat_id = 0;
            peer.arm_id = 0;
            peer.tail_id = 0;
            peer.extra_wing_id = 0;
            peer.foot_halo_id = 0;
            peer.back_effect_id = 0;
            peer.crown_id = 0;
            peer.head_effect_id = 0;
            peer.bag_id = 0;
        }
        MobileProtocol::send_user_attr(mp, sid);
    }

    pub unsafe fn set_player_team(mp: *mut Self, sid: u64, team: i32) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        peer.team_id = team;
        let platform = peer.platform_user_id;
        let mut pkt = vec![0x3e];
        put_svarint64(&mut pkt, platform as i64);
        put_svarint(&mut pkt, team);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &pkt, true);
        }
        crate::log::info(&format!(
            "[MobileGame] -> change player team {} -> {} to {} peer(s)",
            platform,
            team,
            (*mp).peers.len()
        ));
    }

    pub unsafe fn set_player_money(mp: *mut Self, sid: u64, money: i64) {
        let Some(peer) = (*mp).peers.get_mut(&sid) else { return };
        peer.money = money;
        MobileProtocol::send_currency(mp, sid);
        MobileProtocol::notify_currency_change(mp, sid);
        crate::log::info(&format!(
            "[MobileGame] -> set cash {} -> {}",
            sid, money
        ));
    }

    pub unsafe fn send_currency(mp: *mut Self, sid: u64) {
        let Some(peer) = (*mp).peers.get(&sid) else { return };
        let mut pkt = vec![73];
        put_svarint64(&mut pkt, peer.money.max(0));
        MobileProtocol::send(mp, sid, &pkt, true);
    }

    pub unsafe fn add_player_money(mp: *mut Self, sid: u64, delta: i64) {
        let Some(peer) = (*mp).peers.get(&sid) else { return };
        let next = peer.money + delta;
        MobileProtocol::set_player_money(mp, sid, next);
    }

    pub unsafe fn notify_currency_change(mp: *mut Self, sid: u64) {
        let (in_notify, money) = match (*mp).peers.get(&sid) {
            Some(p) => (p.in_currency_notify, p.money),
            None => return,
        };
        if in_notify {
            return;
        }
        if let Some(p) = (*mp).peers.get_mut(&sid) {
            p.in_currency_notify = true;
        }
        crate::lua::fire_event_ints("PlayerCurrencyChangeEvent", &[sid as i64, money]);
        if let Some(p) = (*mp).peers.get_mut(&sid) {
            p.in_currency_notify = false;
        }
    }

    pub unsafe fn get_player_money(mp: *mut Self, sid: u64) -> i64 {
        (*mp).peers.get(&sid).map(|p| p.money).unwrap_or(0)
    }

    pub unsafe fn get_player_position(mp: *mut Self, sid: u64) -> Option<(f32, f32, f32)> {
        let p = (*mp).peers.get(&sid)?;
        if p.has_position {
            Some((p.x, p.y, p.z))
        } else {
            Some((p.x, p.y, p.z))
        }
    }

    pub unsafe fn send_show_personal_shop(mp: *mut Self, sid: u64) {
        if (*mp).peers.contains_key(&sid) {
            MobileProtocol::send_shop_to(mp, sid);
        } else {
            let sids: Vec<u64> = (*mp)
                .peers
                .iter()
                .filter(|(_, p)| p.entity_id != 0)
                .map(|(s, _)| *s)
                .collect();
            for s in sids {
                MobileProtocol::send_shop_to(mp, s);
            }
        }
        let pkt = vec![0xac];
        if (*mp).peers.contains_key(&sid) {
            MobileProtocol::send(mp, sid, &pkt, true);
        } else {
            let sids: Vec<u64> = (*mp)
                .peers
                .iter()
                .filter(|(_, p)| p.entity_id != 0)
                .map(|(s, _)| *s)
                .collect();
            for s in sids {
                MobileProtocol::send(mp, s, &pkt, true);
            }
        }
        crate::log::info(&format!(
            "[MobileGame] -> show personal shop to {}",
            sid
        ));
    }

    pub unsafe fn send_user_attr(mp: *mut Self, sid: u64) {
        let Some(peer) = (*mp).peers.get(&sid) else { return };
        let packet = build_user_attr_2018(peer);
        let sids: Vec<u64> = (*mp)
            .peers
            .iter()
            .filter(|(_, p)| p.entity_id != 0)
            .map(|(s, _)| *s)
            .collect();
        for s in sids {
            MobileProtocol::send(mp, s, &packet, true);
        }
    }
}
