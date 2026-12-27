//! Safety preflight and a bounded operation state machine.
//! This module constructs plans and journals only; it has no privileged executor.

/// Requested maintenance action.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RequestedAction {
    /// Prepare a package update.
    Install,
    /// Prepare package removal.
    Remove,
    /// Prepare restoration of a prior state.
    Rollback,
}

/// Criticality of the target device.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DeviceCriticality {
    /// Ordinary peripheral.
    Ordinary,
    /// Active network path.
    Network,
    /// Boot or storage controller.
    BootStorage,
    /// Display or graphics subsystem.
    Graphics,
    /// Power-management subsystem.
    Power,
    /// Audio subsystem.
    Audio,
    /// Device class is unknown.
    Unknown,
}

/// Facts that a privileged service must revalidate immediately before any future mutation.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PreflightContext {
    /// Calling process has been authenticated by the local service.
    pub service_authenticated: bool,
    /// Operation has the required system privilege.
    pub elevated: bool,
    /// User confirmed this exact target and change set.
    pub exact_user_confirmation: bool,
    /// Recovery snapshot was created and verified.
    pub recovery_point_verified: bool,
    /// Artifact digest matches the trusted manifest.
    pub artifact_hash_verified: bool,
    /// Platform signature verifier accepted the package.
    pub package_signature_verified: bool,
    /// Hardware ID, OS build and architecture checks passed.
    pub compatibility_evidence_matches: bool,
    /// Free bytes available on the target volume.
    pub free_bytes: u64,
    /// Required free bytes including staging margin.
    pub required_free_bytes: u64,
    /// Target files are not held open by a conflicting operation.
    pub target_files_unlocked: bool,
    /// Package is already available locally for an offline-safe operation.
    pub artifact_available_offline: bool,
    /// Another route exists if the network interface is interrupted.
    pub alternate_network_path: bool,
    /// Power conditions and maintenance-window conditions are acceptable.
    pub power_and_window_safe: bool,
    /// This operation is expected to require an OS reboot.
    pub requires_reboot: bool,
}

/// Stable preflight finding code.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PreflightCode {
    /// Operation ID is malformed.
    InvalidPlanId,
    /// Device criticality is unknown.
    DeviceCriticalityUnknown,
    /// Local service authentication is missing.
    ServiceNotAuthenticated,
    /// Required elevation is missing.
    ElevationRequired,
    /// Exact user confirmation is missing.
    UserConfirmationRequired,
    /// Verified restore point is missing.
    RecoveryPointRequired,
    /// Artifact hash check failed.
    ArtifactHashUnverified,
    /// Platform signature is unverified.
    PackageSignatureUnverified,
    /// Compatibility evidence is incomplete or mismatched.
    CompatibilityUnverified,
    /// Required staging space is unavailable.
    InsufficientDiskSpace,
    /// Files are locked by another operation.
    TargetFilesLocked,
    /// Package has no offline copy.
    OfflineArtifactMissing,
    /// Updating the active network path has no alternative route.
    NetworkRecoveryPathMissing,
    /// Power or maintenance-window condition is unsafe.
    MaintenanceWindowUnsafe,
}

/// One preflight result.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PreflightCheck {
    /// Stable result code.
    pub code: PreflightCode,
    /// Whether the corresponding guard passed.
    pub passed: bool,
}

/// Evaluate all common guards and add a network recovery check for active network devices.
pub fn evaluate_preflight(
    plan_id: &str,
    criticality: DeviceCriticality,
    context: &PreflightContext,
) -> Vec<PreflightCheck> {
    let mut checks = vec![
        PreflightCheck {
            code: PreflightCode::InvalidPlanId,
            passed: valid_token(plan_id),
        },
        PreflightCheck {
            code: PreflightCode::DeviceCriticalityUnknown,
            passed: criticality != DeviceCriticality::Unknown,
        },
        PreflightCheck {
            code: PreflightCode::ServiceNotAuthenticated,
            passed: context.service_authenticated,
        },
        PreflightCheck {
            code: PreflightCode::ElevationRequired,
            passed: context.elevated,
        },
        PreflightCheck {
            code: PreflightCode::UserConfirmationRequired,
            passed: context.exact_user_confirmation,
        },
        PreflightCheck {
            code: PreflightCode::RecoveryPointRequired,
            passed: context.recovery_point_verified,
        },
        PreflightCheck {
            code: PreflightCode::ArtifactHashUnverified,
            passed: context.artifact_hash_verified,
        },
        PreflightCheck {
            code: PreflightCode::PackageSignatureUnverified,
            passed: context.package_signature_verified,
        },
        PreflightCheck {
            code: PreflightCode::CompatibilityUnverified,
            passed: context.compatibility_evidence_matches,
        },
        PreflightCheck {
            code: PreflightCode::InsufficientDiskSpace,
            passed: context.free_bytes >= context.required_free_bytes,
        },
        PreflightCheck {
            code: PreflightCode::TargetFilesLocked,
            passed: context.target_files_unlocked,
        },
        PreflightCheck {
            code: PreflightCode::OfflineArtifactMissing,
            passed: context.artifact_available_offline,
        },
        PreflightCheck {
            code: PreflightCode::MaintenanceWindowUnsafe,
            passed: context.power_and_window_safe,
        },
    ];

    if criticality == DeviceCriticality::Network {
        checks.push(PreflightCheck {
            code: PreflightCode::NetworkRecoveryPathMissing,
            passed: context.alternate_network_path,
        });
    }

    checks
}

