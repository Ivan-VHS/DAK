//! Read-only evidence types for LCO facility inventory.
//!
//! This module deliberately models declared equipment capabilities only.
//! Measurement time-series, calibration results and device actuation belong
//! to other systems and are not represented here.

/// Only permitted source mode for an OPlague facility-evidence record.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EvidenceSourceMode {
    /// Provider read data without modifying the source device.
    ReadOnly,
}

/// Normalized facility asset category.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FacilityAssetCategory {
    /// Environmental or laboratory sensor.
    Sensor,
    /// Primary or redundant power supply.
    PowerSupply,
    /// Uninterruptible power supply.
    Ups,
    /// Cooling or thermal-management equipment.
    Cooling,
    /// Network equipment.
    Network,
    /// Storage device or enclosure.
    Storage,
    /// Read-only monitoring controller.
    Controller,
    /// Inspection robot, represented as inventory only.
    Robot,
    /// Asset category not covered by this version.
    Other,
}

/// Provider-reported asset condition; unknown is never treated as healthy.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FacilityAssetStatus {
    /// Provider reported a healthy/available state.
    Ok,
    /// Provider reported a warning state.
    Warning,
    /// Provider reported a fault state.
    Fault,
    /// Provider did not observe the asset.
    Offline,
    /// Provider could not establish asset state.
    Unknown,
}

/// A declared measurement capability range, not a calibration certificate.
#[derive(Debug, Clone, PartialEq)]
pub struct DeclaredQuantityRange {
    /// Stable quantity identifier, e.g. thermodynamic.temperature.
    pub quantity_id: String,
    /// UCUM unit string.
    pub unit_ucum: String,
    /// Optional provider-declared minimum.
    pub minimum: Option<f64>,
    /// Optional provider-declared maximum.
    pub maximum: Option<f64>,
    /// Reference to the source evidence supporting this declaration.
    pub evidence_ref: String,
}

/// A single inventory asset and its declared, read-only capabilities.
#[derive(Debug, Clone, PartialEq)]
pub struct FacilityAssetEvidence {
    /// Stable, preferably pseudonymous asset identifier.
    pub asset_id: String,
    /// Asset category.
    pub category: FacilityAssetCategory,
    /// Provider-reported state.
    pub status: FacilityAssetStatus,
    /// Manufacturer, when reported.
    pub manufacturer: Option<String>,
    /// Model, when reported.
    pub model: Option<String>,
    /// Firmware or package revision, when reported.
    pub firmware_revision: Option<String>,
    /// Last observation timestamp in Unix seconds.
    pub last_observed_unix_secs: Option<u64>,
    /// Measurement modalities declared by this asset.
    pub measurement_modalities: Vec<String>,
    /// Declared quantity ranges, each tied to evidence.
    pub reported_ranges: Vec<DeclaredQuantityRange>,
    /// References to source/capability evidence.
    pub capability_evidence_refs: Vec<String>,
}

/// Immutable inventory snapshot for a facility.
#[derive(Debug, Clone, PartialEq)]
pub struct FacilityEvidenceSnapshot {
    /// Snapshot schema version.
    pub schema_version: u32,
    /// UTC capture timestamp in Unix seconds.
    pub captured_at_unix_secs: u64,
    /// Facility identifier, preferably non-identifying.
    pub facility_id: String,
    /// Inventory provider identity.
    pub source_provider: String,
    /// Source mode. This version only accepts read-only.
    pub source_mode: EvidenceSourceMode,
    /// Inventory entries.
    pub assets: Vec<FacilityAssetEvidence>,
    /// SHA-256 digest of the canonical serialized snapshot.
    pub snapshot_sha256: String,
}

/// Validation failure for a facility evidence snapshot.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum FacilityEvidenceError {
    /// Schema or record identity is invalid.
    InvalidIdentity,
    /// More than one record uses the same asset identifier.
    DuplicateAssetId,
    /// A required field or capability declaration is empty.
    MissingEvidence,
    /// A range is non-finite or inverted.
    InvalidQuantityRange,
    /// Snapshot exceeds configured resource limits.
    ResourceLimit,
    /// Digest is malformed.
    InvalidDigest,
}

