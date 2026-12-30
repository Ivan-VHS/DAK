fn main() {
    slint_build::compile("ui/app.slint").expect("Slint UI compilation failed");

    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("windows") {
        let mut resource = winresource::WindowsResource::new();
        resource.set_manifest_file("windows/app.manifest");
        resource
            .compile()
            .expect("Failed to embed the Per-Monitor-V2 Windows application manifest");
        println!("cargo:rerun-if-changed=windows/app.manifest");
    }
}
