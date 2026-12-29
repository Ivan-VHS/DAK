//! Read-only evidence gate for a proposed driver installation.
//!
//! This module assesses evidence only. It cannot stage or install a driver,
//! change device state, or grant privilege.

use crate::{DeviceStatus, SignatureState};

/// Outcome of evaluating the evidence for a proposed driver change.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum InstallAssessmentStatus {
    /// Evidence proves that the proposal must not proceed.
    Blocked,
    /// One or more required facts are unavailable.
    Incomplete,
    /// Evidence is complete; a separate explicit approval is still required.
    ReadyForExplicitApproval,
}

/// Inputs captured by read-only platform and package inspection adapters.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InstallAssessmentInput<'a> {
    /// SHA-256 of the exact package bytes, if available.
    pub package_sha256: Option<&'a str>,
    /// Signature state returned by a trusted platform verifier.
    pub signature: SignatureState,
    /// Whether one exact hardware ID matched the target device.
    pub exact_hardware_match: Option<bool>,
    /// Current OS-reported device state.
    pub device_status: DeviceStatus,
    /// Whether a recoverable pre-change state was recorded.
    pub recovery_point_available: bool,
}

/// A stable, explainable result. The can_apply field is always false in this crate.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct InstallAssessment {
    /// High-level evidence outcome.
    pub status: InstallAssessmentStatus,
    /// Stable machine-readable reason codes.
    pub reason_codes: Vec<&'static str>,
    /// This evidence module never performs the privileged operation.
    pub can_apply: bool,
}

fn valid_sha256(value: &str) -> bool {
    value.len() == 64
        && value
            .bytes()
            .all(|byte| byte.is_ascii_digit() || (b'a'..=b'f').contains(&byte))
}

/// Assess package, device, signature and recovery evidence without side effects.
pub fn assess_driver_install(input: InstallAssessmentInput<'_>) -> InstallAssessment {
    let mut blocked = Vec::new();
    let mut incomplete = Vec::new();

    match input.package_sha256 {
        Some(value) if valid_sha256(value) => {}
        Some(_) => blocked.push("package_digest_invalid"),
        None => incomplete.push("package_digest_missing"),
    }

    match input.signature {
        SignatureState::Verified => {}
        SignatureState::Invalid => blocked.push("package_signature_invalid"),
        SignatureState::Unknown => incomplete.push("package_signature_unknown"),
    }

    match input.exact_hardware_match {
        Some(true) => {}
        Some(false) => blocked.push("exact_hardware_match_failed"),
        None => incomplete.push("exact_hardware_match_unknown"),
    }

    match input.device_status {
        DeviceStatus::Present => {}
        DeviceStatus::Problem => blocked.push("device_reports_problem"),
        DeviceStatus::Unknown => incomplete.push("device_status_unknown"),
    }

    if !input.recovery_point_available {
        blocked.push("recovery_point_missing");
    }

    let (status, reason_codes) = if !blocked.is_empty() {
        (InstallAssessmentStatus::Blocked, blocked)
    } else if !incomplete.is_empty() {
        (InstallAssessmentStatus::Incomplete, incomplete)
    } else {
        (
            InstallAssessmentStatus::ReadyForExplicitApproval,
            vec!["explicit_user_approval_still_required"],
        )
    };

    InstallAssessment {
        status,
        reason_codes,
        can_apply: false,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const VALID_DIGEST: &str = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";

    fn valid_input() -> InstallAssessmentInput<'static> {
        InstallAssessmentInput {
            package_sha256: Some(VALID_DIGEST),
            signature: SignatureState::Verified,
            exact_hardware_match: Some(true),
            device_status: DeviceStatus::Present,
            recovery_point_available: true,
        }
    }

    #[test]
    fn complete_evidence_requires_a_separate_confirmation() {
        let result = assess_driver_install(valid_input());
        assert_eq!(result.status, InstallAssessmentStatus::ReadyForExplicitApproval);
        assert!(!result.can_apply);
    }

    #[test]
    fn unknown_signature_fails_closed_as_incomplete() {
        let mut input = valid_input();
        input.signature = SignatureState::Unknown;
        let result = assess_driver_install(input);
        assert_eq!(result.status, InstallAssessmentStatus::Incomplete);
        assert!(result.reason_codes.contains(&"package_signature_unknown"));
    }

    #[test]
    fn mismatched_hardware_id_blocks_the_proposal() {
        let mut input = valid_input();
        input.exact_hardware_match = Some(false);
        let result = assess_driver_install(input);
        assert_eq!(result.status, InstallAssessmentStatus::Blocked);
    }

    #[test]
    fn missing_recovery_point_blocks_the_proposal() {
        let mut input = valid_input();
        input.recovery_point_available = false;
        let result = assess_driver_install(input);
        assert_eq!(result.status, InstallAssessmentStatus::Blocked);
        assert!(result.reason_codes.contains(&"recovery_point_missing"));
    }
}
