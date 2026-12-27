//! Read-only evidence model for environmental sensors used by LCO.
//!
//! The module classifies evidence supplied by OS or instrument providers. It
//! never opens a device, writes registers, changes calibration, or actuates
//! environmental/cryogenic equipment.

use std::collections::BTreeSet;

/// Sensor family claimed by a platform or laboratory provider.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SensorDomain {
    Climate,
    Thermal,
    WaterQuality,
    PhaseTransition,
    MaterialIntegrity,
    VisibleLight,
    Infrared,
    EnvironmentalAcoustics,
    Power,
    StorageHealth,
    Unknown,
}

/// Calibration state reported by the provider.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CalibrationState {
    Valid,
    Due,
    Expired,
    Unknown,
    NotApplicable,
}

/// Source quality reported by the provider.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ObservationQuality {
    Valid,
    Qualified,
    Invalid,
    Stale,
    Unknown,
}

/// Access semantics of the adapter that supplied the sensor evidence.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AdapterAccess {
    /// This OPlague adapter exposes observation only.
    ReadOnly,
    /// A provider attempted to describe a write-capable adapter; not accepted by LCO.
    WriteCapable,
}

/// Sensor readiness for display and downstream research qualification.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SensorReadiness {
    Ready,
    Qualified,
    Indeterminate,
    Rejected,
}

/// Reasons why a sensor record is not fully ready.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SensorEvidenceReason {
    MissingIdentity,
    UnknownDomain,
    ReadOnlyAdapterRequired,
    ProviderNotOperational,
    CalibrationDue,
    CalibrationUnverified,
    QualityQualified,
    QualityUnacceptable,
    InvalidObservationTime,
    InvalidUnit,
    InvalidMeasurement,
    MeasurementOutsideDeclaredRange,
    DuplicateSensorId,
}

/// One normalized sensor evidence record.
#[derive(Debug, Clone, PartialEq)]
pub struct SensorEvidence {
    pub sensor_id: String,
    pub provider_id: String,
    pub domain: SensorDomain,
    pub metric: String,
    pub unit: String,
    pub observed_value: Option<f64>,
    pub declared_minimum: Option<f64>,
    pub declared_maximum: Option<f64>,
    pub observed_at_utc: String,
    pub calibration: CalibrationState,
    pub quality: ObservationQuality,
    pub provider_operational: bool,
    pub adapter_access: AdapterAccess,
}

/// Evaluation of one sensor evidence record.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SensorEvidenceResult {
    pub sensor_id: String,
    pub readiness: SensorReadiness,
    pub reasons: Vec<SensorEvidenceReason>,
    pub read_only_contract: bool,
    pub device_commands_issued: bool,
}

/// Aggregate LCO evidence coverage without treating unknown as healthy.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SensorCoverage {
    pub sensors_total: usize,
    pub ready: usize,
    pub qualified: usize,
    pub indeterminate: usize,
    pub rejected: usize,
    pub coverage_complete: bool,
    pub actuation_performed: bool,
}

/// Narrow RFC 3339 UTC timestamp profile: YYYY-MM-DDTHH:MM:SS[.fraction]Z.
fn valid_utc_timestamp(value: &str) -> bool {
    let Some(clock) = value.strip_suffix('Z') else {
        return false;
    };
    let Some((date, time)) = clock.split_once('T') else {
        return false;
    };
    if date.len() != 10 || time.len() < 8 {
        return false;
    }
    let date_ok = date.bytes().enumerate().all(|(i, c)| {
        if i == 4 || i == 7 {
            c == b'-'
        } else {
            c.is_ascii_digit()
        }
    });
    let time_base = time.split('.').next().unwrap_or("");
    let time_ok = time_base.len() == 8
        && time_base.bytes().enumerate().all(|(i, c)| {
            if i == 2 || i == 5 {
                c == b':'
            } else {
                c.is_ascii_digit()
            }
        });
    let fraction_ok = match time.split_once('.') {
        Some((_, fraction)) => !fraction.is_empty() && fraction.bytes().all(|c| c.is_ascii_digit()),
        None => true,
    };
    date_ok && time_ok && fraction_ok
}

