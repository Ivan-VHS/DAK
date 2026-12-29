//! Transaction planning and guarded execution for driver lifecycle changes.
//!
//! The core crate never performs operating-system mutations. This module
//! separates a reviewed plan from a platform adapter and makes each lifecycle
//! transition explicit, auditable, and reversible when a provider supports it.

use std::collections::BTreeSet;

/// Stable identifier for a hardware instance.
#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct DeviceKey(String);

impl DeviceKey {
    /// Validate and create a normalized device key.
    pub fn parse(value: impl Into<String>) -> Result<Self, TransactionError> {
        let value = value.into();
        let trimmed = value.trim();
        if trimmed.is_empty()
            || trimmed.len() > 240
            || trimmed.chars().any(char::is_control)
        {
            return Err(TransactionError::InvalidInput(
                "device key must contain 1..240 printable characters".into(),
            ));
        }
        Ok(Self(trimmed.to_ascii_uppercase()))
    }

    /// Return the canonical key.
    pub fn as_str(&self) -> &str {
        &self.0
    }
}

/// Driver package signature result, derived only from a trusted verifier.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PackageSignature {
    /// Platform trust API reports a valid signature.
    Verified,
    /// Platform trust API reports an invalid signature.
    Invalid,
    /// No trusted verifier result is available.
    Unknown,
}

/// Requested lifecycle operation.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DriverOperation {
    /// Add a driver package to an unbound device.
    Install,
    /// Replace a currently bound package.
    Update,
    /// Restore a previously captured package.
    Rollback,
    /// Remove an existing binding.
    Remove,
}

/// Transaction lifecycle. Terminal states cannot be reopened.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TransactionPhase {
    Draft,
    Prepared,
    Applied,
    Verified,
    Committed,
    RolledBack,
    Failed,
}

/// Execution mode. Dry-run is the default and cannot change device state.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ExecutionMode {
    DryRun,
    Apply,
}

/// Platform facts required before a package can be proposed.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DeviceContext {
    pub key: DeviceKey,
    pub hardware_ids: BTreeSet<String>,
    pub present: bool,
    pub locked: bool,
    pub administrator: bool,
    pub external_power: bool,
    pub revision: u64,
}

impl DeviceContext {
    /// Construct a context from normalized hardware identifiers.
    pub fn new<I, S>(
        key: DeviceKey,
        hardware_ids: I,
        revision: u64,
    ) -> Result<Self, TransactionError>
    where
        I: IntoIterator<Item = S>,
        S: Into<String>,
    {
        let mut normalized = BTreeSet::new();
        for raw in hardware_ids {
            let value = raw.into();
            let value = value.trim().to_ascii_uppercase();
            if value.is_empty() || value.len() > 240 || value.chars().any(char::is_control) {
                return Err(TransactionError::InvalidInput(
                    "hardware identifier is empty or malformed".into(),
                ));
            }
            normalized.insert(value);
        }
        if normalized.is_empty() {
            return Err(TransactionError::InvalidInput(
                "at least one hardware identifier is required".into(),
            ));
        }
        Ok(Self {
            key,
            hardware_ids: normalized,
            present: true,
            locked: false,
            administrator: false,
            external_power: true,
            revision,
        })
    }
}

/// Driver package metadata. The payload itself remains owned by a provider.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DriverPackage {
    pub package_id: String,
    pub version: String,
    pub hardware_ids: BTreeSet<String>,
    pub signature: PackageSignature,
    pub sha256: String,
    pub source: String,
    pub size_bytes: u64,
}

impl DriverPackage {
    /// Validate package metadata without trusting a filename or registry label.
    pub fn validate(&self) -> Result<(), TransactionError> {
        validate_text(&self.package_id, "package id", 128)?;
        validate_text(&self.version, "package version", 64)?;
        validate_text(&self.source, "package source", 512)?;
        if self.hardware_ids.is_empty() {
            return Err(TransactionError::InvalidInput(
                "driver package has no hardware identifiers".into(),
            ));
        }
        if self.sha256.len() != 64
            || !self.sha256.bytes().all(|b| b.is_ascii_hexdigit())
        {
            return Err(TransactionError::InvalidInput(
                "package SHA-256 must be exactly 64 hexadecimal characters".into(),
            ));
        }
        if self.size_bytes == 0 {
            return Err(TransactionError::InvalidInput(
                "empty driver packages cannot be staged".into(),
            ));
        }
        for id in &self.hardware_ids {
            validate_text(id, "hardware id", 240)?;
        }
        Ok(())
    }

