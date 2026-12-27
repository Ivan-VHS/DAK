const UI: &str = include_str!("../ui/app.slint");

#[test]
fn slint_exposes_the_native_inventory_contract_to_rust() {
    for property in [
        "device-count",
        "pci-count",
        "usb-count",
        "scan-summary",
        "device-list",
        "warnings-text",
        "status-text",
    ] {
        assert!(UI.contains(&format!("property <string> {property}")), "{property}");
    }

    for callback in [
        "scan-requested",
        "export-requested",
        "overview-requested",
        "topology-requested",
        "udb-requested",
        "packages-requested",
        "latency-requested",
        "snapshots-requested",
        "warnings-requested",
    ] {
        assert!(UI.contains(&format!("callback {callback}()")), "{callback}");
    }
}

#[test]
fn right_inspector_keeps_inventory_and_read_only_policy_visible() {
    assert!(UI.contains("ИНСПЕКТОР"));
    assert!(UI.contains("root.device-count"));
    assert!(UI.contains("root.pci-count"));
    assert!(UI.contains("root.usb-count"));
    assert!(UI.contains("root.warnings-text"));
    assert!(UI.contains("LOCAL · READ ONLY · NO DRIVER WRITES"));
}
