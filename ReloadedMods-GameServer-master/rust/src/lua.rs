#![allow(unsafe_op_in_unsafe_fn)]
use mlua::{Function, Lua, MultiValue, Table, Value};
use std::cell::RefCell;
use std::fs;
use std::rc::Rc;

use crate::mobile::{ChestItem, Good, MobileProtocol, RespawnGood};

static mut LUA: *const Lua = std::ptr::null();
static mut DB_GAME_TYPE: Option<String> = None;

fn set_db_game_type(s: &str) {
    unsafe {
        DB_GAME_TYPE = Some(if s.is_empty() { "default".to_string() } else { s.to_string() });
    }
}

fn db_game_type() -> String {
    unsafe { DB_GAME_TYPE.clone().unwrap_or_else(|| "default".to_string()) }
}

pub fn lua() -> &'static Lua {
    unsafe { &*LUA }
}

fn log_err(event: &str, err: &str) {
    crate::log::error(&format!("[Lua event {}] {}", event, err));
}

fn event_callback(l: &Lua, name: &str) -> Option<Function> {
    let globals = l.globals();
    let callbacks: Result<Table, _> = globals.get("__event_callbacks");
    let callbacks = callbacks.ok()?;
    let v: Value = callbacks.get(name).ok()?;
    match v {
        Value::Function(f) => Some(f),
        _ => None,
    }
}

pub fn fire_event_ints(name: &str, args: &[i64]) {
    let l = lua();
    let Some(f) = event_callback(l, name) else { return };
    let vals: MultiValue = args.iter().map(|v| Value::Integer(*v)).collect();
    if let Err(e) = f.call::<MultiValue>(vals) {
        log_err(name, &e.to_string());
    }
}

pub fn fire_event_throwable_item(sid: u64, item_id: i32) -> bool {
    let l = lua();
    let Some(f) = event_callback(l, "PlayerUseThrowableItemEvent") else { return true };
    let args: MultiValue = vec![Value::Integer(item_id as i64)].into_iter().collect();
    match f.call::<Value>(args) {
        Ok(v) => match v {
            Value::Boolean(b) => b,
            Value::Nil => true,
            Value::Integer(i) => i != 0,
            Value::Number(n) => n != 0.0,
            _ => true,
        },
        Err(e) => {
            log_err("PlayerUseThrowableItemEvent", &e.to_string());
            true
        }
    }
}

pub fn fire_event_common_item(sid: u64, item_id: i32) -> bool {
    let l = lua();
    let Some(f) = event_callback(l, "PlayerUseCommonItemEvent") else { return true };
    let args: MultiValue = vec![Value::Integer(sid as i64), Value::Integer(item_id as i64)]
        .into_iter()
        .collect();
    match f.call::<Value>(args) {
        Ok(v) => match v {
            Value::Boolean(b) => b,
            Value::Nil => true,
            Value::Integer(i) => i != 0,
            Value::Number(n) => n != 0.0,
            _ => true,
        },
        Err(e) => {
            log_err("PlayerUseCommonItemEvent", &e.to_string());
            true
        }
    }
}

pub fn fire_event_door(entity_id: i32, x: i32, y: i32, z: i32) {
    let l = lua();
    let Some(f) = event_callback(l, "PlayerOpenDoorEvent") else { return };
    let Ok(tbl) = l.create_table() else { return };
    let _ = tbl.set("x", x);
    let _ = tbl.set("y", y);
    let _ = tbl.set("z", z);
    let args: MultiValue = vec![Value::Integer(entity_id as i64), Value::Table(tbl)].into_iter().collect();
    if let Err(e) = f.call::<MultiValue>(args) {
        log_err("PlayerOpenDoorEvent", &e.to_string());
    }
}

pub fn fire_event_block_break(sid: u64, block_id: i32, x: i32, y: i32, z: i32) -> bool {
    let l = lua();
    let Some(f) = event_callback(l, "BlockBreakEvent") else { return true };
    let Ok(tbl) = l.create_table() else { return true };
    let _ = tbl.set("x", x);
    let _ = tbl.set("y", y);
    let _ = tbl.set("z", z);
    let args: MultiValue = vec![
        Value::Integer(sid as i64),
        Value::Integer(block_id as i64),
        Value::Table(tbl),
    ]
    .into_iter()
    .collect();
    match f.call::<Value>(args) {
        Ok(v) => match v {
            Value::Boolean(b) => b,
            Value::Nil => false,
            Value::Integer(i) => i != 0,
            Value::Number(n) => n != 0.0,
            _ => false,
        },
        Err(e) => {
            log_err("BlockBreakEvent", &e.to_string());
            true
        }
    }
}

pub fn open_lua_chest(x: i32, y: i32, z: i32, sid: u64) -> Option<Vec<ChestItem>> {
    let l = lua();
    let f = event_callback(l, "ChestOpenEvent")?;
    let items: Rc<RefCell<Vec<ChestItem>>> = Rc::new(RefCell::new(Vec::new()));

    let pos = l.create_table().ok()?;
    let _ = pos.set("x", x);
    let _ = pos.set("y", y);
    let _ = pos.set("z", z);

    let inv = l.create_table().ok()?;

    let it_clear = items.clone();
    let clear = l
        .create_function(move |_, _: MultiValue| -> mlua::Result<()> {
            it_clear.borrow_mut().clear();
            Ok(())
        })
        .ok()?;
    let _ = inv.set("clearChest", clear);

    let it_set = items.clone();
    let init_by_item = l
        .create_function(move |_, args: MultiValue| -> mlua::Result<()> {
            let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
            let slot = val_i64(args.get(base)).unwrap_or(0) as i32;
            let id = val_i64(args.get(base + 1)).unwrap_or(0) as i32;
            let num = val_i64(args.get(base + 2)).unwrap_or(0) as i32;
            let meta = val_i64(args.get(base + 3)).unwrap_or(0) as i32;
            let mut v = it_set.borrow_mut();
            if let Some(it) = v.iter_mut().find(|it| it.slot == slot) {
                it.id = id;
                it.num = num;
                it.meta = meta;
            } else {
                v.push(ChestItem { slot, id, num, meta });
            }
            Ok(())
        })
        .ok()?;
    let _ = inv.set("initByItem", init_by_item);

    let it_add = items.clone();
    let add_item = l
        .create_function(move |_, args: MultiValue| -> mlua::Result<()> {
            let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
            let id = val_i64(args.get(base)).unwrap_or(0) as i32;
            let num = val_i64(args.get(base + 1)).unwrap_or(0) as i32;
            let meta = val_i64(args.get(base + 2)).unwrap_or(0) as i32;
            let mut v = it_add.borrow_mut();
            let slot = v.len() as i32;
            v.push(ChestItem { slot, id, num, meta });
            Ok(())
        })
        .ok()?;
    let _ = inv.set("addItem", add_item);

    let args: MultiValue = vec![
        Value::Table(pos),
        Value::Table(inv),
        Value::Integer(sid as i64),
    ]
    .into_iter()
    .collect();
    if let Err(e) = f.call::<MultiValue>(args) {
        log_err("ChestOpenEvent", &e.to_string());
    }
    let out = items.borrow().clone();
    Some(out)
}

