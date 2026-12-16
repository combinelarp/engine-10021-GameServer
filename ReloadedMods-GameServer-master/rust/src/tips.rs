use std::collections::HashMap;
use std::fs;
use std::path::Path;

static mut TIPS: Option<HashMap<i32, HashMap<String, String>>> = None;

fn tips() -> &'static HashMap<i32, HashMap<String, String>> {
    unsafe {
        if TIPS.is_none() {
            TIPS = Some(HashMap::new());
        }
        TIPS.as_ref().unwrap()
    }
}

pub fn load_setting(dir: &str) {
    let mut map: HashMap<i32, HashMap<String, String>> = HashMap::new();
    let path = Path::new(dir);
    let mut files: Vec<String> = Vec::new();
    if let Ok(rd) = fs::read_dir(path) {
        for entry in rd.flatten() {
            let name = entry.file_name().to_string_lossy().to_string();
            if name.len() > 4 && name.ends_with(".csv") {
                files.push(name);
            }
        }
    } else {
        crate::log::warn(&format!("MultiLanTipSetting: cannot open {}", dir));
        return;
    }
    files.sort();

    for name in files {
        let file_path = path.join(&name);
        let data = match fs::read(&file_path) {
            Ok(d) => d,
            Err(_) => continue,
        };
        // The tips file is UTF-8 with an optional BOM.
        let text = String::from_utf8_lossy(&data);
        let text = text.strip_prefix('\u{feff}').unwrap_or(&text);
        let mut lines = text.lines();
        let header_line = match lines.next() {
            Some(l) => l,
            None => continue,
        };
        let _desc_line = lines.next();
        let headers: Vec<String> = header_line
            .trim_end_matches('\r')
            .split('\t')
            .map(|s| s.to_string())
            .collect();
        let id_col = match headers.iter().position(|h| h == "TipType") {
            Some(i) => i,
            None => continue,
        };

        for line in lines {
            let line = line.trim_end_matches('\r');
            if line.is_empty() {
                continue;
            }
            let cols: Vec<&str> = line.split('\t').collect();
            if cols.len() <= id_col {
                continue;
            }
            let tip_id = match cols[id_col].parse::<i32>() {
                Ok(v) => v,
                Err(_) => continue,
            };
            let entry = map.entry(tip_id).or_default();
            for (i, h) in headers.iter().enumerate() {
                if i == id_col || h.is_empty() || i >= cols.len() {
                    continue;
                }
                entry.insert(h.clone(), cols[i].to_string());
            }
        }
    }

    let count = map.len();
    unsafe {
        TIPS = Some(map);
    }
    crate::log::info(&format!(
        "MultiLanTipSetting: loaded {} game tips from {}",
        count, dir
    ));
}

fn localized(lan_type: &str, entry: &HashMap<String, String>, id: i32) -> String {
    let _ = id;
    if let Some(v) = entry.get(lan_type) {
        return v.clone();
    }
    if let Some(v) = entry.get("en_US") {
        return v.clone();
    }
    entry.values().next().cloned().unwrap_or_default()
}

fn get_arg_string(lan_type: &str, arg: &str) -> String {
    if arg.len() < 3 {
        return arg.to_string();
    }
    let mut value = arg.to_string();
    loop {
        let pos1 = match value.find('#') {
            Some(p) => p,
            None => return value,
        };
        if pos1 + 2 >= value.len() {
            return value;
        }
        let pos2 = match value[pos1 + 2..].find('#') {
            Some(p) => pos1 + 2 + p,
            None => return value,
        };
        if pos2 <= pos1 + 1 {
            return value;
        }
        let sub = &value[pos1 + 1..pos2];
        let tip_id = match sub.parse::<i32>() {
            Ok(v) if v >= 0 => v,
            _ => return value,
        };
        let replacement = match tips().get(&tip_id) {
            Some(entry) => localized(lan_type, entry, tip_id),
            None => String::new(),
        };
        if replacement.is_empty() {
            return value;
        }
        value.replace_range(pos1..=pos2, &replacement);
    }
}

fn format_message(lan_type: &str, msg: &str, args: &str) -> String {
    let arg_list: Vec<&str> = args.split('\t').collect();
    let mut out = msg.to_string();
    let mut index = 1usize;
    while index <= arg_list.len() {
        let pattern = format!("%{}s", index);
        let pos = match out.find(&pattern) {
            Some(p) => p,
            None => break,
        };
        let arg_string = get_arg_string(lan_type, arg_list[index - 1]);
        out.replace_range(pos..pos + pattern.len(), &arg_string);
        index += 1;
    }
    out
}

pub fn get_message(lan_type: &str, tip_type: i32, args: &str) -> String {
    let entry = match tips().get(&tip_type) {
        Some(e) => e,
        None => return String::new(),
    };
    let msg = localized(lan_type, entry, tip_type);
    format_message(lan_type, &msg, args)
}