/// Validate and classify a single provider observation.
pub fn evaluate_sensor(evidence: &SensorEvidence) -> SensorEvidenceResult {
    let mut reasons = Vec::new();
    if evidence.sensor_id.trim().is_empty()
        || evidence.sensor_id.len() > 96
        || evidence.provider_id.trim().is_empty()
        || evidence.provider_id.len() > 96
        || evidence.metric.trim().is_empty()
        || evidence.metric.len() > 128
    {
        reasons.push(SensorEvidenceReason::MissingIdentity);
    }
    if evidence.domain == SensorDomain::Unknown {
        reasons.push(SensorEvidenceReason::UnknownDomain);
    }
    if evidence.adapter_access != AdapterAccess::ReadOnly {
        reasons.push(SensorEvidenceReason::ReadOnlyAdapterRequired);
    }
    if !evidence.provider_operational {
        reasons.push(SensorEvidenceReason::ProviderNotOperational);
    }
    if !valid_utc_timestamp(&evidence.observed_at_utc) {
        reasons.push(SensorEvidenceReason::InvalidObservationTime);
    }
    if evidence.unit.trim().is_empty() || evidence.unit.len() > 64 {
        reasons.push(SensorEvidenceReason::InvalidUnit);
    }
    match evidence.calibration {
        CalibrationState::Due => reasons.push(SensorEvidenceReason::CalibrationDue),
        CalibrationState::Expired | CalibrationState::Unknown => {
            reasons.push(SensorEvidenceReason::CalibrationUnverified)
        }
        CalibrationState::Valid | CalibrationState::NotApplicable => {}
    }
    match evidence.quality {
        ObservationQuality::Qualified => reasons.push(SensorEvidenceReason::QualityQualified),
        ObservationQuality::Invalid | ObservationQuality::Stale | ObservationQuality::Unknown => {
            reasons.push(SensorEvidenceReason::QualityUnacceptable)
        }
        ObservationQuality::Valid => {}
    }

    match evidence.observed_value {
        Some(value) if value.is_finite() => {
            if let (Some(minimum), Some(maximum)) =
                (evidence.declared_minimum, evidence.declared_maximum)
            {
                if !minimum.is_finite() || !maximum.is_finite() || minimum > maximum {
                    reasons.push(SensorEvidenceReason::InvalidMeasurement);
                } else if value < minimum || value > maximum {
                    reasons.push(SensorEvidenceReason::MeasurementOutsideDeclaredRange);
                }
            } else if evidence.declared_minimum.is_some() || evidence.declared_maximum.is_some() {
                reasons.push(SensorEvidenceReason::InvalidMeasurement);
            }
        }
        None => {}
        Some(_) => reasons.push(SensorEvidenceReason::InvalidMeasurement),
    }

    let readiness = if reasons.contains(&SensorEvidenceReason::ReadOnlyAdapterRequired)
        || reasons.contains(&SensorEvidenceReason::MissingIdentity)
        || reasons.contains(&SensorEvidenceReason::UnknownDomain)
    {
        SensorReadiness::Rejected
    } else if reasons.is_empty() {
        SensorReadiness::Ready
    } else if reasons.iter().all(|reason| {
        *reason == SensorEvidenceReason::CalibrationDue
            || *reason == SensorEvidenceReason::QualityQualified
            || *reason == SensorEvidenceReason::MeasurementOutsideDeclaredRange
    }) {
        SensorReadiness::Qualified
    } else {
        SensorReadiness::Indeterminate
    };

    SensorEvidenceResult {
        sensor_id: evidence.sensor_id.clone(),
        readiness,
        reasons,
        read_only_contract: true,
        device_commands_issued: false,
    }
}

