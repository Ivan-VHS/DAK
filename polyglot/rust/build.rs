fn main() {
    println!("cargo:rerun-if-env-changed=VHS_POLYGLOT_NATIVE_DIR");

    if let Ok(native_dir) = std::env::var("VHS_POLYGLOT_NATIVE_DIR") {
        println!("cargo:rustc-link-search=native={native_dir}");
    }
}