// ---------------------------------------------------------------------------
// value helpers
// ---------------------------------------------------------------------------
fn val_i64(v: Option<&Value>) -> Option<i64> {
    match v? {
        Value::Integer(i) => Some(*i),
        Value::Number(n) => Some(*n as i64),
        Value::String(s) => s.to_str().ok()?.trim().parse::<i64>().ok(),
        _ => None,
    }
}

fn val_f32(v: Option<&Value>) -> Option<f32> {
    match v? {
        Value::Integer(i) => Some(*i as f32),
        Value::Number(n) => Some(*n as f32),
        Value::String(s) => s.to_str().ok()?.trim().parse::<f32>().ok(),
        _ => None,
    }
}

fn val_string(v: Option<&Value>) -> Option<String> {
    match v? {
        Value::String(s) => Some(s.to_str().ok()?.to_string()),
        Value::Integer(i) => Some(i.to_string()),
        Value::Number(n) => Some(n.to_string()),
        _ => None,
    }
}

fn arg_i64(args: &MultiValue, idx: usize, def: i64) -> i64 {
    val_i64(args.get(idx)).unwrap_or(def)
}

fn table_i64(t: &Table, key: &str, def: i64) -> i64 {
    val_i64(t.get::<Value>(key).ok().as_ref()).unwrap_or(def)
}

fn table_str(t: &Table, key: &str) -> String {
    val_string(t.get::<Value>(key).ok().as_ref()).unwrap_or_default()
}

fn make_noop(l: &Lua) -> Function {
    l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })
        .expect("create noop")
}

fn make_stub_table(l: &Lua) -> Table {
    let t = l.create_table().expect("create stub");
    let noop = make_noop(l);
    let _ = t.set("registerCallBack", noop);
    let meta = l.create_table().expect("create meta");
    let noop_factory = l
        .create_function(|l, _: MultiValue| -> mlua::Result<Function> {
            let noop = l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })?;
            Ok(noop)
        })
        .expect("create noop factory");
    let _ = meta.set("__index", noop_factory);
    let _ = t.set_metatable(Some(meta));
    t
}

struct ArgReader {
    lua: *const Lua,
}

impl ArgReader {
    fn new(l: &Lua) -> Self {
        ArgReader { lua: l as *const Lua }
    }
    fn l(&self) -> &'static Lua {
        unsafe { &*self.lua }
    }
}

// ---------------------------------------------------------------------------
// database delivery
// ---------------------------------------------------------------------------
pub fn deliver_db_data(user_id: i64, sub_key: i32, data: &str) {
    let l = lua();
    let Some(f) = event_callback(l, "GetDataFromDBEvent") else { return };
    let args: MultiValue = vec![
        Value::Integer(user_id),
        Value::Integer(sub_key as i64),
        Value::String(l.create_string(data).unwrap_or_else(|_| l.create_string("").unwrap())),
    ]
    .into_iter()
    .collect();
    if let Err(e) = f.call::<MultiValue>(args) {
        log_err("GetDataFromDBEvent", &e.to_string());
    }
}

fn db_get(user_id: i64, sub_key: i32, game_type: &str) -> String {
    let data = crate::db::get_db_data(game_type, user_id, sub_key).unwrap_or_default();
    deliver_db_data(user_id, sub_key, &data);
    data
}

// ---------------------------------------------------------------------------
// Lua tables: client peer, entity proxy, inventory proxy
// ---------------------------------------------------------------------------
fn push_inventory_proxy(l: &Lua, sid: u64) -> mlua::Result<Table> {
    let t = l.create_table()?;
    let noop = make_noop(l);
    let _ = t.set("getInventoryEnderChest", noop.clone());

    let get_item_num = l.create_function(move |_, args: MultiValue| -> mlua::Result<i64> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mp = crate::mobile::mp();
        let n = if mp.is_null() {
            0
        } else {
            unsafe { MobileProtocol::inventory_item_count(mp, sid, item_id) }
        };
        Ok(n as i64)
    })?;
    let _ = t.set("getItemNum", get_item_num);

    let remove_item = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mut num = arg_i64(&args, base + 1, 1) as i32;
        if num <= 0 {
            num = 1;
        }
        let mp = crate::mobile::mp();
        if !mp.is_null() && item_id != 0 {
            unsafe {
                MobileProtocol::remove_item_from_inventory(mp, sid, item_id, num);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("removeItem", remove_item);

    let get_item = l.create_function(move |l, args: MultiValue| -> mlua::Result<Table> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let slot = arg_i64(&args, base, -1) as i32;
        let mp = crate::mobile::mp();
        let (id, _meta, num, bullets) = if mp.is_null() {
            (0, 0, 0, 0)
        } else {
            unsafe { MobileProtocol::inventory_stack_info(mp, sid, slot) }
        };
        let t = l.create_table()?;
        t.set("id", id)?;
        t.set("meta", 0)?;
        t.set("num", num)?;
        t.set("bullets", bullets)?;
        Ok(t)
    })?;
    let _ = t.set("getItem", get_item);

    let set_item = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let slot = arg_i64(&args, base, -1) as i32;
        let id = arg_i64(&args, base + 1, 0) as i32;
        let num = arg_i64(&args, base + 2, 0) as i32;
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::set_inventory_slot(mp, sid, slot, id, num);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("setItem", set_item);
    let _ = t.set("setItemStackInfo", make_noop(l));

    let add = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mut count = arg_i64(&args, base + 1, 1) as i32;
        if count <= 0 {
            count = 1;
        }
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::give_item_to(mp, sid, item_id, count);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("addItem", add);

    let add_stack = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let tbl_idx = if matches!(args.get(0), Some(Value::Table(_)))
            && matches!(args.get(1), Some(Value::Table(_)))
        {
            1
        } else {
            0
        };
        if let Some(Value::Table(tbl)) = args.get(tbl_idx) {
            let item_id = table_i64(tbl, "id", 0) as i32;
            let mut count = table_i64(tbl, "size", 0) as i32;
            if count == 0 {
                count = table_i64(tbl, "num", 0) as i32;
            }
            if count <= 0 {
                count = 1;
            }
            if item_id != 0 {
                let mp = crate::mobile::mp();
                if !mp.is_null() {
                    unsafe {
                        MobileProtocol::give_item_to(mp, sid, item_id, count);
                        MobileProtocol::send_inventory_to(mp, sid);
                        MobileProtocol::save_player_data(mp, sid);
                    }
                }
            }
        }
        Ok(())
    })?;
    let _ = t.set("addItemStackToInventory", add_stack);

    let add_inv = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mut count = arg_i64(&args, base + 1, 1) as i32;
        if count <= 0 {
            count = 1;
        }
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::give_item_to(mp, sid, item_id, count);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("addItemToInventory", add_inv);

    let clear = l.create_function(move |_, _: MultiValue| -> mlua::Result<()> {
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::clear_inventory(mp, sid);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("clear", clear);

    let stack_info = l.create_function(move |l, args: MultiValue| -> mlua::Result<Table> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let slot = arg_i64(&args, base, -1) as i32;
        let mp = crate::mobile::mp();
        let (id, _meta, num, bullets) = if mp.is_null() {
            (0, 0, 0, 0)
        } else {
            unsafe { MobileProtocol::inventory_stack_info(mp, sid, slot) }
        };
        let t = l.create_table()?;
        t.set("id", id)?;
        t.set("meta", 0)?;
        t.set("num", num)?;
        t.set("bullets", bullets)?;
        Ok(t)
    })?;
    let _ = t.set("getItemStackInfo", stack_info);
    Ok(t)
}

