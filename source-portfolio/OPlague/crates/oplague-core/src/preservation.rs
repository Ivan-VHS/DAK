//! Read-only storage replica evidence and bounded fixity comparison.
//!
//! This module compares measurements supplied by trusted local providers. It
//! does not mount, repair, delete, encrypt, or otherwise mutate storage.
use std::collections::{BTreeMap, BTreeSet};

/// Digest and size observed for one stored object.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ReplicaObservation {
    /// Opaque replica identifier.
    pub replica_id: String,
    /// Independently administered failure domain.
    pub failure_domain: String,
    /// Observed object digest as lowercase SHA-256 hex.
    pub sha256: Option<String>,
    /// Observed byte size.
    pub byte_size: Option<u64>,
    /// RFC 3339 observation timestamp.
    pub observed_at_utc: Option<String>,
    /// Provider says this observation is complete.
    pub complete: bool,
}

/// Fixity comparison outcome. Unknown evidence is never treated as success.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FixityStatus {
    /// Digest and byte size match the registered source manifest.
    Verified,
    /// At least one observed digest or size differs.
    Mismatch,
    /// A replica is absent, incomplete, or lacks required evidence.
    Indeterminate,
}

/// Result of comparing one replica with the canonical manifest values.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct FixityResult {
    /// Replica identifier.
    pub replica_id: String,
    /// Comparison state.
    pub status: FixityStatus,
    /// Short explanation suitable for a diagnostic report.
    pub reason: &'static str,
}

fn valid_sha256(value: &str) -> bool {
    value.len() == 64
        && value
            .bytes()
            .all(|c| c.is_ascii_hexdigit() && !c.is_ascii_uppercase())
}

fn valid_token(value: &str) -> bool {
    !value.is_empty()
        && value.len() <= 96
        && value
            .bytes()
            .all(|c| c.is_ascii_alphanumeric() || b"._-".contains(&c))
}

fn decimal_value(bytes: &[u8]) -> Option<u32> {
    if bytes.is_empty() || !bytes.iter().all(u8::is_ascii_digit) {
        return None;
    }
    Some(bytes.iter().fold(0u32, |value, digit| {
        value * 10 + u32::from(*digit - b'0')
    }))
}

fn valid_timestamp(value: &str) -> bool {
    // Deliberately narrow RFC3339 profile: UTC "Z", seconds, optional fractions.
    let Some((date, time)) = value.split_once('T') else {
        return false;
    };
    let date = date.as_bytes();
    if date.len() != 10 || date[4] != b'-' || date[7] != b'-' {
        return false;
    }

    let (year, month, day) = match (
        decimal_value(&date[..4]),
        decimal_value(&date[5..7]),
        decimal_value(&date[8..10]),
    ) {
        (Some(year), Some(month), Some(day)) if year > 0 => (year, month, day),
        _ => return false,
    };

    let leap_year = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    let days_in_month = match month {
        1 | 3 | 5 | 7 | 8 | 10 | 12 => 31,
        4 | 6 | 9 | 11 => 30,
        2 if leap_year => 29,
        2 => 28,
        _ => return false,
    };
    if day == 0 || day > days_in_month {
        return false;
    }

    let Some(time) = time.strip_suffix('Z') else {
        return false;
    };
    let clock = match time.split_once('.') {
        Some((clock, fraction))
            if !fraction.is_empty() && fraction.bytes().all(|c| c.is_ascii_digit()) => clock,
        Some(_) => return false,
        None => time,
    };
    let clock = clock.as_bytes();
    if clock.len() != 8 || clock[2] != b':' || clock[5] != b':' {
        return false;
    }
    let (hour, minute, second) = match (
        decimal_value(&clock[..2]),
        decimal_value(&clock[3..5]),
        decimal_value(&clock[6..8]),
    ) {
        (Some(hour), Some(minute), Some(second)) => (hour, minute, second),
        _ => return false,
    };

    hour <= 23 && minute <= 59 && second <= 59
}