    /// Whether a package declares support for at least one device hardware ID.
    pub fn matches(&self, device: &DeviceContext) -> bool {
        self.hardware_ids
            .iter()
            .any(|candidate| device.hardware_ids.contains(candidate))
    }
}

/// Existing binding details captured before planning a mutation.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ExistingBinding {
    pub package_id: String,
    pub version: String,
    pub sha256: String,
    pub captured: bool,
    pub healthy: bool,
}

/// Policy is intentionally restrictive. A UI may display a reason to the user,
/// but it may not silently weaken these requirements.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TransactionPolicy {
    pub require_verified_signature: bool,
    pub require_backup_before_mutation: bool,
    pub require_administrator: bool,
    pub require_external_power: bool,
    pub max_package_bytes: u64,
    pub allow_remove_without_replacement: bool,
}

impl Default for TransactionPolicy {
    fn default() -> Self {
        Self {
            require_verified_signature: true,
            require_backup_before_mutation: true,
            require_administrator: true,
            require_external_power: true,
            max_package_bytes: 1_073_741_824,
            allow_remove_without_replacement: false,
        }
    }
}

/// Immutable plan returned before a platform adapter is allowed to execute.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DriverPlan {
    pub transaction_id: String,
    pub idempotency_key: String,
    pub device: DeviceKey,
    pub operation: DriverOperation,
    pub expected_revision: u64,
    pub package: Option<DriverPackage>,
    pub previous: Option<ExistingBinding>,
    pub reasons: Vec<String>,
    pub estimated_bytes: u64,
}

/// Transaction state and an append-only in-memory audit trail.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DriverTransaction {
    pub plan: DriverPlan,
    pub phase: TransactionPhase,
    pub phase_revision: u64,
    pub events: Vec<TransactionEvent>,
}

/// One auditable state change.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TransactionEvent {
    pub revision: u64,
    pub phase: TransactionPhase,
    pub code: &'static str,
    pub detail: String,
}

/// Error taxonomy stable enough for UI, CLI and telemetry.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum TransactionError {
    InvalidInput(String),
    PolicyDenied(String),
    StaleRevision { expected: u64, actual: u64 },
    InvalidTransition { from: TransactionPhase, to: TransactionPhase },
    Provider(String),
    Verification(String),
}

impl std::fmt::Display for TransactionError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::InvalidInput(message) => write!(f, "invalid input: {message}"),
            Self::PolicyDenied(message) => write!(f, "policy denied: {message}"),
            Self::StaleRevision { expected, actual } => {
                write!(f, "stale device revision: expected {expected}, found {actual}")
            }
            Self::InvalidTransition { from, to } => {
                write!(f, "invalid transaction transition: {from:?} -> {to:?}")
            }
            Self::Provider(message) => write!(f, "platform provider failed: {message}"),
            Self::Verification(message) => write!(f, "post-change verification failed: {message}"),
        }
    }
}

impl std::error::Error for TransactionError {}

fn validate_text(value: &str, name: &str, limit: usize) -> Result<(), TransactionError> {
    let trimmed = value.trim();
    if trimmed.is_empty() || trimmed.len() > limit || trimmed.chars().any(char::is_control) {
        return Err(TransactionError::InvalidInput(format!(
            "{name} must contain 1..{limit} printable characters"
        )));
    }
    Ok(())
}

