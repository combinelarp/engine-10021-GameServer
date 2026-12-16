use rusqlite::{params, Connection};
use std::collections::HashMap;
use std::fs;
use std::path::Path;

struct DbState {
    conn: Option<Connection>,
    memory: HashMap<String, String>,
    open_failure_logged: bool,
}

static mut DB: Option<DbState> = None;

fn mem_key(game_type: &str, user_id: i64, sub_key: i32) -> String {
    format!("{}|{}|{}", game_type, user_id, sub_key)
}

pub fn init(db_path: &str) -> bool {
    unsafe {
        let st = DB.get_or_insert_with(|| DbState {
            conn: None,
            memory: HashMap::new(),
            open_failure_logged: false,
        });
        if st.conn.is_some() {
            return true;
        }
        if let Some(parent) = Path::new(db_path).parent() {
            if !parent.as_os_str().is_empty() {
                let _ = fs::create_dir_all(parent);
            }
        }
        match Connection::open(db_path) {
            Ok(conn) => {
                let sql = "CREATE TABLE IF NOT EXISTS game_data (\
                    game_type TEXT NOT NULL,\
                    user_id INTEGER NOT NULL,\
                    sub_key INTEGER NOT NULL,\
                    data TEXT,\
                    updated_at INTEGER,\
                    PRIMARY KEY (game_type, user_id, sub_key)\
                    );";
                if let Err(e) = conn.execute(sql, []) {
                    crate::log::error(&format!("SqliteDB: create table failed: {}", e));
                    return false;
                }
                st.conn = Some(conn);
                st.open_failure_logged = false;
                crate::log::info(&format!("SqliteDB: opened {}", db_path));
                flush_locked(st);
                true
            }
            Err(e) => {
                if !st.open_failure_logged {
                    crate::log::error(&format!(
                        "SqliteDB: cannot open {}: {} (data will be kept in memory)",
                        db_path, e
                    ));
                    st.open_failure_logged = true;
                }
                false
            }
        }
    }
}

fn ensure_init() {
    unsafe {
        let need = match DB.as_ref() {
            Some(s) => s.conn.is_none(),
            None => true,
        };
        if need {
            init("gameData/game.db");
        }
    }
}

fn write_locked(st: &mut DbState, game_type: &str, user_id: i64, sub_key: i32, data: &str) -> bool {
    let Some(conn) = st.conn.as_ref() else {
        return false;
    };
    let r = conn.execute(
        "INSERT OR REPLACE INTO game_data (game_type, user_id, sub_key, data, updated_at) \
         VALUES (?1, ?2, ?3, ?4, strftime('%s','now'));",
        params![game_type, user_id, sub_key, data],
    );
    if let Err(e) = r {
        crate::log::error(&format!("SqliteDB: set failed: {}", e));
        return false;
    }
    true
}

fn flush_locked(st: &mut DbState) -> bool {
    if st.conn.is_none() || st.memory.is_empty() {
        return st.memory.is_empty();
    }
    let entries: Vec<(String, String)> = st.memory.clone().into_iter().collect();
    let mut written = 0;
    for (key, value) in entries {
        let Some(p1) = key.rfind('|') else { continue };
        if p1 == 0 {
            continue;
        }
        let Some(p2) = key[..p1].rfind('|') else { continue };
        let game_type = &key[..p2];
        let user_id = key[p2 + 1..p1].parse::<i64>().unwrap_or(0);
        let sub_key = key[p1 + 1..].parse::<i32>().unwrap_or(0);
        if write_locked(st, game_type, user_id, sub_key, &value) {
            st.memory.remove(&key);
            written += 1;
        }
    }
    if written > 0 {
        crate::log::info(&format!(
            "SqliteDB: wrote {} pending row(s) to disk",
            written
        ));
    }
    st.memory.is_empty()
}

pub fn set_db_data(game_type: &str, user_id: i64, sub_key: i32, data: &str) -> bool {
    ensure_init();
    let gt = if game_type.is_empty() {
        "default".to_string()
    } else {
        game_type.to_string()
    };
    unsafe {
        let st = DB.get_or_insert_with(|| DbState {
            conn: None,
            memory: HashMap::new(),
            open_failure_logged: false,
        });
        let key = mem_key(&gt, user_id, sub_key);
        st.memory.insert(key.clone(), data.to_string());
        if st.conn.is_none() {
            return true;
        }
        if write_locked(st, &gt, user_id, sub_key, data) {
            st.memory.remove(&key);
            return true;
        }
        true
    }
}

pub fn get_db_data(game_type: &str, user_id: i64, sub_key: i32) -> Option<String> {
    ensure_init();
    let gt = if game_type.is_empty() {
        "default".to_string()
    } else {
        game_type.to_string()
    };
    unsafe {
        let st = DB.get_or_insert_with(|| DbState {
            conn: None,
            memory: HashMap::new(),
            open_failure_logged: false,
        });
        if st.conn.is_some() {
            flush_locked(st);
            if let Some(conn) = st.conn.as_ref() {
                let mut stmt = match conn.prepare(
                    "SELECT data FROM game_data WHERE game_type=?1 AND user_id=?2 AND sub_key=?3;",
                ) {
                    Ok(s) => s,
                    Err(e) => {
                        crate::log::error(&format!("SqliteDB: prepare get failed: {}", e));
                        String::new();
                        return st.memory.get(&mem_key(&gt, user_id, sub_key)).cloned();
                    }
                };
                let mut rows = match stmt.query(params![gt, user_id, sub_key]) {
                    Ok(r) => r,
                    Err(_) => {
                        return st.memory.get(&mem_key(&gt, user_id, sub_key)).cloned();
                    }
                };
                if let Ok(Some(row)) = rows.next() {
                    let s: Option<String> = row.get(0).ok();
                    return Some(s.unwrap_or_default());
                }
            }
        }
        st.memory.get(&mem_key(&gt, user_id, sub_key)).cloned()
    }
}