/// Compare observed copies with canonical digest/size without changing storage.
pub fn compare_fixity(
    expected_sha256: &str,
    expected_byte_size: u64,
    observation: &ReplicaObservation,
) -> FixityResult {
    let result = |status, reason| FixityResult {
        replica_id: observation.replica_id.clone(),
        status,
        reason,
    };
    if !valid_sha256(expected_sha256)
        || !valid_token(&observation.replica_id)
        || !valid_token(&observation.failure_domain)
    {
        return result(
            FixityStatus::Indeterminate,
            "invalid_manifest_or_replica_identity",
        );
    }
    if !observation.complete {
        return result(
            FixityStatus::Indeterminate,
            "provider_observation_incomplete",
        );
    }
    let (Some(actual_sha), Some(actual_size), Some(timestamp)) = (
        &observation.sha256,
        observation.byte_size,
        &observation.observed_at_utc,
    ) else {
        return result(
            FixityStatus::Indeterminate,
            "digest_size_or_timestamp_missing",
        );
    };
    if !valid_sha256(actual_sha) || !valid_timestamp(timestamp) {
        return result(FixityStatus::Indeterminate, "malformed_provider_evidence");
    }
    if actual_sha != expected_sha256 || actual_size != expected_byte_size {
        return result(FixityStatus::Mismatch, "digest_or_byte_size_mismatch");
    }
    result(FixityStatus::Verified, "digest_and_byte_size_match")
}

/// Count independent failure domains represented by verified replicas.
pub fn independent_verified_domains(
    results: &[FixityResult],
    observations: &[ReplicaObservation],
) -> usize {
    let verified: BTreeSet<&str> = results
        .iter()
        .filter(|r| r.status == FixityStatus::Verified)
        .map(|r| r.replica_id.as_str())
        .collect();
    let mut domains_by_replica: BTreeMap<&str, BTreeSet<&str>> = BTreeMap::new();
    for observation in observations {
        domains_by_replica
            .entry(observation.replica_id.as_str())
            .or_default()
            .insert(observation.failure_domain.as_str());
    }

    // Conflicting duplicate IDs are ambiguous evidence, not independent replicas.
    let mut independent_domains = BTreeSet::new();
    for (replica_id, domains) in &domains_by_replica {
        if verified.contains(replica_id) && domains.len() == 1 {
            independent_domains.extend(domains.iter().copied());
        }
    }
    independent_domains.len()
}

#[cfg(test)]
mod tests {
    use super::*;

    fn observation(id: &str, domain: &str, digest: &str, size: u64) -> ReplicaObservation {
        ReplicaObservation {
            replica_id: id.into(),
            failure_domain: domain.into(),
            sha256: Some(digest.into()),
            byte_size: Some(size),
            observed_at_utc: Some("2026-12-05T12:00:00Z".into()),
            complete: true,
        }
    }

    #[test]
    fn exact_digest_and_size_are_verified() {
        let digest = "a".repeat(64);
        let result = compare_fixity(
            &digest,
            42,
            &observation("replica-a", "zone-a", &digest, 42),
        );
        assert_eq!(result.status, FixityStatus::Verified);
    }

    #[test]
    fn size_or_digest_difference_is_a_mismatch() {
        let digest = "a".repeat(64);
        assert_eq!(
            compare_fixity(
                &digest,
                42,
                &observation("replica-a", "zone-a", &"b".repeat(64), 42)
            )
            .status,
            FixityStatus::Mismatch
        );
        assert_eq!(
            compare_fixity(
                &digest,
                42,
                &observation("replica-b", "zone-b", &digest, 41)
            )
            .status,
            FixityStatus::Mismatch
        );
    }

    #[test]
    fn missing_or_malformed_observation_is_indeterminate() {
        let digest = "a".repeat(64);
        let mut item = observation("replica-a", "zone-a", &digest, 42);
        item.complete = false;
        assert_eq!(
            compare_fixity(&digest, 42, &item).status,
            FixityStatus::Indeterminate
        );
        item.complete = true;
        item.observed_at_utc = Some("tomorrow".into());
        assert_eq!(
            compare_fixity(&digest, 42, &item).status,
            FixityStatus::Indeterminate
        );
    }