/// Operation state.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TransactionState {
    /// Plan exists but has not started preflight.
    Planned,
    /// Safety checks are in progress.
    Preflight,
    /// Recovery snapshot is being created.
    SnapshotCreating,
    /// Package is being staged by a future native adapter.
    Staging,
    /// A future native adapter is applying the change.
    Applying,
    /// The affected device is being checked.
    Verifying,
    /// OS reports that a reboot is required.
    RebootRequired,
    /// Operation completed and passed post-checks.
    Completed,
    /// Previous state is being restored by a future native adapter.
    RollingBack,
    /// Previous state was restored.
    RolledBack,
    /// Operation failed before partial mutation.
    Failed,
    /// Automatic restoration did not fully recover the previous state.
    FailedPartial,
}

/// High-level disposition for an operation request.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlanDisposition {
    /// Preflight has one or more failed guards.
    Blocked,
    /// Guards were modelled, but no native privileged executor is provided in this version.
    PlanOnlyAwaitingNativeService,
}

/// A non-executable maintenance plan.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct OperationPlan {
    /// Caller-supplied operation identity.
    pub plan_id: String,
    /// Requested action.
    pub action: RequestedAction,
    /// Device criticality.
    pub criticality: DeviceCriticality,
    /// Whether a reboot is expected.
    pub requires_reboot: bool,
    /// Preflight checks.
    pub checks: Vec<PreflightCheck>,
    /// Ordered state path for a future host service.
    pub stages: Vec<TransactionState>,
    /// Disposition; this version never executes the plan.
    pub disposition: PlanDisposition,
}

/// Build a plan. Even successful preflight does not authorize or invoke mutation.
pub fn create_operation_plan(
    plan_id: impl Into<String>,
    action: RequestedAction,
    criticality: DeviceCriticality,
    context: &PreflightContext,
) -> OperationPlan {
    let plan_id = plan_id.into();
    let checks = evaluate_preflight(&plan_id, criticality, context);
    let passed = checks.iter().all(|check| check.passed);

    let mut stages = vec![
        TransactionState::Planned,
        TransactionState::Preflight,
        TransactionState::SnapshotCreating,
        TransactionState::Staging,
        TransactionState::Applying,
        TransactionState::Verifying,
    ];

    if context.requires_reboot {
        stages.push(TransactionState::RebootRequired);
        stages.push(TransactionState::Verifying);
    }
    stages.push(TransactionState::Completed);

    OperationPlan {
        plan_id,
        action,
        criticality,
        requires_reboot: context.requires_reboot,
        checks,
        stages,
        disposition: if passed {
            PlanDisposition::PlanOnlyAwaitingNativeService
        } else {
            PlanDisposition::Blocked
        },
    }
}

fn valid_token(value: &str) -> bool {
    !value.is_empty()
        && value.len() <= 96
        && value
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || b"._-".contains(&byte))
}

/// Whether a state transition is permitted by the driver-operation state machine.
pub fn transition_allowed(from: TransactionState, to: TransactionState) -> bool {
    use TransactionState::*;

    matches!(
        (from, to),
        (Planned, Preflight | Failed)
            | (Preflight, SnapshotCreating | Failed)
            | (SnapshotCreating, Staging | Failed)
            | (Staging, Applying | RollingBack | Failed)
            | (Applying, Verifying | RollingBack | Failed)
            | (Verifying, RebootRequired | Completed | RollingBack | Failed)
            | (RebootRequired, Verifying | RollingBack | Failed)
            | (RollingBack, RolledBack | FailedPartial)
    )
}

/// One append-only in-memory transition receipt.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct JournalEntry {
    /// One-based sequence number.
    pub sequence: u64,
    /// Elapsed monotonic milliseconds supplied by the host.
    pub elapsed_ms: u64,
    /// New state.
    pub state: TransactionState,
    /// Bounded reason code.
    pub reason_code: String,
}

/// Transaction journal errors.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum JournalError {
    /// The operation identity is invalid.
    InvalidIdentity,
    /// The requested transition is not in the state machine.
    InvalidTransition,
    /// Elapsed time did not increase monotonically.
    NonMonotonicTime,
    /// The reason code is not a bounded token.
    InvalidReasonCode,
}

/// Append-only transition journal. Persistence is deliberately left to a future storage adapter.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TransactionJournal {
    transaction_id: String,
    current: TransactionState,
    last_elapsed_ms: Option<u64>,
    entries: Vec<JournalEntry>,
}

