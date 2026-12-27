slint::include_modules!();

use oplague_core::{BusType, InventorySnapshot};
use slint::ComponentHandle;
use std::fs::OpenOptions;
use std::io::Write;
use std::time::{SystemTime, UNIX_EPOCH};

fn inventory_text(snapshot: &InventorySnapshot) -> (String, String) {
    if !snapshot.supported {
        let detail = snapshot
            .warnings
            .first()
            .cloned()
            .unwrap_or_else(|| "Системный адаптер этой платформы ещё не подключён.".to_owned());
        return ("Адаптер недоступен".to_owned(), detail);
    }

    if snapshot.devices.is_empty() {
        return (
            "Устройства не обнаружены".to_owned(),
            "Сканирование завершено; проверьте доступность системного инвентаризатора.".to_owned(),
        );
    }

    let names = snapshot
        .devices
        .iter()
        .take(12)
        .map(|device| format!("• {}", device.friendly_name))
        .collect::<Vec<_>>()
        .join("\n");
    let overflow = snapshot.devices.len().saturating_sub(12);
    let summary = if overflow > 0 {
        format!(
            "{} устройств обнаружено (+ ещё {})",
            snapshot.devices.len(),
            overflow
        )
    } else {
        format!("{} устройств обнаружено", snapshot.devices.len())
    };
    let detail = format!(
        "{}\n\nТолько чтение: конфигурация и драйверы не изменялись.",
        names
    );
    (summary, detail)
}

fn warnings_text(snapshot: &InventorySnapshot) -> String {
    if snapshot.warnings.is_empty() {
        return "Предупреждения поставщика не зарегистрированы.".to_owned();
    }

    snapshot
        .warnings
        .iter()
        .enumerate()
        .map(|(index, warning)| format!("{}. {}", index + 1, warning))
        .collect::<Vec<_>>()
        .join("\n")
}

fn apply_snapshot(window: &MainWindow, snapshot: &InventorySnapshot) {
    let (summary, detail) = inventory_text(snapshot);
    let pci_count = snapshot
        .devices
        .iter()
        .filter(|device| device.bus == BusType::Pci)
        .count();
    let usb_count = snapshot
        .devices
        .iter()
        .filter(|device| device.bus == BusType::Usb)
        .count();

    window.set_device_count(snapshot.devices.len().to_string().into());
    window.set_pci_count(pci_count.to_string().into());
    window.set_usb_count(usb_count.to_string().into());
    window.set_devices_summary(summary.into());
    window.set_device_list(detail.into());
    window.set_warnings_text(warnings_text(snapshot).into());

    let provider_state = if snapshot.supported {
        "provider available"
    } else {
        "provider unavailable"
    };
    window.set_status_message(
        format!(
            "{} · {} · coverage complete: {}",
            snapshot.platform, provider_state, snapshot.coverage_complete
        )
        .into(),
    );
}

fn export_snapshot() -> Result<String, String> {
    let snapshot = oplague_hardware::discover();
    let (summary, _details) = inventory_text(&snapshot);
    let pci_count = snapshot
        .devices
        .iter()
        .filter(|device| device.bus == BusType::Pci)
        .count();
    let usb_count = snapshot
        .devices
        .iter()
        .filter(|device| device.bus == BusType::Usb)
        .count();
    let payload = format!(
        "OPlague hardware snapshot\nPlatform: {}\nProvider supported: {}\nCoverage complete: {}\nDevices: {}\nPCI: {}\nUSB: {}\n\n{}\n\nWarnings:\n{}\n",
        snapshot.platform,
        snapshot.supported,
        snapshot.coverage_complete,
        snapshot.devices.len(),
        pci_count,
        usb_count,
        summary,
        warnings_text(&snapshot)
    );

    let timestamp = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_millis();
    for attempt in 0..8_u8 {
        let path = std::env::temp_dir().join(format!("oplague-inventory-{timestamp}-{attempt}.txt"));
        match OpenOptions::new().write(true).create_new(true).open(&path) {
            Ok(mut file) => {
                if let Err(error) = file.write_all(payload.as_bytes()) {
                    drop(file);
                    let _ = std::fs::remove_file(&path);
                    return Err(error.to_string());
                }
                return Ok(path.display().to_string());
            }
            Err(error) if error.kind() == std::io::ErrorKind::AlreadyExists => continue,
            Err(error) => return Err(error.to_string()),
        }
    }

    Err("Не удалось создать уникальный файл снимка.".to_owned())
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let window = MainWindow::new()?;
    let initial = oplague_hardware::discover();
    apply_snapshot(&window, &initial);

    let scan_window = window.as_weak();
    window.on_scan_requested(move || {
        let snapshot = oplague_hardware::discover();
        if let Some(window) = scan_window.upgrade() {
            apply_snapshot(&window, &snapshot);
        }
    });

    let export_window = window.as_weak();
    window.on_export_requested(move || {
        let message = match export_snapshot() {
            Ok(path) => format!("Снимок сохранён: {}", path),
            Err(error) => format!("Экспорт снимка не выполнен: {}", error),
        };
        if let Some(window) = export_window.upgrade() {
            window.set_status_message(message.into());
        }
    });

    let overview_window = window.as_weak();
    window.on_overview_requested(move || {
        let snapshot = oplague_hardware::discover();
        if let Some(window) = overview_window.upgrade() {
            apply_snapshot(&window, &snapshot);
        }
    });

    let topology_window = window.as_weak();
    window.on_topology_requested(move || {
        if let Some(window) = topology_window.upgrade() {
            let message = format!(
                "Топология шин · PCI: {} · USB: {} · всего: {}. Данные получены последним сканированием.",
                window.get_pci_count(),
                window.get_usb_count(),
                window.get_device_count()
            );
            window.set_status_message(message.into());
        }
    });

    let udb_window = window.as_weak();
    window.on_udb_requested(move || {
        if let Some(window) = udb_window.upgrade() {
            window.set_status_message(
                "UDB · нормализованная модель устройств доступна только для чтения; управляющие операции не подключены."
                    .into(),
            );
        }
    });

    let packages_window = window.as_weak();
    window.on_packages_requested(move || {
        if let Some(window) = packages_window.upgrade() {
            window.set_status_message(
                "Пакеты и обновления · API проверки и установки пакетов не подключён. Системных изменений не выполнялось."
                    .into(),
            );
        }
    });

    let latency_window = window.as_weak();
    window.on_latency_requested(move || {
        if let Some(window) = latency_window.upgrade() {
            window.set_status_message(
                "Лаборатория задержек · ETW/DPC/ISR провайдер ещё не подключён; значения не подменяются."
                    .into(),
            );
        }
    });

    let snapshots_window = window.as_weak();
    window.on_snapshots_requested(move || {
        if let Some(window) = snapshots_window.upgrade() {
            window.set_status_text(
                "Snapshot & Recovery · история сохранённых снимков ещё не подключена. Используйте Export snapshot для создания локального файла."
                    .into(),
            );
        }
    });

    let warnings_window = window.as_weak();
    window.on_warnings_requested(move || {
        if let Some(window) = warnings_window.upgrade() {
            let warnings = window.get_warnings_text();
            window.set_status_message(warnings);
        }
    });

    window.run()?;
    Ok(())
}