/// Evaluate a bounded set and report sensor/domain coverage.
pub fn evaluate_sensor_batch(
    evidence: &[SensorEvidence],
    coverage_complete: bool,
) -> (Vec<SensorEvidenceResult>, SensorCoverage) {
    let mut results: Vec<_> = evidence.iter().map(evaluate_sensor).collect();
    let mut ids = BTreeSet::new();
    for result in &mut results {
        if !ids.insert(result.sensor_id.clone()) {
            result.readiness = SensorReadiness::Indeterminate;
            result.reasons.push(SensorEvidenceReason::DuplicateSensorId);
        }
    }
    let mut coverage = SensorCoverage {
        sensors_total: results.len(),
        ready: 0,
        qualified: 0,
        indeterminate: 0,
        rejected: 0,
        coverage_complete,
        actuation_performed: false,
    };
    for result in &results {
        match result.readiness {
            SensorReadiness::Ready => coverage.ready += 1,
            SensorReadiness::Qualified => coverage.qualified += 1,
            SensorReadiness::Indeterminate => coverage.indeterminate += 1,
            SensorReadiness::Rejected => coverage.rejected += 1,
        }
    }
    (results, coverage)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn sample() -> SensorEvidence {
        SensorEvidence {
            sensor_id: "thermal-01".into(),
            provider_id: "oplague-provider-1".into(),
            domain: SensorDomain::Thermal,
            metric: "temperature".into(),
            unit: "degC".into(),
            observed_value: Some(-18.5),
            declared_minimum: Some(-80.0),
            declared_maximum: Some(120.0),
            observed_at_utc: "2026-12-05T12:00:00Z".into(),
            calibration: CalibrationState::Valid,
            quality: ObservationQuality::Valid,
            provider_operational: true,
            adapter_access: AdapterAccess::ReadOnly,
        }
    }

    #[test]
    fn calibrated_sensor_is_ready_but_never_issues_a_command() {
        let result = evaluate_sensor(&sample());
        assert_eq!(result.readiness, SensorReadiness::Ready);
        assert!(result.read_only_contract);
        assert!(!result.device_commands_issued);
    }

    #[test]
    fn due_calibration_is_qualified_not_validated_as_ready() {
        let mut record = sample();
        record.calibration = CalibrationState::Due;
        let result = evaluate_sensor(&record);
        assert_eq!(result.readiness, SensorReadiness::Qualified);
        assert!(
            result
                .reasons
                .contains(&SensorEvidenceReason::CalibrationDue)
        );
    }

    #[test]
    fn expired_calibration_and_stale_data_are_indeterminate() {
        let mut record = sample();
        record.calibration = CalibrationState::Expired;
        record.quality = ObservationQuality::Stale;
        assert_eq!(
            evaluate_sensor(&record).readiness,
            SensorReadiness::Indeterminate
        );
    }

    #[test]
    fn write_capable_adapter_is_rejected() {
        let mut record = sample();
        record.adapter_access = AdapterAccess::WriteCapable;
        let result = evaluate_sensor(&record);
        assert_eq!(result.readiness, SensorReadiness::Rejected);
        assert!(
            result
                .reasons
                .contains(&SensorEvidenceReason::ReadOnlyAdapterRequired)
        );
    }

    #[test]
    fn duplicate_sensor_ids_reduce_coverage_confidence() {
        let records = vec![sample(), sample()];
        let (results, coverage) = evaluate_sensor_batch(&records, true);
        assert_eq!(results[1].readiness, SensorReadiness::Indeterminate);
        assert_eq!(coverage.ready, 1);
        assert_eq!(coverage.indeterminate, 1);
        assert!(!coverage.actuation_performed);
    }

    #[test]
    fn invalid_range_and_unknown_domain_are_not_passed() {
        let mut record = sample();
        record.declared_minimum = Some(5.0);
        record.declared_maximum = Some(-5.0);
        assert_eq!(
            evaluate_sensor(&record).readiness,
            SensorReadiness::Indeterminate
        );
        record.domain = SensorDomain::Unknown;
        assert_eq!(
            evaluate_sensor(&record).readiness,
            SensorReadiness::Rejected
        );
    }
}