fn push_entity_proxy(l: &Lua, sid: u64) -> mlua::Result<Table> {
    let t = l.create_table()?;

    let inv_fn = l.create_function(move |l, _: MultiValue| -> mlua::Result<Table> {
        push_inventory_proxy(l, sid)
    })?;
    let _ = t.set("getInventory", inv_fn.clone());
    let _ = t.set("getInventoryEnderChest", inv_fn);

    let food = l.create_function(|l, _: MultiValue| -> mlua::Result<Table> {
        let t = l.create_table()?;
        let noop = l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })?;
        t.set("setFoodLevel", noop)?;
        let get = l.create_function(|_, _: MultiValue| -> mlua::Result<i64> { Ok(20) })?;
        t.set("getFoodLevel", get)?;
        Ok(t)
    })?;
    let _ = t.set("getFoodStats", food);

    let hash = l.create_function(move |_, _: MultiValue| -> mlua::Result<i32> {
        let mp = crate::mobile::mp();
        let eid = if !mp.is_null() {
            unsafe { (*mp).peers.get(&sid).map(|p| p.entity_id).unwrap_or(0) }
        } else {
            0
        };
        Ok(eid)
    })?;
    let _ = t.set("hashCode", hash);

    let add_item = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mut count = arg_i64(&args, base + 1, 1) as i32;
        if count <= 0 {
            count = 1;
        }
        crate::log::info(&format!(
            "[MobileGame] entityProxy:addItem sid={} itemId={} count={}",
            sid, item_id, count
        ));
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::give_item_to(mp, sid, item_id, count);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("addItem", add_item);

    let add_gun = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mut count = arg_i64(&args, base + 1, 1) as i32;
        if count <= 0 {
            count = 1;
        }
        let bullets = arg_i64(&args, base + 3, 0) as i32;
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::give_gun_item_to(mp, sid, item_id, count, bullets);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("addGunItem", add_gun);

    let equip_armor = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
        let item_id = arg_i64(&args, base, 0) as i32;
        let mp = crate::mobile::mp();
        if !mp.is_null() && item_id != 0 {
            unsafe {
                MobileProtocol::give_item_to(mp, sid, item_id, 1);
                MobileProtocol::send_inventory_to(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("equipArmor", equip_armor);

    let clear_inv = l.create_function(move |_, _: MultiValue| -> mlua::Result<()> {
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                MobileProtocol::clear_inventory(mp, sid);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("clearInv", clear_inv);

    let change_clothes = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let part = val_string(args.get(1)).unwrap_or_default();
        let actor = arg_i64(&args, 2, 0) as i32;
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe { MobileProtocol::change_clothes(mp, sid, &part, actor); }
        }
        Ok(())
    })?;
    let _ = t.set("changeClothes", change_clothes);

    let reset_clothes = l.create_function(move |_, _: MultiValue| -> mlua::Result<()> {
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe { MobileProtocol::reset_clothes(mp, sid); }
        }
        Ok(())
    })?;
    let _ = t.set("resetClothes", reset_clothes);

    let set_team = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let team = arg_i64(&args, 1, 0) as i32;
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe { MobileProtocol::set_player_team(mp, sid, team); }
        }
        Ok(())
    })?;
    let _ = t.set("setTeam", set_team);

    let get_currency = l.create_function(move |_, _: MultiValue| -> mlua::Result<i64> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe { MobileProtocol::get_player_money(mp, sid) }
        })
    })?;
    let _ = t.set("getCurrency", get_currency);

    let set_currency = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let money = arg_i64(&args, 1, 0);
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe { MobileProtocol::set_player_money(mp, sid, money); }
        }
        Ok(())
    })?;
    let _ = t.set("setCurrency", set_currency);

    let add_currency = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let delta = arg_i64(&args, 1, 0);
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe { MobileProtocol::add_player_money(mp, sid, delta); }
        }
        Ok(())
    })?;
    let _ = t.set("addCurrency", add_currency);

    let sub_currency = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let delta = arg_i64(&args, 1, 0);
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe {
                let mut next = MobileProtocol::get_player_money(mp, sid) - delta;
                if next < 0 {
                    next = 0;
                }
                MobileProtocol::set_player_money(mp, sid, next);
            }
        }
        Ok(())
    })?;
    let _ = t.set("subCurrency", sub_currency);

    let get_health = l.create_function(|_, _: MultiValue| -> mlua::Result<f64> { Ok(20.0) })?;
    let _ = t.set("getHealth", get_health);

    let get_position = l.create_function(move |l, _: MultiValue| -> mlua::Result<Table> {
        let (x, y, z) = {
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe {
                    (*mp)
                        .peers
                        .get(&sid)
                        .map(|p| (p.x, p.y, p.z))
                        .unwrap_or((0.0, 0.0, 0.0))
                }
            } else {
                (0.0, 0.0, 0.0)
            }
        };
        let t = l.create_table()?;
        t.set("x", x)?;
        t.set("y", y)?;
        t.set("z", z)?;
        Ok(t)
    })?;
    let _ = t.set("getPosition", get_position);

    let get_yaw = l.create_function(move |_, _: MultiValue| -> mlua::Result<f32> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0.0
        } else {
            unsafe { (*mp).peers.get(&sid).map(|p| p.yaw).unwrap_or(0.0) }
        })
    })?;
    let _ = t.set("getYaw", get_yaw);

    let get_diamond = l.create_function(move |_, _: MultiValue| -> mlua::Result<i64> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe { (*mp).peers.get(&sid).map(|p| p.diamonds).unwrap_or(0) }
        })
    })?;
    let _ = t.set("getDiamond", get_diamond);
    let get_gold = l.create_function(move |_, _: MultiValue| -> mlua::Result<i64> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe { (*mp).peers.get(&sid).map(|p| p.golds).unwrap_or(0) }
        })
    })?;
    let _ = t.set("getGold", get_gold);

    let get_held = l.create_function(move |_, _: MultiValue| -> mlua::Result<i64> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe { MobileProtocol::held_item_of(mp, sid) as i64 }
        })
    })?;
    let _ = t.set("getHeldItemId", get_held);

    let get_item_num_by_id = l.create_function(move |_, args: MultiValue| -> mlua::Result<i64> {
        let item_id = arg_i64(&args, 0, 0) as i32;
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe { MobileProtocol::inventory_item_count(mp, sid, item_id) as i64 }
        })
    })?;
    let _ = t.set("getItemNumById", get_item_num_by_id);

    let remove_item_ent = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
        let item_id = arg_i64(&args, 0, 0) as i32;
        let mut num = arg_i64(&args, 1, 1) as i32;
        if num <= 0 {
            num = 1;
        }
        let mp = crate::mobile::mp();
        if !mp.is_null() && item_id != 0 {
            unsafe {
                MobileProtocol::remove_item_from_inventory(mp, sid, item_id, num);
                MobileProtocol::send_inventory_to(mp, sid);
                MobileProtocol::save_player_data(mp, sid);
            }
        }
        Ok(())
    })?;
    let _ = t.set("removeItem", remove_item_ent);

    let noop = make_noop(l);
    for name in [
        "addNightVisionPotionEffect",
        "setEntityHealth",
        "heal",
        "updateExp",
        "setPositionAndRotation",
        "getSex",
        "isWatchMode",
        "setAllowFlying",
        "changeMaxHealth",
        "getMaxHealth",
        "setUnlockedCommodities",
        "addBackpackCapacity",
        "subBackpackCapacity",
        "resetBackpack",
        "setArmItem",
        "fillInvetory",
        "fillEnderInvetory",
        "addEffect",
        "removeEffect",
        "clearEffects",
        "setRespawnPos",
        "teleportPos",
        "teleportPosWithYaw",
        "playSkillEffect",
        "sendSkillEffect",
        "getDefence",
        "getAttack",
        "addVehicles",
        "addOwnVehicle",
        "syncOwnVehicle",
        "leaveVehicle",
        "consumeDiamonds",
        "isVisitor",
        "setPersonalShopArea",
        "setOnFrozen",
        "setOnFire",
        "addCustomEffect",
        "getRanch",
        "getBirdSimulator",
        "setBagInfo",
        "setBirdConvert",
        "addEchantmentItem",
        "addEchantmentsItem",
        "replaceItem",
        "addGunDamage",
        "addGunBulletNum",
        "subGunRecoil",
        "changeHeart",
        "setSpeedAddition",
        "setSpeedAdditionLevel",
        "changeSwitchableProps",
        "changeUpgradeProps",
        "getFoodLevel",
        "setFoodLevel",
        "setShowName",
    ] {
        let _ = t.set(name, noop.clone());
    }

    let meta = l.create_table()?;
    let noop_factory = l.create_function(|l, _: MultiValue| -> mlua::Result<Function> {
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })
    })?;
    let _ = meta.set("__index", noop_factory);
    let _ = t.set_metatable(Some(meta));
    Ok(t)
}