impl TransactionJournal {
    /// Create an empty journal in Planned state.
    pub fn new(transaction_id: impl Into<String>) -> Result<Self, JournalError> {
        let transaction_id = transaction_id.into();
        if !valid_token(&transaction_id) {
            return Err(JournalError::InvalidIdentity);
        }

        Ok(Self {
            transaction_id,
            current: TransactionState::Planned,
            last_elapsed_ms: None,
            entries: Vec::new(),
        })
    }

    /// Stable transaction identity.
    pub fn transaction_id(&self) -> &str {
        &self.transaction_id
    }

    /// Current transaction state.
    pub fn current_state(&self) -> TransactionState {
        self.current
    }

    /// Read-only journal entries.
    pub fn entries(&self) -> &[JournalEntry] {
        &self.entries
    }

    /// Append one legal state transition using host-supplied monotonic elapsed time.
    pub fn record(
        &mut self,
        next: TransactionState,
        elapsed_ms: u64,
        reason_code: impl Into<String>,
    ) -> Result<(), JournalError> {
        if !transition_allowed(self.current, next) {
            return Err(JournalError::InvalidTransition);
        }
        if self
            .last_elapsed_ms
            .is_some_and(|last| elapsed_ms <= last)
        {
            return Err(JournalError::NonMonotonicTime);
        }

        let reason_code = reason_code.into();
        if !valid_token(&reason_code) {
            return Err(JournalError::InvalidReasonCode);
        }

        let sequence = self.entries.len() as u64 + 1;
        self.entries.push(JournalEntry {
            sequence,
            elapsed_ms,
            state: next,
            reason_code,
        });
        self.current = next;
        self.last_elapsed_ms = Some(elapsed_ms);
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn safe_context() -> PreflightContext {
        PreflightContext {
            service_authenticated: true,
            elevated: true,
            exact_user_confirmation: true,
            recovery_point_verified: true,
            artifact_hash_verified: true,
            package_signature_verified: true,
            compatibility_evidence_matches: true,
            free_bytes: 4_000_000,
            required_free_bytes: 1_000_000,
            target_files_unlocked: true,
            artifact_available_offline: true,
            alternate_network_path: true,
            power_and_window_safe: true,
            requires_reboot: false,
        }
    }

    #[test]
    fn network_operation_requires_an_alternate_path() {
        let mut context = safe_context();
        context.alternate_network_path = false;

        let checks = evaluate_preflight("plan-1", DeviceCriticality::Network, &context);
        assert!(checks.iter().any(|check| {
            check.code == PreflightCode::NetworkRecoveryPathMissing && !check.passed
        }));
    }

    #[test]
    fn unknown_device_class_blocks_preflight() {
        let plan = create_operation_plan(
            "plan-unknown",
            RequestedAction::Install,
            DeviceCriticality::Unknown,
            &safe_context(),
        );
        assert_eq!(plan.disposition, PlanDisposition::Blocked);
    }

    #[test]
    fn even_a_clean_plan_never_executes() {
        let plan = create_operation_plan(
            "plan-2",
            RequestedAction::Install,
            DeviceCriticality::Ordinary,
            &safe_context(),
        );
        assert_eq!(
            plan.disposition,
            PlanDisposition::PlanOnlyAwaitingNativeService
        );
    }

    #[test]
    fn reboot_stage_is_included_only_when_requested() {
        let mut context = safe_context();
        context.requires_reboot = true;

        let plan = create_operation_plan(
            "plan-reboot",
            RequestedAction::Install,
            DeviceCriticality::Ordinary,
            &context,
        );

        assert!(plan.requires_reboot);
        assert_eq!(
            plan.stages
                .iter()
                .filter(|stage| **stage == TransactionState::RebootRequired)
                .count(),
            1
        );
        assert_eq!(
            plan.stages
                .iter()
                .filter(|stage| **stage == TransactionState::Verifying)
                .count(),
            2
        );
    }

    #[test]
    fn unknown_signature_blocks_preflight() {
        let mut context = safe_context();
        context.package_signature_verified = false;

        let plan = create_operation_plan(
            "plan-3",
            RequestedAction::Install,
            DeviceCriticality::Ordinary,
            &context,
        );
        assert_eq!(plan.disposition, PlanDisposition::Blocked);
    }

    #[test]
    fn state_machine_rejects_skipped_stages() {
        assert!(!transition_allowed(
            TransactionState::Planned,
            TransactionState::Applying
        ));
        assert!(transition_allowed(
            TransactionState::Applying,
            TransactionState::RollingBack
        ));
        assert!(!transition_allowed(
            TransactionState::Completed,
            TransactionState::RollingBack
        ));
    }

    #[test]
    fn journal_checks_order_and_monotonic_time() {
        let mut journal = TransactionJournal::new("tx-42").unwrap();
        journal
            .record(TransactionState::Preflight, 5, "preflight.begin")
            .unwrap();
        assert_eq!(
            journal.record(TransactionState::SnapshotCreating, 5, "snapshot.begin"),
            Err(JournalError::NonMonotonicTime)
        );
        journal
            .record(TransactionState::SnapshotCreating, 6, "snapshot.begin")
            .unwrap();
        assert_eq!(journal.entries()[1].sequence, 2);
    }
}
