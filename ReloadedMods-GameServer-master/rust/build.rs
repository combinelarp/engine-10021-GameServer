use std::fs;
use std::path::PathBuf;

fn main() {
    let manifest = PathBuf::from(std::env::var("CARGO_MANIFEST_DIR").unwrap());
    let raknet_dir = manifest.join("../RakNet/Source");
    let shim_dir = manifest.join("shim");

    println!("cargo:rerun-if-changed={}", shim_dir.display());

    let mut files: Vec<PathBuf> = fs::read_dir(&raknet_dir)
        .expect("RakNet/Source not found")
        .filter_map(|e| e.ok())
        .map(|e| e.path())
        .filter(|p| p.extension().map(|x| x == "cpp").unwrap_or(false))
        .collect();
    files.sort();
    files.push(shim_dir.join("raknet_shim.cpp"));

    let mut build = cc::Build::new();
    build
        .cpp(true)
        .include(&raknet_dir)
        .include(&shim_dir)
        .flag("-std=c++11")
        .flag("-O2")
        .flag("-w")
        .define("NDEBUG", None);
    for file in files {
        println!("cargo:rerun-if-changed={}", file.display());
        build.file(file);
    }
    build.compile("raknet_shim");
    println!("cargo:rustc-link-lib=z");
}