fn push_client_peer(l: &Lua, sid: u64) -> mlua::Result<Table> {
    let t = l.create_table()?;

    let get_rak = l.create_function(move |_, _: MultiValue| -> mlua::Result<i64> { Ok(sid as i64) })?;
    let _ = t.set("getRakssid", get_rak);

    let get_platform = l.create_function(move |_, _: MultiValue| -> mlua::Result<i64> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe {
                (*mp)
                    .peers
                    .get(&sid)
                    .map(|p| p.platform_user_id as i64)
                    .unwrap_or(0)
            }
        })
    })?;
    let _ = t.set("getPlatformUserId", get_platform);

    let get_name = l.create_function(move |_, _: MultiValue| -> mlua::Result<String> {
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            String::new()
        } else {
            unsafe {
                (*mp)
                    .peers
                    .get(&sid)
                    .map(|p| p.name.clone())
                    .unwrap_or_default()
            }
        })
    })?;
    let _ = t.set("getName", get_name);

    let get_entity = l.create_function(move |l, _: MultiValue| -> mlua::Result<Table> {
        push_entity_proxy(l, sid)
    })?;
    let _ = t.set("getEntityPlayer", get_entity);

    let noop = make_noop(l);
    let _ = t.set("sendLoginResult", noop.clone());
    let _ = t.set("setShowName", noop.clone());
    let _ = t.set("setRespawnPos", noop.clone());

    let meta = l.create_table()?;
    let noop_factory = l.create_function(|l, _: MultiValue| -> mlua::Result<Function> {
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })
    })?;
    let _ = meta.set("__index", noop_factory);
    let _ = t.set_metatable(Some(meta));
    Ok(t)
}

// ---------------------------------------------------------------------------
// event registration stubs
// ---------------------------------------------------------------------------
fn register_event_tables(l: &Lua) -> mlua::Result<()> {
    let globals = l.globals();
    let callbacks = l.create_table()?;
    globals.set("__event_callbacks", callbacks.clone())?;

    let names = [
        "GameInitEvent",
        "PlayerLoginEvent",
        "PlayerLogoutEvent",
        "PlayerDieEvent",
        "PlayerAttackedEvent",
        "PlayerMoveEvent",
        "PlayerDynamicAttrEvent",
        "PlayerDynamicAttrAndManorInfoEvent",
        "ChestOpenEvent",
        "BlockBreakEvent",
        "BlockBreakWithMetaEvent",
        "BlockBreakWithGunEvent",
        "BlockStartBreakEvent",
        "BlockAbortBreakEvent",
        "BlockTNTExplodeEvent",
        "BlockTNTExplodeBreakBlockEvent",
        "PlayerPlaceBlockEvent",
        "PlayerFirstSpawnEvent",
        "PlayerRespawnEvent",
        "PlayerExchangeItemEvent",
        "PlayerChangeItemInHandEvent",
        "PlayerUseThrowableItemEvent",
        "PlayerUseCommonItemEvent",
        "PlayerReadyEvent",
        "GetDataFromDBEvent",
        "PlayerSelectRoleEvent",
        "PlayerCurrencyChangeEvent",
        "PlayerBuyGoodsEvent",
        "PlayerBuyCommodityEvent",
        "PlayerBuyVehicleSuccessEvent",
        "PlayerOpenDoorEvent",
        "PotionConvertGlassBottleEvent",
        "ZScoreFromRedisDBEvent",
        "GetDataFromDBErrorEvent",
        "HttpResponseEvent",
        "CustomTipMsgEvent",
    ];
    for name in names {
        let ev_table = l.create_table()?;
        let ev_name = name.to_string();
        let callbacks_clone = callbacks.clone();
        let register = l.create_function(move |_, args: MultiValue| -> mlua::Result<()> {
            let fn_val = if matches!(args.get(0), Some(Value::Function(_))) {
                args.get(0)
            } else if matches!(args.get(1), Some(Value::Function(_))) {
                args.get(1)
            } else {
                None
            };
            if let Some(Value::Function(f)) = fn_val {
                let _ = callbacks_clone.set(ev_name.as_str(), f.clone());
            }
            Ok(())
        })?;
        ev_table.set("registerCallBack", register)?;
        globals.set(name, ev_table)?;
    }
    Ok(())
}

fn register_globals_stub(l: &Lua) -> mlua::Result<()> {
    // Any undefined global returns a stub table with no-op methods.
    let globals = l.globals();
    let meta = l.create_table()?;
    let index_fn = l.create_function(|l, args: MultiValue| -> mlua::Result<Table> {
        let stub = make_stub_table(l);
        if let (Some(Value::Table(parent)), Some(key)) = (args.get(0), args.get(1)) {
            let _ = parent.set(key.clone(), stub.clone());
        }
        Ok(stub)
    })?;
    meta.set("__index", index_fn)?;
    globals.set_metatable(Some(meta))?;
    Ok(())
}

