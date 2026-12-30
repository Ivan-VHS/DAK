//! Fail-closed execution authorization for OPlague operations.
//!
//! The core decides which attestations are required. Platform adapters must
//! obtain those attestations from their trusted OS/service boundary before
//! calling `OperationKind::authorize`; these booleans are evidence inputs,
//! not a substitute for platform verification.

/// Types of operations exposed by the OPlague orchestration service.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OperationKind {
    /// Read-only hardware inventory.
    Inventory,
    /// Read-only package inspection.
    AnalyzePackage,
    /// Install a driver package.
    InstallDriver,
    /// Remove a driver package.
    RemoveDriver,
    /// Restore a previously captured driver/configuration snapshot.
    RestoreSnapshot,
    /// Write an explicitly allowed device configuration.
    WriteDeviceConfiguration,
}

/// Required safety gates for a domain operation.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct OperationPolicy {
    /// Whether the operation requires an elevated system service.
    pub requires_elevation: bool,
    /// Whether a verified recovery point must exist before execution.
    pub requires_snapshot: bool,
    /// Whether the user must confirm the exact change set.
    pub requires_confirmation: bool,
    /// Whether this operation may change OS or device state.
    pub mutates_system: bool,
}

impl OperationKind {
    /// Return the conservative default policy for this operation.
    pub const fn policy(self) -> OperationPolicy {
        match self {
            Self::Inventory | Self::AnalyzePackage => OperationPolicy {
                requires_elevation: false,
                requires_snapshot: false,
                requires_confirmation: false,
                mutates_system: false,
            },
            Self::InstallDriver
            | Self::RemoveDriver
            | Self::RestoreSnapshot
            | Self::WriteDeviceConfiguration => OperationPolicy {
                requires_elevation: true,
                requires_snapshot: true,
                requires_confirmation: true,
                mutates_system: true,
            },
        }
    }

    /// Create an authorization result only when every required gate is present.
    pub fn authorize(self, evidence: AuthorizationEvidence) -> Result<OperationAuthorization, AuthorizationError> {
        let policy = self.policy();
        if policy.requires_elevation && !evidence.elevated_service {
            return Err(AuthorizationError::ElevationRequired);
        }
        if policy.requires_snapshot && !evidence.verified_snapshot {
            return Err(AuthorizationError::VerifiedSnapshotRequired);
        }
        if policy.requires_confirmation && !evidence.explicit_user_confirmation {
            return Err(AuthorizationError::ExplicitConfirmationRequired);
        }
        Ok(OperationAuthorization { operation: self })
    }
}

/// Attestations supplied by the trusted platform/application boundary.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub struct AuthorizationEvidence {
    /// The operation is running through an elevated, trusted service.
    pub elevated_service: bool,
    /// A verified recovery point covers the exact current change set.
    pub verified_snapshot: bool,
    /// The user confirmed the exact operation and change set.
    pub explicit_user_confirmation: bool,
}

/// Fail-closed reasons for rejecting an operation.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AuthorizationError {
    /// An elevated trusted service is required.
    ElevationRequired,
    /// A verified recovery snapshot is required.
    VerifiedSnapshotRequired,
    /// Explicit confirmation of the exact change set is required.
    ExplicitConfirmationRequired,
}

/// Proof that the domain authorization contract accepted an operation.
///
/// Construction is private; callers obtain this value only through
/// `OperationKind::authorize`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct OperationAuthorization {
    operation: OperationKind,
}

impl OperationAuthorization {
    /// Return the operation that was authorized.
    pub const fn operation(self) -> OperationKind {
        self.operation
    }

    /// Whether the authorized operation can change device or OS state.
    pub const fn mutates_system(self) -> bool {
        self.operation.policy().mutates_system
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const MUTATING: [OperationKind; 4] = [
        OperationKind::InstallDriver,
        OperationKind::RemoveDriver,
        OperationKind::RestoreSnapshot,
        OperationKind::WriteDeviceConfiguration,
    ];

    #[test]
    fn read_only_operations_are_authorized_without_mutation_attestations() {
        for operation in [OperationKind::Inventory, OperationKind::AnalyzePackage] {
            let proof = operation.authorize(AuthorizationEvidence::default()).unwrap();
            assert_eq!(proof.operation(), operation);
            assert!(!proof.mutates_system());
        }
    }

    #[test]
    fn mutations_fail_closed_at_each_missing_gate() {
        for operation in MUTATING {
            assert_eq!(
                operation.authorize(AuthorizationEvidence::default()),
                Err(AuthorizationError::ElevationRequired)
            );
            assert_eq!(
                operation.authorize(AuthorizationEvidence { elevated_service: true, ..Default::default() }),
                Err(AuthorizationError::VerifiedSnapshotRequired)
            );
            assert_eq!(
                operation.authorize(AuthorizationEvidence { elevated_service: true, verified_snapshot: true, ..Default::default() }),
                Err(AuthorizationError::ExplicitConfirmationRequired)
            );
        }
    }

    #[test]
    fn mutation_authorization_is_issued_only_after_all_gates() {
        for operation in MUTATING {
            let proof = operation.authorize(AuthorizationEvidence {
                elevated_service: true,
                verified_snapshot: true,
                explicit_user_confirmation: true,
            }).unwrap();
            assert_eq!(proof.operation(), operation);
            assert!(proof.mutates_system());
        }
    }
}
