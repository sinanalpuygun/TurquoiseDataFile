use std::env;
use std::path::PathBuf;

fn main() {
    let manifest_dir = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap());
    let default_build_dir = manifest_dir.join("../build");

    let build_dir = env::var("TQDF_BUILD_DIR")
        .map(PathBuf::from)
        .unwrap_or(default_build_dir);

    println!("cargo:rerun-if-env-changed=TQDF_BUILD_DIR");
    println!("cargo:rustc-link-search=native={}", build_dir.display());
    println!("cargo:rustc-link-lib=dylib=tqdf");

    #[cfg(target_os = "linux")]
    println!("cargo:rustc-link-arg=-Wl,-rpath,{}", build_dir.display());
}