// ---------------------------------------------------------------------------
// HostApi and world stubs
// ---------------------------------------------------------------------------
fn register_host_api(l: &Lua) -> mlua::Result<()> {
    let host = l.create_table()?;

    host.set(
        "log",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let msg = val_string(args.get(0)).unwrap_or_default();
            crate::log::info(&format!("[HostApi.log] {}", msg));
            Ok(())
        })?,
    )?;

    let send_tip = l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
        let target = arg_i64(&args, 0, 0) as u64;
        let msg = val_string(args.get(1)).unwrap_or_default();
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            if target == 0 {
                unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay(mp, "SERVER", &msg); } } }
            } else {
                unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay_to(mp, target, "SERVER", &msg); } } }
            }
        }
        Ok(())
    })?;
    host.set("sendCommonTip", send_tip.clone())?;

    host.set(
        "sendCommonTipByType",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let target = arg_i64(&args, 0, 0) as u64;
            let msg = val_string(args.get(2)).unwrap_or_default();
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                if target == 0 {
                    unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay(mp, "SERVER", &msg); } } }
                } else {
                    unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay_to(mp, target, "SERVER", &msg); } } }
                }
            }
            Ok(())
        })?,
    )?;

    let broadcast_msg = l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
        let target = arg_i64(&args, 0, 0) as u64;
        let ty = arg_i64(&args, 1, 0) as i32;
        let msg = val_string(args.get(3)).unwrap_or_default();
        let mp = crate::mobile::mp();
        if mp.is_null() {
            return Ok(());
        }
        if ty == 0 {
            if target == 0 {
                unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay(mp, "SERVER", &msg); } } }
            } else {
                unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay_to(mp, target, "SERVER", &msg); } } }
            }
        } else if target == 0 {
                            unsafe { MobileProtocol::send_system_notification_to_all(mp, ty, &msg); }
        } else {
                            unsafe { MobileProtocol::send_system_notification(mp, target, ty, &msg); }
        }
        Ok(())
    })?;
    host.set("broadCastMsg", broadcast_msg.clone())?;
    host.set("sendResetGame", broadcast_msg)?;

    host.set(
        "broadCastMsgByType",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let target = arg_i64(&args, 0, 0) as u64;
            let chat_type = arg_i64(&args, 1, 0) as i32;
            let msg = match args.get(3) {
                Some(Value::Integer(id)) => {
                    let tip_args = val_string(args.get(4)).unwrap_or_default();
                    let text = crate::tips::get_message("en_US", *id as i32, &tip_args);
                    if text.is_empty() { tip_args } else { text }
                }
                Some(Value::Number(n)) => {
                    let tip_args = val_string(args.get(4)).unwrap_or_default();
                    let text = crate::tips::get_message("en_US", *n as i32, &tip_args);
                    if text.is_empty() { tip_args } else { text }
                }
                other => val_string(other).unwrap_or_default(),
            };
            let mp = crate::mobile::mp();
            if mp.is_null() {
                return Ok(());
            }
            if chat_type == 0 {
                if target == 0 {
                    unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay(mp, "SERVER", &msg); } } }
                } else {
                    unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay_to(mp, target, "SERVER", &msg); } } }
                }
            } else if target == 0 {
                unsafe { MobileProtocol::send_system_notification_to_all(mp, chat_type, &msg); }
            } else {
                unsafe { MobileProtocol::send_system_notification(mp, target, chat_type, &msg); }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "sendGameStatus",
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })?,
    )?;

    host.set(
        "sendSelectRoleData",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let sid = arg_i64(&args, 0, 0) as u64;
            let result = val_string(args.get(1)).unwrap_or_default();
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::send_select_role_data(mp, sid, &result); }
            }
            Ok(())
        })?,
    )?;

    let show_shop = l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
        let sid = arg_i64(&args, 0, 0) as u64;
        let mp = crate::mobile::mp();
        if !mp.is_null() {
            unsafe { MobileProtocol::send_show_personal_shop(mp, sid); }
        }
        Ok(())
    })?;
    host.set("showPersonalShop", show_shop.clone())?;
    host.set("sendShowPersonalShop", show_shop)?;

    host.set(
        "resetPos",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let sid = arg_i64(&args, 0, 0) as u64;
            let x = val_f32(args.get(1)).unwrap_or(0.0);
            let y = val_f32(args.get(2)).unwrap_or(0.0);
            let z = val_f32(args.get(3)).unwrap_or(0.0);
            crate::log::info(&format!(
                "[Lua] resetPos called sid={} ({:.1},{:.1},{:.1})",
                sid, x, y, z
            ));
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::teleport_player(mp, sid, x, y, z, 0.0, 0.0); }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "resetPosWithYaw",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let sid = arg_i64(&args, 0, 0) as u64;
            let x = val_f32(args.get(1)).unwrap_or(0.0);
            let y = val_f32(args.get(2)).unwrap_or(0.0);
            let z = val_f32(args.get(3)).unwrap_or(0.0);
            let yaw = val_f32(args.get(4)).unwrap_or(0.0);
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::teleport_player(mp, sid, x, y, z, yaw, 0.0); }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "sendPlaySound",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let target = arg_i64(&args, 0, 0) as u64;
            let sound_type = arg_i64(&args, 1, 0) as i32;
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::send_play_sound(mp, target, sound_type); }
            }
            Ok(())
        })?,
    )?;
    host.set(
        "sendStartGame",
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })?,
    )?;
    host.set(
        "sendGameover",
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })?,
    )?;
    host.set(
        "sendSettlement",
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })?,
    )?;
    host.set(
        "sendKillMsg",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let target = arg_i64(&args, 0, 0) as u64;
            let msg = val_string(args.get(1)).unwrap_or_default();
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                if target == 0 {
                    unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay(mp, "SERVER", &msg); } } }
                } else {
                    unsafe {                     unsafe {                     unsafe { MobileProtocol::send_chat_relay_to(mp, target, "SERVER", &msg); } } }
                }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "startDBService",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            crate::db::init("gameData/game.db");
            if let Some(s) = val_string(args.get(0)) {
                set_db_game_type(&s);
            } else {
                set_db_game_type("default");
            }
            Ok(())
        })?,
    )?;
    host.set(
        "startDBServiceByGameType",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            crate::db::init("gameData/game.db");
            if let Some(s) = val_string(args.get(0)) {
                set_db_game_type(&s);
            }
            Ok(())
        })?,
    )?;
    host.set(
        "setServerGameType",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            if let Some(s) = val_string(args.get(0)) {
                set_db_game_type(&s);
            }
            Ok(())
        })?,
    )?;

    host.set(
        "setDBData",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let Some(user_id) = val_i64(args.get(0)) else { return Ok(()) };
            let Some(sub_key) = val_i64(args.get(1)) else { return Ok(()) };
            let data = match args.get(2) {
                Some(Value::String(s)) => s.to_str().map(|x| x.to_string()).unwrap_or_default(),
                Some(Value::Integer(i)) => i.to_string(),
                Some(Value::Number(n)) => {
                    if n.fract() == 0.0 {
                        format!("{:.0}", n)
                    } else {
                        n.to_string()
                    }
                }
                Some(Value::Boolean(b)) => if *b { "true".to_string() } else { "false".to_string() },
                Some(Value::Table(t)) => serde_json::to_string(&lua_value_to_json(&Value::Table(t.clone()))).unwrap_or_default(),
                _ => String::new(),
            };
            crate::db::set_db_data(&db_game_type(), user_id, sub_key as i32, &data);
            Ok(())
        })?,
    )?;

    host.set(
        "getDBData",
        l.create_function(|_, args: MultiValue| -> mlua::Result<String> {
            let Some(user_id) = val_i64(args.get(0)) else { return Ok(String::new()) };
            let Some(sub_key) = val_i64(args.get(1)) else { return Ok(String::new()) };
            let data = db_get(user_id, sub_key as i32, &db_game_type());
            Ok(data)
        })?,
    )?;

    host.set(
        "getDBDataByGameType",
        l.create_function(|_, args: MultiValue| -> mlua::Result<String> {
            let gt = val_string(args.get(0)).unwrap_or_else(|| "default".to_string());
            let Some(user_id) = val_i64(args.get(1)) else { return Ok(String::new()) };
            let Some(sub_key) = val_i64(args.get(2)) else { return Ok(String::new()) };
            let data = db_get(user_id, sub_key as i32, &gt);
            Ok(data)
        })?,
    )?;

    host.set(
        "sendPlayerTeamInfo",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let json = val_string(args.get(0)).unwrap_or_else(|| "[]".to_string());
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::send_team_info(mp, &json); }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "addCommodity",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let index = arg_i64(&args, 0, 0) as i32;
            let ty = arg_i64(&args, 1, 0) as i32;
            let mut good = Good::default();
            if let Some(Value::Table(t)) = args.get(2) {
                good.item_id = table_i64(t, "itemId", 0) as i32;
                good.item_meta = table_i64(t, "itemMeta", 0) as i32;
                good.item_num = table_i64(t, "itemNum", 0) as i32;
                good.coin_id = table_i64(t, "coinId", 0) as i32;
                good.blockymods_price = table_i64(t, "blockymodsPrice", 0) as i32;
                good.blockman_price = table_i64(t, "blockmanPrice", 0) as i32;
                good.limit = table_i64(t, "limit", -1) as i32;
                good.desc = table_str(t, "desc");
                good.icon = table_str(t, "image");
            }
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::add_commodity(mp, index, ty, good); }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "changeCommodityList",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let entity_id = arg_i64(&args, 0, 0) as i32;
            let sid = arg_i64(&args, 1, 0) as u64;
            let index = arg_i64(&args, 2, 0) as i32;
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::change_commodity_list(mp, entity_id, sid, index); }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "setGunSetting",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            if let Some(Value::Table(t)) = args.get(0) {
                let gun_id = table_i64(t, "gunId", 0) as i32;
                let max_bullet = table_i64(t, "maxBulletNum", 0) as i32;
                let mp = crate::mobile::mp();
                if !mp.is_null() {
                    unsafe { MobileProtocol::set_gun_max_bullet(mp, gun_id, max_bullet); }
                }
            }
            Ok(())
        })?,
    )?;

    host.set(
        "setBulletClipSetting",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let bullet_id = arg_i64(&args, 0, 0) as i32;
            let capacity = arg_i64(&args, 1, 0) as i32;
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::set_bullet_capacity(mp, bullet_id, capacity); }
            }
            Ok(())
        })?,
    )?;

    // Undefined HostApi methods resolve to a no-op callable.
    let meta = l.create_table()?;
    let noop_factory = l.create_function(|l, _: MultiValue| -> mlua::Result<Function> {
        l.create_function(|_, _: MultiValue| -> mlua::Result<()> { Ok(()) })
    })?;
    meta.set("__index", noop_factory)?;
    host.set_metatable(Some(meta))?;

    l.globals().set("HostApi", host)?;

    // Item.getItemById(id):getItemStackLimit() / getMaxStackSize()
    let item = l.create_table()?;
    item.set(
        "getItemById",
        l.create_function(|l, _: MultiValue| -> mlua::Result<Table> {
            let t = l.create_table()?;
            t.set(
                "getItemStackLimit",
                l.create_function(|_, _: MultiValue| -> mlua::Result<i64> { Ok(64) })?,
            )?;
            t.set(
                "getMaxStackSize",
                l.create_function(|_, _: MultiValue| -> mlua::Result<i64> { Ok(64) })?,
            )?;
            Ok(t)
        })?,
    )?;
    l.globals().set("Item", item)?;
    Ok(())
}

