use serde_json::json;
use std::fs;

#[derive(Clone, Debug)]
pub struct Config {
    pub ip: String,
    pub port: u16,
    pub max_players: i32,
    pub online_mode: i32,
    pub map_folder: String,
    pub lua_game_folder: String,
    pub spawn_x: i32,
    pub spawn_y: i32,
    pub spawn_z: i32,
    pub legacy_packet_remap: i32,
    pub bcubes_server: String,
    pub db_data_server: String,
}

impl Default for Config {
    fn default() -> Self {
        Config {
            ip: "0.0.0.0".to_string(),
            port: 19130,
            max_players: 20,
            online_mode: 0,
            map_folder: "map/m1000".to_string(),
            lua_game_folder: "Script/g1001_g1030/JailBreak/src".to_string(),
            spawn_x: 14,
            spawn_y: 63,
            spawn_z: 14,
            legacy_packet_remap: -1,
            bcubes_server: String::new(),
            db_data_server: String::new(),
        }
    }
}

fn get_str(v: &serde_json::Value, key: &str, def: &str) -> String {
    v.get(key).and_then(|x| x.as_str()).unwrap_or(def).to_string()
}

fn get_i32(v: &serde_json::Value, key: &str, def: i32) -> i32 {
    v.get(key)
        .and_then(|x| {
            x.as_i64()
                .or_else(|| x.as_str().and_then(|s| s.parse::<i64>().ok()))
        })
        .map(|x| x as i32)
        .unwrap_or(def)
}

impl Config {
    pub fn apply_json(&mut self, v: &serde_json::Value) {
        self.ip = get_str(v, "ip", &self.ip);
        self.port = get_i32(v, "port", self.port as i32) as u16;
        self.max_players = get_i32(v, "maxPlayers", self.max_players);
        self.online_mode = get_i32(v, "onlineMode", self.online_mode);
        self.map_folder = get_str(v, "mapFolder", &self.map_folder);
        self.lua_game_folder = get_str(v, "luaGameFolder", &self.lua_game_folder);
        self.spawn_x = get_i32(v, "spawnPosX", self.spawn_x);
        self.spawn_y = get_i32(v, "spawnPosY", self.spawn_y);
        self.spawn_z = get_i32(v, "spawnPosZ", self.spawn_z);
        self.legacy_packet_remap = get_i32(v, "legacyPacketRemap", self.legacy_packet_remap);
        self.bcubes_server = get_str(v, "BCubesServer", &self.bcubes_server);
        self.db_data_server = get_str(v, "DBDataServer", &self.db_data_server);
    }

    pub fn save(&self, path: &str) {
        let j = json!({
            "BCubesServer": self.bcubes_server,
            "DBDataServer": self.db_data_server,
            "ip": self.ip,
            "legacyPacketRemap": self.legacy_packet_remap,
            "luaGameFolder": self.lua_game_folder,
            "mapFolder": self.map_folder,
            "maxPlayers": self.max_players,
            "onlineMode": self.online_mode,
            "port": self.port,
        });
        if let Ok(s) = serde_json::to_string_pretty(&j) {
            let _ = fs::write(path, s);
        }
    }

    pub fn load(&mut self) {
        if let Ok(content) = fs::read_to_string("config.json") {
            if let Ok(v) = serde_json::from_str::<serde_json::Value>(&content) {
                self.apply_json(&v);
                crate::log::info("Config loaded from config.json");
                return;
            }
            crate::log::error("Failed to load config JSON");
        } else {
            crate::log::warn("config.json not found, creating default");
            self.save("config.json");
            crate::log::info("Config loaded from config.json");
        }
    }

    pub fn load_spawn_yml(&mut self) -> bool {
        let candidates = vec![
            format!("{}/config.yml", self.map_folder),
            format!("map/{}/config.yml", self.map_folder),
            format!("maps/{}/config.yml", self.map_folder),
        ];
        for path in candidates {
            let Ok(content) = fs::read_to_string(&path) else {
                continue;
            };
            for key in ["initPos", "signPos", "bornLoc"] {
                if let Some(pos) = content.find(key) {
                    let tail = &content[pos + key.len()..];
                    if let Some(open) = tail.find('[') {
                        if let Some(close) = tail[open..].find(']') {
                            let inner = &tail[open + 1..open + close];
                            let nums: Vec<f64> = inner
                                .split(',')
                                .filter_map(|s| s.trim().parse::<f64>().ok())
                                .collect();
                            if nums.len() >= 3 {
                                self.spawn_x = nums[0] as i32;
                                self.spawn_y = nums[1] as i32;
                                self.spawn_z = nums[2] as i32;
                                crate::log::info(&format!(
                                    "Spawn position loaded from config.yml: [{}, {}, {}]",
                                    self.spawn_x, self.spawn_y, self.spawn_z
                                ));
                                return true;
                            }
                        }
                    }
                }
            }
        }
        crate::log::warn(&format!(
            "Could not find config.yml (tried multiple paths for mapFolder={})",
            self.map_folder
        ));
        false
    }
}

static mut CONFIG: Option<Config> = None;

pub fn set_global(cfg: Config) {
    unsafe {
        CONFIG = Some(cfg);
    }
}

pub fn global() -> &'static Config {
    unsafe { CONFIG.as_ref().expect("config not initialized") }
}

pub fn global_mut() -> &'static mut Config {
    unsafe { CONFIG.as_mut().expect("config not initialized") }
}
