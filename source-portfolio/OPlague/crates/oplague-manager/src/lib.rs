//! Deterministic policy and planning layer for OPlague Driver & Shell Manager.
//! It never installs, removes, loads, or reconfigures drivers.
#![forbid(unsafe_code)]

pub mod catalog;
pub mod offline;
pub mod operations;
pub mod shell;

/// Read-only status presented by the desktop dashboard.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DashboardStatus {
    /// Metadata catalog state.
    pub catalog: String,
    /// Privileged operation boundary state.
    pub operations: String,
    /// Shell integration state.
    pub shell: String,
}

impl DashboardStatus {
    /// Honest local-first defaults when no cloud or privileged service is configured.
    pub fn local_defaults() -> Self {
        Self {
            catalog: "Каталог: локальный режим · облачный провайдер не настроен".to_owned(),
            operations: "Операции: только планирование · системные изменения отключены".to_owned(),
            shell: "Оболочка: тихий режим · уведомления ОС не подключены".to_owned(),
        }
    }

    /// Format the subsystem states for the desktop status area.
    pub fn summary(&self) -> String {
        format!("{}\n{}\n{}", self.catalog, self.operations, self.shell)
    }
}

#[cfg(test)]
mod tests {
    use super::DashboardStatus;

    #[test]
    fn defaults_do_not_claim_cloud_or_native_mutation() {
        let status = DashboardStatus::local_defaults();
        assert!(status.catalog.contains("не настроен"));
        assert!(status.operations.contains("только планирование"));
        assert!(status.shell.contains("не подключены"));
    }

    #[test]
    fn summary_contains_all_contours() {
        let summary = DashboardStatus::local_defaults().summary();
        assert!(summary.contains("Каталог:"));
        assert!(summary.contains("Операции:"));
        assert!(summary.contains("Оболочка:"));
    }
}