fn lua_value_to_json(v: &Value) -> serde_json::Value {
    match v {
        Value::Nil => serde_json::Value::Null,
        Value::Boolean(b) => serde_json::Value::Bool(*b),
        Value::Integer(i) => serde_json::json!(*i),
        Value::Number(n) => serde_json::json!(*n),
        Value::String(s) => serde_json::json!(s.to_str().map(|x| x.to_string()).unwrap_or_default()),
        Value::Table(t) => {
            let mut max_idx: i64 = 0;
            let mut is_array = true;
            let mut entries: Vec<(Value, Value)> = Vec::new();
            for pair in t.pairs::<Value, Value>().flatten() {
                let (k, v) = pair;
                if let Value::Integer(i) = k {
                    if i >= 1 {
                        max_idx = max_idx.max(i);
                    } else {
                        is_array = false;
                    }
                } else if let Value::Number(n) = k {
                    if n.fract() == 0.0 && n >= 1.0 {
                        max_idx = max_idx.max(n as i64);
                    } else {
                        is_array = false;
                    }
                } else {
                    is_array = false;
                }
                entries.push((k, v));
            }
            if is_array && max_idx > 0 && entries.len() as i64 == max_idx {
                let mut out = Vec::new();
                for i in 1..=max_idx {
                    let val = t
                        .get::<Value>(i as i64)
                        .ok()
                        .map(|vv| lua_value_to_json(&vv))
                        .unwrap_or(serde_json::Value::Null);
                    out.push(val);
                }
                return serde_json::Value::Array(out);
            }
            let mut map = serde_json::Map::new();
            for (k, v) in entries {
                let key = match k {
                    Value::String(s) => s.to_str().map(|x| x.to_string()).unwrap_or_default(),
                    Value::Integer(i) => i.to_string(),
                    Value::Number(n) => n.to_string(),
                    _ => continue,
                };
                map.insert(key, lua_value_to_json(&v));
            }
            serde_json::Value::Object(map)
        }
        _ => serde_json::Value::Null,
    }
}

// ---------------------------------------------------------------------------
// world stub
// ---------------------------------------------------------------------------
fn read_pos(args: &MultiValue) -> Option<(i32, i32, i32)> {
    for v in args.iter() {
        if let Value::Table(t) = v {
            if let Ok(xv) = t.get::<Value>("x") {
                if matches!(xv, Value::Integer(_) | Value::Number(_)) {
                    let x = table_i64(t, "x", 0) as i32;
                    let y = table_i64(t, "y", 0) as i32;
                    let z = table_i64(t, "z", 0) as i32;
                    return Some((x, y, z));
                }
            }
        }
    }
    None
}