/// Build a plan without performing an installation, removal, or reboot.
pub fn build_plan(
    device: &DeviceContext,
    operation: DriverOperation,
    package: Option<DriverPackage>,
    previous: Option<ExistingBinding>,
    policy: &TransactionPolicy,
) -> Result<DriverPlan, TransactionError> {
    if !device.present {
        return Err(TransactionError::PolicyDenied("device is not present".into()));
    }
    if device.locked {
        return Err(TransactionError::PolicyDenied(
            "device is reserved by another transaction".into(),
        ));
    }
    if policy.require_administrator && !device.administrator {
        return Err(TransactionError::PolicyDenied(
            "administrator authorization is required".into(),
        ));
    }
    if policy.require_external_power && !device.external_power {
        return Err(TransactionError::PolicyDenied(
            "external power is required for driver mutation".into(),
        ));
    }

    match operation {
        DriverOperation::Install if previous.is_some() => {
            return Err(TransactionError::PolicyDenied(
                "install requires an unbound device; use update instead".into(),
            ));
        }
        DriverOperation::Update | DriverOperation::Rollback if previous.is_none() => {
            return Err(TransactionError::PolicyDenied(
                "update and rollback require a captured current binding".into(),
            ));
        }
        DriverOperation::Remove if previous.is_none() => {
            return Err(TransactionError::PolicyDenied(
                "remove requires an existing driver binding".into(),
            ));
        }
        _ => {}
    }

    let estimated_bytes = if let Some(candidate) = &package {
        candidate.validate()?;
        if !candidate.matches(device) {
            return Err(TransactionError::PolicyDenied(
                "package hardware IDs do not match the selected device".into(),
            ));
        }
        if candidate.size_bytes > policy.max_package_bytes {
            return Err(TransactionError::PolicyDenied(
                "package exceeds the configured size limit".into(),
            ));
        }
        if policy.require_verified_signature && candidate.signature != PackageSignature::Verified {
            return Err(TransactionError::PolicyDenied(
                "a verified package signature is required".into(),
            ));
        }
        candidate.size_bytes
    } else {
        if operation != DriverOperation::Remove {
            return Err(TransactionError::InvalidInput(
                "a package is required for install, update and rollback".into(),
            ));
        }
        if !policy.allow_remove_without_replacement {
            return Err(TransactionError::PolicyDenied(
                "policy does not permit an uninstall-only operation".into(),
            ));
        }
        0
    };

    if policy.require_backup_before_mutation {
        if let Some(binding) = &previous {
            if !binding.captured || binding.sha256.len() != 64 {
                return Err(TransactionError::PolicyDenied(
                    "current driver must have a verified recovery snapshot".into(),
                ));
            }
        }
    }

    if operation == DriverOperation::Rollback {
        let old = previous.as_ref().expect("checked above");
        if let Some(candidate) = &package {
            if !candidate.sha256.eq_ignore_ascii_case(&old.sha256) {
                return Err(TransactionError::PolicyDenied(
                    "rollback package digest does not match the captured binding".into(),
                ));
            }
        }
    }

    let package_key = package
        .as_ref()
        .map(|item| format!("{}:{}:{}", item.package_id, item.version, item.sha256))
        .unwrap_or_else(|| "remove".to_owned());
    let identity = format!(
        "{}|{:?}|{}|{}",
        device.key.as_str(),
        operation,
        device.revision,
        package_key
    );
    let idempotency_key = stable_fingerprint(identity.as_bytes());
    let transaction_id = format!("drv-{}", &idempotency_key[..16]);
    let mut reasons = vec![
        "plan-only: no platform state has been modified".to_owned(),
        "device revision is checked again immediately before apply".to_owned(),
    ];
    if policy.require_backup_before_mutation {
        reasons.push("recovery snapshot required by policy".to_owned());
    }
    Ok(DriverPlan {
        transaction_id,
        idempotency_key,
        device: device.key.clone(),
        operation,
        expected_revision: device.revision,
        package,
        previous,
        reasons,
        estimated_bytes,
    })
}

/// Stable non-cryptographic fingerprint for idempotency labels only.
/// Package authenticity must use the supplied SHA-256 and trusted OS verifier.
fn stable_fingerprint(bytes: &[u8]) -> String {
    let mut first = 0xcbf29ce484222325u64;
    let mut second = 0x84222325cbf29ce4u64;
    for byte in bytes {
        first ^= u64::from(*byte);
        first = first.wrapping_mul(0x100000001b3);
        second ^= u64::from((*byte).wrapping_add(0x5b));
        second = second.wrapping_mul(0x100000001b3);
    }
    format!("{first:016x}{second:016x}{:016x}{:016x}",
        first.rotate_left(17) ^ second,
        second.rotate_right(11) ^ first)
}