impl FacilityEvidenceSnapshot {
    /// Validate the bounded, read-only facility evidence record.
    ///
    /// This function does not inspect hardware, open devices, read telemetry,
    /// install drivers, or mutate any source.
    pub fn validate(&self) -> Result<(), FacilityEvidenceError> {
        if self.schema_version != 1
            || self.captured_at_unix_secs == 0
            || self.facility_id.trim().is_empty()
            || self.source_provider.trim().is_empty()
            || self.source_mode != EvidenceSourceMode::ReadOnly
        {
            return Err(FacilityEvidenceError::InvalidIdentity);
        }

        if self.assets.is_empty() || self.assets.len() > 10_000 {
            return Err(FacilityEvidenceError::ResourceLimit);
        }

        if self.snapshot_sha256.len() != 64
            || !self
                .snapshot_sha256
                .bytes()
                .all(|byte| byte.is_ascii_digit() || (b'a'..=b'f').contains(&byte))
        {
            return Err(FacilityEvidenceError::InvalidDigest);
        }

        for (index, asset) in self.assets.iter().enumerate() {
            if asset.asset_id.trim().is_empty() {
                return Err(FacilityEvidenceError::MissingEvidence);
            }
            if self.assets[..index]
                .iter()
                .any(|previous| previous.asset_id == asset.asset_id)
            {
                return Err(FacilityEvidenceError::DuplicateAssetId);
            }
            if asset.reported_ranges.len() > 64
                || asset.measurement_modalities.len() > 64
                || asset.capability_evidence_refs.len() > 64
            {
                return Err(FacilityEvidenceError::ResourceLimit);
            }

            for range in &asset.reported_ranges {
                if range.quantity_id.trim().is_empty()
                    || range.unit_ucum.trim().is_empty()
                    || range.evidence_ref.trim().is_empty()
                {
                    return Err(FacilityEvidenceError::MissingEvidence);
                }
                if range.minimum.is_some_and(|value| !value.is_finite())
                    || range.maximum.is_some_and(|value| !value.is_finite())
                    || matches!((range.minimum, range.maximum), (Some(min), Some(max)) if min > max)
                {
                    return Err(FacilityEvidenceError::InvalidQuantityRange);
                }
            }
        }

        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn valid_snapshot() -> FacilityEvidenceSnapshot {
        FacilityEvidenceSnapshot {
            schema_version: 1,
            captured_at_unix_secs: 1_800_000_000,
            facility_id: "facility-test".to_owned(),
            source_provider: "provider.fixture.v1".to_owned(),
            source_mode: EvidenceSourceMode::ReadOnly,
            assets: vec![FacilityAssetEvidence {
                asset_id: "sensor-01".to_owned(),
                category: FacilityAssetCategory::Sensor,
                status: FacilityAssetStatus::Unknown,
                manufacturer: None,
                model: None,
                firmware_revision: None,
                last_observed_unix_secs: Some(1_800_000_000),
                measurement_modalities: vec!["temperature".to_owned()],
                reported_ranges: vec![DeclaredQuantityRange {
                    quantity_id: "thermodynamic.temperature".to_owned(),
                    unit_ucum: "Cel".to_owned(),
                    minimum: Some(-40.0),
                    maximum: Some(85.0),
                    evidence_ref: "provider-report-01".to_owned(),
                }],
                capability_evidence_refs: vec!["provider-report-01".to_owned()],
            }],
            snapshot_sha256: "a".repeat(64),
        }
    }

    #[test]
    fn accepts_read_only_inventory_even_when_asset_state_is_unknown() {
        assert_eq!(valid_snapshot().validate(), Ok(()));
    }

    #[test]
    fn rejects_duplicate_asset_ids() {
        let mut snapshot = valid_snapshot();
        snapshot.assets.push(snapshot.assets[0].clone());
        assert_eq!(
            snapshot.validate(),
            Err(FacilityEvidenceError::DuplicateAssetId)
        );
    }

    #[test]
    fn rejects_inverted_reported_ranges() {
        let mut snapshot = valid_snapshot();
        snapshot.assets[0].reported_ranges[0].minimum = Some(90.0);
        assert_eq!(
            snapshot.validate(),
            Err(FacilityEvidenceError::InvalidQuantityRange)
        );
    }

    #[test]
    fn rejects_malformed_snapshot_digest() {
        let mut snapshot = valid_snapshot();
        snapshot.snapshot_sha256 = "not-a-digest".to_owned();
        assert_eq!(
            snapshot.validate(),
            Err(FacilityEvidenceError::InvalidDigest)
        );
    }

    #[test]
    fn enforces_read_only_source_mode_by_type() {
        // The enum intentionally has no writable variant. The snapshot model
        // cannot represent an actuation request or a write-capable provider.
        assert_eq!(valid_snapshot().source_mode, EvidenceSourceMode::ReadOnly);
    }
}