fn register_world_stub(l: &Lua) -> mlua::Result<()> {
    let world = l.create_table()?;

    world.set(
        "setBlock",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let Some((x, y, z)) = read_pos(&args) else { return Ok(()) };
            // Find the block id/meta after the position table.
            let mut pos_idx = 0usize;
            for (i, v) in args.iter().enumerate() {
                if let Value::Table(t) = v {
                    if t.get::<Value>("x").ok().map(|x| matches!(x, Value::Integer(_))).unwrap_or(false) {
                        pos_idx = i;
                        break;
                    }
                }
            }
            let id = arg_i64(&args, pos_idx + 1, 0) as i32;
            let meta = arg_i64(&args, pos_idx + 2, 0) as i32;
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::add_scripted_block(mp, x, y, z, id, meta); }
            }
            Ok(())
        })?,
    )?;

    world.set(
        "setBlockToAir",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let Some((x, y, z)) = read_pos(&args) else { return Ok(()) };
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::add_scripted_block(mp, x, y, z, 0, 0); }
            }
            Ok(())
        })?,
    )?;

    let add_merchant_fn = l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
        let Some((x, y, z)) = read_pos(&args) else { return Ok(0) };
        let mut pos_idx = 0usize;
        if let Some(idx) = find_pos_index(&args) {
            pos_idx = idx;
        }
        let yaw = val_f32(args.get(pos_idx + 1)).unwrap_or(0.0);
        let name = val_string(args.get(pos_idx + 2)).unwrap_or_default();
        let mp = crate::mobile::mp();
        Ok(if mp.is_null() {
            0
        } else {
            unsafe { MobileProtocol::add_merchant(mp, x as f32, y as f32, z as f32, yaw, &name) }
        })
    })?;
    world.set("addMerchant", add_merchant_fn.clone())?;
    world.set("addMerchantNpc", add_merchant_fn)?;

    world.set(
        "addGoodsGroupToShop",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
            let category = arg_i64(&args, base, 0) as i32;
            let icon = val_string(args.get(base + 1)).unwrap_or_default();
            let name = val_string(args.get(base + 2)).unwrap_or_default();
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::add_goods_group(mp, category, &icon, &name); }
            }
            Ok(())
        })?,
    )?;

    world.set(
        "addGoodsToShop",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
            let category = arg_i64(&args, base, 0) as i32;
            let mut good = Good::default();
            if let Some(Value::Table(t)) = args.get(base + 1) {
                good.item_id = table_i64(t, "itemId", 0) as i32;
                good.item_meta = table_i64(t, "itemMeta", 0) as i32;
                good.item_num = table_i64(t, "itemNum", 0) as i32;
                good.coin_id = table_i64(t, "coinId", 0) as i32;
                good.blockymods_price = table_i64(t, "blockymodsPrice", 0) as i32;
                good.blockman_price = table_i64(t, "blockmanPrice", 0) as i32;
                good.limit = table_i64(t, "limit", -1) as i32;
                good.desc = table_str(t, "desc");
                good.icon = table_str(t, "icon");
            }
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::add_goods(mp, category, good); }
            }
            Ok(())
        })?,
    )?;

    world.set(
        "addRespawnGoodsToShop",
        l.create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let base = if matches!(args.get(0), Some(Value::Table(_))) { 1 } else { 0 };
            let mut rg = RespawnGood::default();
            if let Some(Value::Table(t)) = args.get(base) {
                rg.unique_id = table_i64(t, "uniqueId", 0) as i32;
                rg.index = table_i64(t, "index", 0) as i32;
                rg.time = table_i64(t, "time", 0) as i32;
                rg.coin_id = table_i64(t, "coinId", 0) as i32;
                rg.blockymods_price = table_i64(t, "blockymodsPrice", 0) as i32;
                rg.blockman_price = table_i64(t, "blockmanPrice", 0) as i32;
                rg.times = table_i64(t, "times", 0) as i32;
            }
            let mp = crate::mobile::mp();
            if !mp.is_null() {
                unsafe { MobileProtocol::add_respawn_goods(mp, rg); }
            }
            Ok(())
        })?,
    )?;

    world.set(
        "addRankNpc",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 12, None, 1, Some(2))
        })?,
    )?;
    world.set(
        "addVehicle",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 5, Some(1), 2, None)
        })?,
    )?;
    world.set(
        "addCreature",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 16, Some(1), 2, None)
        })?,
    )?;
    world.set(
        "addCreatureWithName",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 16, Some(1), 2, Some(4))
        })?,
    )?;
    world.set(
        "addCreatureWithPlayer",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 16, Some(2), 3, Some(5))
        })?,
    )?;
    world.set(
        "addActorNpcWithJsonResult",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 14, None, 1, None)
        })?,
    )?;
    world.set(
        "addSessionNpc",
        l.create_function(|_, args: MultiValue| -> mlua::Result<i32> {
            spawn_entity_typed(&args, 15, Some(2), 1, Some(3))
        })?,
    )?;

    let noop = make_noop(l);
    for name in [
        "setTimeStopped",
        "setWorldTime",
        "resetMap",
        "getBlockId",
        "getEntity",
        "removeEntity",
        "spawnItemInWorld",
        "addSimpleEffect",
        "changePlayerActor",
        "restorePlayerActor",
        "resetSignText",
    ] {
        world.set(name, noop.clone())?;
    }

    l.globals().set("_serverworld_stub", world)?;
    Ok(())
}

fn find_pos_index(args: &MultiValue) -> Option<usize> {
    for (i, v) in args.iter().enumerate() {
        if let Value::Table(t) = v {
            if t.get::<Value>("x").ok().map(|x| matches!(x, Value::Integer(_) | Value::Number(_))).unwrap_or(false) {
                return Some(i);
            }
        }
    }
    None
}

fn spawn_entity_typed(
    args: &MultiValue,
    ty: i32,
    param_off: Option<usize>,
    yaw_off: usize,
    name_off: Option<usize>,
) -> mlua::Result<i32> {
    let Some(pos_idx) = find_pos_index(args) else { return Ok(0) };
    let Some(Value::Table(pos)) = args.get(pos_idx) else { return Ok(0) };
    let x = table_i64(pos, "x", 0) as f32;
    let y = table_i64(pos, "y", 0) as f32;
    let z = table_i64(pos, "z", 0) as f32;
    let param = param_off
        .and_then(|off| val_i64(args.get(pos_idx + off)))
        .unwrap_or(0) as i32;
    let yaw = val_f32(args.get(pos_idx + yaw_off)).unwrap_or(0.0);
    let name = name_off
        .and_then(|off| val_string(args.get(pos_idx + off)))
        .unwrap_or_default();
    let mp = crate::mobile::mp();
    Ok(if mp.is_null() {
        0
    } else {
        unsafe { MobileProtocol::add_entity(mp, ty, x, y, z, yaw, param, &name) }
    })
}