impl DriverTransaction {
    /// Start a transaction in the prepared state after a plan is accepted.
    pub fn prepare(plan: DriverPlan) -> Self {
        let mut tx = Self {
            plan,
            phase: TransactionPhase::Draft,
            phase_revision: 0,
            events: Vec::new(),
        };
        tx.transition(TransactionPhase::Prepared, "DRV-TXN-0001",
            "plan accepted; no platform mutation has occurred".into())
            .expect("draft to prepared is a valid transition");
        tx
    }

    /// Move the transaction to a new state and retain an ordered event.
    pub fn transition(
        &mut self,
        next: TransactionPhase,
        code: &'static str,
        detail: String,
    ) -> Result<(), TransactionError> {
        let allowed = matches!(
            (self.phase, next),
            (TransactionPhase::Draft, TransactionPhase::Prepared)
                | (TransactionPhase::Prepared, TransactionPhase::Applied)
                | (TransactionPhase::Applied, TransactionPhase::Verified)
                | (TransactionPhase::Verified, TransactionPhase::Committed)
                | (TransactionPhase::Prepared, TransactionPhase::Failed)
                | (TransactionPhase::Applied, TransactionPhase::Failed)
                | (TransactionPhase::Applied, TransactionPhase::RolledBack)
                | (TransactionPhase::Verified, TransactionPhase::RolledBack)
                | (TransactionPhase::Failed, TransactionPhase::RolledBack)
        );
        if !allowed {
            return Err(TransactionError::InvalidTransition {
                from: self.phase,
                to: next,
            });
        }
        self.phase_revision = self.phase_revision.checked_add(1).ok_or_else(|| {
            TransactionError::InvalidInput(
                "transaction phase revision counter is exhausted".into(),
            )
        })?;
        self.phase = next;
        self.events.push(TransactionEvent {
            revision: self.phase_revision,
            phase: next,
            code,
            detail,
        });
        Ok(())
    }

    /// True after a committed or rolled-back terminal outcome.
    pub fn is_terminal(&self) -> bool {
        matches!(
            self.phase,
            TransactionPhase::Committed | TransactionPhase::RolledBack
        )
    }
}

/// Platform adapter boundary. Implementations must independently enforce OS
/// privilege and package-verification requirements.
pub trait DriverBackend {
    type Snapshot;
    type Staged;

    fn current_revision(&mut self, device: &DeviceKey) -> Result<u64, TransactionError>;
    fn capture(&mut self, plan: &DriverPlan) -> Result<Self::Snapshot, TransactionError>;
    fn stage(&mut self, plan: &DriverPlan) -> Result<Self::Staged, TransactionError>;
    fn apply(&mut self, plan: &DriverPlan, staged: &Self::Staged)
        -> Result<(), TransactionError>;
    fn verify(&mut self, plan: &DriverPlan) -> Result<(), TransactionError>;
    fn restore(
        &mut self,
        plan: &DriverPlan,
        snapshot: &Self::Snapshot,
    ) -> Result<(), TransactionError>;
}

/// Outcome distinguishes an inspected dry-run from a completed state change.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ExecutionOutcome {
    DryRun { transaction_id: String, reasons: Vec<String> },
    Committed { transaction_id: String, revision: u64 },
    RolledBack { transaction_id: String, reason: String },
}

