# BlockyMods gameserver (Rust)

Mobile game server for the BlockyMods engine 10021, written in Rust.

## Layout

- `rust/` - Rust server crate (`bgserver`).
- `rust/shim/raknet_shim.cpp` and `RakNet/` - vendored RakNet transport (third-party library).
- `config.json` - server config.

## Build

```sh
cd rust
cargo build --release
```

The binary is `rust/target/release/bgserver`. Run it from the game API folder (where `config.json`, `Script/`, `map/`, `gameData/` and `Media/` are).

## Features

- Mobile protocol: login, role select, positions, chat, teams, money, inventory, shop, merchants, vehicles, doors, blocks, chests and disconnect cleanup.
- Lua 5.1 game scripts through `mlua`.
- SQLite player data through `rusqlite`.
- Localized game tips (`Media/Setting/GameTip/*.csv`).