fn register_lua_types(l: &Lua) -> mlua::Result<()> {
    let vec3i = l.create_table()?;
    vec3i.set(
        "new",
        l.create_function(|l, _: MultiValue| -> mlua::Result<Table> {
            let t = l.create_table()?;
            t.set("x", 0)?;
            t.set("y", 0)?;
            t.set("z", 0)?;
            Ok(t)
        })?,
    )?;
    l.globals().set("Vector3i", vec3i)?;

    let vec3 = l.create_table()?;
    vec3.set(
        "new",
        l.create_function(|l, _: MultiValue| -> mlua::Result<Table> {
            let t = l.create_table()?;
            t.set("x", 0.0)?;
            t.set("y", 0.0)?;
            t.set("z", 0.0)?;
            Ok(t)
        })?,
    )?;
    l.globals().set("Vector3", vec3)?;

    for name in ["Commodity", "Goods", "GunPluginSetting", "Area"] {
        let t = l.create_table()?;
        t.set(
            "new",
            l.create_function(|l, _: MultiValue| -> mlua::Result<Table> { l.create_table() })?,
        )?;
        l.globals().set(name, t)?;
    }
    Ok(())
}

// ---------------------------------------------------------------------------
// init and events
// ---------------------------------------------------------------------------
pub fn init(config_path: &str, game_path: &str) {
    let l = Box::leak(Box::new(Lua::new()));
    unsafe {
        LUA = l as *const Lua;
    }
    let globals = l.globals();

    // package.path
    let script = format!(
        "local p = package.path; package.path = p .. ';{0}/?.lua;{0}/?/init.lua;{1}/?.lua;{1}/?/init.lua'",
        "Script/Common", game_path
    );
    if let Err(e) = l.load(&script).exec() {
        crate::log::error(&format!("[Lua] package.path error: {}", e));
    }
    let _ = globals.set("GamePath", game_path);

    // print -> log
    let print_fn = l
        .create_function(|_, args: MultiValue| -> mlua::Result<()> {
            let mut out = String::new();
            for (i, a) in args.iter().enumerate() {
                if i > 0 {
                    out.push('\t');
                }
                out.push_str(&val_string(Some(a)).unwrap_or_else(|| "nil".to_string()));
            }
            crate::log::info(&format!("[Lua] {}", out));
            Ok(())
        })
        .expect("print");
    let _ = globals.set("print", print_fn);

    let _ = register_lua_types(l);
    let _ = register_event_tables(l);
    let _ = register_globals_stub(l);
    let _ = register_host_api(l);
    let _ = register_world_stub(l);

    let cfg = crate::config::global();
    let cfg_stub = l.create_table().expect("cfg stub");
    let _ = cfg_stub.set("rankAddr", "http://localhost");
    let _ = cfg_stub.set("rewardAddr", "http://localhost");
    let _ = cfg_stub.set("propAddr", "http://localhost");
    let _ = cfg_stub.set("blockymodsRewardAddr", "http://localhost");
    let _ = cfg_stub.set("maxPlayers", cfg.max_players);
    let _ = globals.set("_cfg_stub", cfg_stub);

    let init_pos = l.create_table().expect("initPos");
    let _ = init_pos.set("x", cfg.spawn_x);
    let _ = init_pos.set("y", cfg.spawn_y);
    let _ = init_pos.set("z", cfg.spawn_z);
    let _ = globals.set("initPos", init_pos);

    // Load ScriptMain.lua
    let main_path = format!("{}/ScriptMain.lua", game_path);
    crate::log::info(&format!("Loading script: {}", main_path));
    match fs::read_to_string(&main_path) {
        Ok(src) => {
            if let Err(e) = l.load(&src).set_name(&main_path).exec() {
                crate::log::error(&format!("[Lua] load error: {}", e));
            } else {
                crate::log::info("Scripts loaded successfully");
            }
        }
        Err(e) => crate::log::error(&format!("[Lua] cannot read {}: {}", main_path, e)),
    }

    // GameInitEvent(configPath, "v1", world, cfg, initPos)
    let world: Value = globals.get("_serverworld_stub").unwrap_or(Value::Nil);
    let cfgv: Value = globals.get("_cfg_stub").unwrap_or(Value::Nil);
    let posv: Value = globals.get("initPos").unwrap_or(Value::Nil);
    if let Some(f) = event_callback(l, "GameInitEvent") {
        let args: MultiValue = vec![
            Value::String(l.create_string(config_path).unwrap_or_else(|_| l.create_string("").unwrap())),
            Value::String(l.create_string("v1").unwrap()),
            world,
            cfgv,
            posv,
        ]
        .into_iter()
        .collect();
        if let Err(e) = f.call::<MultiValue>(args) {
            log_err("GameInitEvent", &e.to_string());
        }
    }
    // Read back initPos.
    if let Ok(Value::Table(t)) = globals.get::<Value>("initPos") {
        let cfg_mut = crate::config::global_mut();
        cfg_mut.spawn_x = table_i64(&t, "x", cfg_mut.spawn_x as i64) as i32;
        cfg_mut.spawn_y = table_i64(&t, "y", cfg_mut.spawn_y as i64) as i32;
        cfg_mut.spawn_z = table_i64(&t, "z", cfg_mut.spawn_z as i64) as i32;
        crate::log::info(&format!(
            "Spawn position after GameInit: [{}, {}, {}]",
            cfg_mut.spawn_x, cfg_mut.spawn_y, cfg_mut.spawn_z
        ));
    }
}

fn fire_login_event(name: &str, value: Value) {
    let l = lua();
    let Some(f) = event_callback(l, name) else { return };
    let args: MultiValue = vec![value].into_iter().collect();
    if let Err(e) = f.call::<MultiValue>(args) {
        log_err(name, &e.to_string());
    }
}

pub fn handle_mobile_login(sid: u64, name: &str, platform_user_id: u64) {
    let l = lua();
    let globals = l.globals();

    // PlayerDynamicAttrEvent(platformId, class, team, region, pioneer, vip)
    if let Some(f) = event_callback(l, "PlayerDynamicAttrEvent") {
        let args: MultiValue = vec![
            Value::Integer(platform_user_id as i64),
            Value::Integer(0),
            Value::Integer(1),
            Value::Integer(1001),
            Value::Boolean(true),
            Value::Integer(0),
        ]
        .into_iter()
        .collect();
        if let Err(e) = f.call::<MultiValue>(args) {
            log_err("PlayerDynamicAttrEvent", &e.to_string());
        }
    }

    match push_client_peer(l, sid) {
        Ok(peer) => {
            fire_login_event("PlayerLoginEvent", Value::Table(peer.clone()));
            fire_login_event("PlayerFirstSpawnEvent", Value::Table(peer));
        }
        Err(e) => crate::log::error(&format!("[Lua] client peer error: {}", e)),
    }

    // PlayerReadyEvent(sid)
    if let Some(f) = event_callback(l, "PlayerReadyEvent") {
        let args: MultiValue = vec![Value::Integer(sid as i64)].into_iter().collect();
        if let Err(e) = f.call::<MultiValue>(args) {
            log_err("PlayerReadyEvent", &e.to_string());
        }
    }
    let _ = globals;
    let _ = name;
}