/// Execute a reviewed plan. Dry-run exits before any backend mutator is called.
pub fn execute<B: DriverBackend>(
    backend: &mut B,
    plan: DriverPlan,
    mode: ExecutionMode,
) -> Result<ExecutionOutcome, TransactionError> {
    if mode == ExecutionMode::DryRun {
        return Ok(ExecutionOutcome::DryRun {
            transaction_id: plan.transaction_id.clone(),
            reasons: plan.reasons.clone(),
        });
    }

    let actual = backend.current_revision(&plan.device)?;
    if actual != plan.expected_revision {
        return Err(TransactionError::StaleRevision {
            expected: plan.expected_revision,
            actual,
        });
    }

    let snapshot = if plan.previous.is_some() {
        Some(backend.capture(&plan)?)
    } else {
        None
    };
    let staged = backend.stage(&plan)?;
    let mut transaction = DriverTransaction::prepare(plan.clone());
    if let Err(error) = backend.apply(&plan, &staged) {
        transaction.transition(
            TransactionPhase::Failed,
            "DRV-TXN-0002",
            error.to_string(),
        )?;
        if let Some(snapshot) = snapshot.as_ref() {
            backend.restore(&plan, snapshot)?;
            transaction.transition(
                TransactionPhase::RolledBack,
                "DRV-TXN-0003",
                "apply failed; captured state restored".into(),
            )?;
            return Ok(ExecutionOutcome::RolledBack {
                transaction_id: plan.transaction_id,
                reason: error.to_string(),
            });
        }
        return Err(error);
    }
    transaction.transition(
        TransactionPhase::Applied,
        "DRV-TXN-0004",
        "platform adapter reported apply success".into(),
    )?;

    if let Err(error) = backend.verify(&plan) {
        transaction.transition(
            TransactionPhase::Failed,
            "DRV-TXN-0005",
            error.to_string(),
        )?;
        if let Some(snapshot) = snapshot.as_ref() {
            backend.restore(&plan, snapshot)?;
            transaction.transition(
                TransactionPhase::RolledBack,
                "DRV-TXN-0006",
                "verification failed; captured state restored".into(),
            )?;
            return Ok(ExecutionOutcome::RolledBack {
                transaction_id: plan.transaction_id,
                reason: error.to_string(),
            });
        }
        return Err(TransactionError::Verification(error.to_string()));
    }

    transaction.transition(
        TransactionPhase::Verified,
        "DRV-TXN-0007",
        "post-change provider verification passed".into(),
    )?;
    transaction.transition(
        TransactionPhase::Committed,
        "DRV-TXN-0008",
        "driver transaction committed".into(),
    )?;
    let revision = backend.current_revision(&plan.device)?;
    Ok(ExecutionOutcome::Committed {
        transaction_id: plan.transaction_id,
        revision,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn device(revision: u64) -> DeviceContext {
        let mut value = DeviceContext::new(
            DeviceKey::parse("pci\\ven_1234&dev_5678").unwrap(),
            ["PCI\\VEN_1234&DEV_5678"],
            revision,
        ).unwrap();
        value.administrator = true;
        value.external_power = true;
        value
    }

    fn package() -> DriverPackage {
        DriverPackage {
            package_id: "vendor.device".into(),
            version: "2.4.1".into(),
            hardware_ids: ["PCI\\VEN_1234&DEV_5678".into()].into_iter().collect(),
            signature: PackageSignature::Verified,
            sha256: "a".repeat(64),
            source: "catalog://trusted/vendor.device".into(),
            size_bytes: 4096,
        }
    }

    fn old_binding() -> ExistingBinding {
        ExistingBinding {
            package_id: "vendor.device".into(),
            version: "2.3.0".into(),
            sha256: "b".repeat(64),
            captured: true,
            healthy: true,
        }
    }

    #[test]
    fn plan_is_dry_and_deterministic() {
        let first = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        let second = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        assert_eq!(first.idempotency_key, second.idempotency_key);
        assert!(first.reasons.iter().any(|reason| reason.contains("no platform")));
    }

    #[test]
    fn rejects_unknown_signature() {
        let mut candidate = package();
        candidate.signature = PackageSignature::Unknown;
        assert!(build_plan(&device(3), DriverOperation::Install,
            Some(candidate), None, &TransactionPolicy::default()).is_err());
    }

    #[test]
    fn rejects_hardware_mismatch() {
        let mut candidate = package();
        candidate.hardware_ids = ["USB\\VID_FFFF&PID_FFFF".into()].into_iter().collect();
        assert!(build_plan(&device(3), DriverOperation::Install,
            Some(candidate), None, &TransactionPolicy::default()).is_err());
    }

    #[test]
    fn update_requires_recovery_snapshot() {
        let mut previous = old_binding();
        previous.captured = false;
        assert!(build_plan(&device(3), DriverOperation::Update,
            Some(package()), Some(previous), &TransactionPolicy::default()).is_err());
    }

    #[test]
    fn stale_revision_is_rejected_before_capture() {
        let plan = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        let mut backend = FakeBackend::new(4);
        let result = execute(&mut backend, plan, ExecutionMode::Apply);
        assert!(matches!(result, Err(TransactionError::StaleRevision { .. })));
        assert_eq!(backend.mutations, 0);
    }

    #[test]
    fn invalid_phase_transition_is_rejected() {
        let plan = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        let mut tx = DriverTransaction::prepare(plan);
        assert!(tx.transition(TransactionPhase::Committed, "bad", "skip".into()).is_err());
    }

    #[test]
    fn revision_exhaustion_does_not_mutate_transaction() {
        let plan = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        let mut tx = DriverTransaction::prepare(plan);
        tx.phase_revision = u64::MAX;
        let previous_events = tx.events.clone();

        let result = tx.transition(
            TransactionPhase::Applied,
            "DRV-TXN-REVISION",
            "must not be recorded".into(),
        );

        assert!(matches!(result, Err(TransactionError::InvalidInput(_))));
        assert_eq!(tx.phase, TransactionPhase::Prepared);
        assert_eq!(tx.phase_revision, u64::MAX);
        assert_eq!(tx.events, previous_events);
    }

    struct FakeBackend {
        revision: u64,
        mutations: usize,
        fail_apply: bool,
        fail_verify: bool,
    }

    impl FakeBackend {
        fn new(revision: u64) -> Self {
            Self { revision, mutations: 0, fail_apply: false, fail_verify: false }
        }
    }

    impl DriverBackend for FakeBackend {
        type Snapshot = u64;
        type Staged = String;

        fn current_revision(&mut self, _device: &DeviceKey) -> Result<u64, TransactionError> {
            Ok(self.revision)
        }
        fn capture(&mut self, _plan: &DriverPlan) -> Result<Self::Snapshot, TransactionError> {
            Ok(self.revision)
        }
        fn stage(&mut self, _plan: &DriverPlan) -> Result<Self::Staged, TransactionError> {
            Ok("staged".into())
        }
        fn apply(&mut self, _plan: &DriverPlan, _staged: &Self::Staged)
            -> Result<(), TransactionError> {
            self.mutations += 1;
            if self.fail_apply {
                return Err(TransactionError::Provider("simulated apply failure".into()));
            }
            self.revision += 1;
            Ok(())
        }
        fn verify(&mut self, _plan: &DriverPlan) -> Result<(), TransactionError> {
            if self.fail_verify {
                return Err(TransactionError::Verification("simulated verification failure".into()));
            }
            Ok(())
        }
        fn restore(&mut self, _plan: &DriverPlan, snapshot: &Self::Snapshot)
            -> Result<(), TransactionError> {
            self.revision = *snapshot;
            self.mutations += 1;
            Ok(())
        }
    }

    #[test]
    fn dry_run_does_not_call_backend_mutators() {
        let plan = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        let mut backend = FakeBackend::new(3);
        let outcome = execute(&mut backend, plan, ExecutionMode::DryRun).unwrap();
        assert!(matches!(outcome, ExecutionOutcome::DryRun { .. }));
        assert_eq!(backend.mutations, 0);
    }

    #[test]
    fn apply_and_verify_commit() {
        let plan = build_plan(&device(3), DriverOperation::Install,
            Some(package()), None, &TransactionPolicy::default()).unwrap();
        let mut backend = FakeBackend::new(3);
        let outcome = execute(&mut backend, plan, ExecutionMode::Apply).unwrap();
        assert!(matches!(outcome, ExecutionOutcome::Committed { revision: 4, .. }));
    }

    #[test]
    fn failed_update_restores_previous_state() {
        let plan = build_plan(&device(3), DriverOperation::Update,
            Some(package()), Some(old_binding()), &TransactionPolicy::default()).unwrap();
        let mut backend = FakeBackend::new(3);
        backend.fail_verify = true;
        let outcome = execute(&mut backend, plan, ExecutionMode::Apply).unwrap();
        assert!(matches!(outcome, ExecutionOutcome::RolledBack { .. }));
        assert_eq!(backend.revision, 3);
    }
}
