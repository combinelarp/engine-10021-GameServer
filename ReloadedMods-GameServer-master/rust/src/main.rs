#![allow(static_mut_refs)]
mod config;
mod db;
mod log;
mod lua;
mod mobile;
mod map;
mod net;
mod tips;

use std::time::{Duration, SystemTime, UNIX_EPOCH};

static mut DELAYED_BLOCKS: Vec<(Vec<u8>, u64)> = Vec::new();

pub fn main_now_ms() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_millis() as u64)
        .unwrap_or(0)
}

pub fn push_delayed_block(item: (Vec<u8>, u64)) {
    unsafe {
        DELAYED_BLOCKS.push(item);
    }
}

fn flush_delayed_blocks() {
    let now = main_now_ms();
    unsafe {
        let mut remaining = Vec::new();
        for (pkt, due) in DELAYED_BLOCKS.drain(..) {
            if due <= now {
                let mp = mobile::mp();
                if !mp.is_null() {
                    let sids: Vec<u64> = (*mp)
                        .peers
                        .iter()
                        .filter(|(_, p)| p.entity_id != 0)
                        .map(|(s, _)| *s)
                        .collect();
                    for s in sids {
                        net::send(s, &pkt, true);
                    }
                }
            } else {
                remaining.push((pkt, due));
            }
        }
        DELAYED_BLOCKS = remaining;
    }
}

fn main() {
    let mut cfg = config::Config::default();
    let args: Vec<String> = std::env::args().collect();
    if args.len() >= 2 {
        match serde_json::from_str::<serde_json::Value>(&args[1]) {
            Ok(v) => {
                cfg.apply_json(&v);
                log::info("Config loaded from argv JSON");
            }
            Err(e) => {
                log::error(&format!("Failed to load config JSON: {}", e));
                return;
            }
        }
    } else {
        cfg.load();
    }

    cfg.load_spawn_yml();
    log::info(&format!(
        "IP={}, Port={}, Max Players={}, Map Path={}",
        cfg.ip, cfg.port, cfg.max_players, cfg.map_folder
    ));

    config::set_global(cfg.clone());

    let mut mp = Box::new(mobile::MobileProtocol::new());
    let mp_ptr: *mut mobile::MobileProtocol = &mut *mp;
    mobile::set_instance(mp_ptr);

    if !net::init(&cfg.ip, cfg.port, cfg.max_players) {
        log::error("Server failed to start");
        return;
    }
    log::info("Server started");

    db::init("gameData/game.db");
    tips::load_setting("Media/Setting/GameTip");

    let config_path = format!("{}/config.yml", cfg.map_folder);
    lua::init(&config_path, &cfg.lua_game_folder);

    loop {
        net::tick();
        flush_delayed_blocks();
        unsafe {
            let mp = mobile::mp();
            if !mp.is_null() {
                mobile::MobileProtocol::tick_grenades(mp);
                mobile::MobileProtocol::tick_hunger(mp);
            }
        }
        std::thread::sleep(Duration::from_millis(5));
    }
}