    #[test]
    fn utc_timestamp_requires_a_real_calendar_date_and_clock() {
        assert!(valid_timestamp("2024-02-29T23:59:59Z"));
        assert!(valid_timestamp("2024-02-29T23:59:59.1Z"));
        assert!(valid_timestamp("2024-02-29T23:59:59.123456789Z"));
        assert!(valid_timestamp("2000-02-29T00:00:00Z"));

        for invalid in [
            "2023-02-29T12:00:00Z",
            "1900-02-29T12:00:00Z",
            "2024-04-31T12:00:00Z",
            "2024-00-10T12:00:00Z",
            "2024-13-10T12:00:00Z",
            "2024-01-00T12:00:00Z",
            "2024-01-01T24:00:00Z",
            "2024-01-01T23:60:00Z",
            "2024-01-01T23:59:60Z",
            "2024-01-01T12:00:00+00:00",
            "2024-01-01T12:00:00.Z",
            "2024-01-01T12:00:00.1234567890Z",
            "0000-01-01T00:00:00Z",
        ] {
            assert!(!valid_timestamp(invalid), "accepted invalid timestamp: {invalid}");
        }
    }

    #[test]
    fn impossible_provider_timestamp_never_verifies_fixity() {
        let digest = "a".repeat(64);
        let mut item = observation("replica-a", "zone-a", &digest, 42);
        item.observed_at_utc = Some("2026-99-99T99:99:99Z".into());
        assert_eq!(
            compare_fixity(&digest, 42, &item).status,
            FixityStatus::Indeterminate
        );
    }

    #[test]
    fn only_distinct_failure_domains_count_as_independent() {
        let digest = "a".repeat(64);
        let observations = vec![
            observation("replica-a", "zone-a", &digest, 42),
            observation("replica-b", "zone-a", &digest, 42),
            observation("replica-c", "zone-b", &digest, 42),
        ];
        let results: Vec<_> = observations
            .iter()
            .map(|o| compare_fixity(&digest, 42, o))
            .collect();
        assert_eq!(independent_verified_domains(&results, &observations), 2);
    }
    #[test]
    fn timestamps_reject_impossible_calendar_and_clock_values() {
        let digest = "a".repeat(64);
        for timestamp in [
            "2026-02-29T12:00:00Z",
            "2026-13-01T12:00:00Z",
            "2026-04-31T12:00:00Z",
            "2026-01-01T24:00:00Z",
            "2026-01-01T12:60:00Z",
            "2026-01-01T12:00:60Z",
        ] {
            let mut item = observation("replica-a", "zone-a", &digest, 42);
            item.observed_at_utc = Some(timestamp.into());
            assert_eq!(
                compare_fixity(&digest, 42, &item).status,
                FixityStatus::Indeterminate,
                "timestamp should be rejected: {timestamp}"
            );
        }
    }

    #[test]
    fn valid_leap_day_and_fractional_seconds_are_accepted() {
        let digest = "a".repeat(64);
        let mut item = observation("replica-a", "zone-a", &digest, 42);
        item.observed_at_utc = Some("2024-02-29T23:59:59.125Z".into());
        assert_eq!(
            compare_fixity(&digest, 42, &item).status,
            FixityStatus::Verified
        );
    }

    #[test]
    fn conflicting_duplicate_replica_ids_do_not_inflate_independence() {
        let digest = "a".repeat(64);
        let observations = vec![
            observation("replica-a", "zone-a", &digest, 42),
            observation("replica-a", "zone-b", &digest, 42),
            observation("replica-b", "zone-a", &digest, 42),
        ];
        let results: Vec<_> = observations
            .iter()
            .map(|item| compare_fixity(&digest, 42, item))
            .collect();

        assert_eq!(independent_verified_domains(&results, &observations), 1);
    }

}
