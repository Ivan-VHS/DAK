//! Offline catalog, cache-retention and explicit-consent telemetry contracts.
//! The provider trait is metadata-only; this crate has no network client or sender.

use std::collections::{BTreeMap, VecDeque};

use crate::catalog::DriverCandidate;

/// Metadata-only catalog delta.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CatalogDelta {
    /// Revision the client currently has.
    pub base_revision: u64,
    /// New monotonically increasing catalog revision.
    pub revision: u64,
    /// New or replaced package records.
    pub packages: Vec<DriverCandidate>,
    /// Package identities removed from the active catalog.
    pub revoked_package_ids: Vec<String>,
}

/// Status of the local metadata cache.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CatalogStatus {
    /// No provider has been configured.
    NotConfigured,
    /// The provider could not be reached; cached data remains available.
    Offline,
    /// The cache already matches the provider.
    Current,
    /// A newer delta was applied.
    Updated,
    /// The local cache is present but too old for the requested policy.
    Stale,
}

/// Metadata-only provider contract. Implementations must use authenticated TLS
/// and must not expose a remote command or device-control endpoint.
pub trait CatalogProvider {
    /// Fetch metadata newer than the supplied local revision.
    fn fetch_delta(&self, since_revision: u64) -> Result<CatalogDelta, String>;
}

/// Local catalog index. It contains metadata only, never executable payloads.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CatalogCache {
    revision: u64,
    packages: BTreeMap<String, DriverCandidate>,
    status: CatalogStatus,
}

impl Default for CatalogCache {
    fn default() -> Self {
        Self {
            revision: 0,
            packages: BTreeMap::new(),
            status: CatalogStatus::NotConfigured,
        }
    }
}

impl CatalogCache {
    /// Current catalog revision.
    pub fn revision(&self) -> u64 {
        self.revision
    }

    /// Current cache status.
    pub fn status(&self) -> CatalogStatus {
        self.status
    }

    /// Read-only view of cached package metadata.
    pub fn packages(&self) -> &BTreeMap<String, DriverCandidate> {
        &self.packages
    }

    /// Refresh through an optional provider; no provider means offline-first operation.
    pub fn refresh(
        &mut self,
        provider: Option<&dyn CatalogProvider>,
    ) -> Result<CatalogStatus, String> {
        let Some(provider) = provider else {
            self.status = if self.revision == 0 {
                CatalogStatus::NotConfigured
            } else {
                CatalogStatus::Offline
            };
            return Ok(self.status);
        };

        match provider.fetch_delta(self.revision) {
            Ok(delta) => {
                if delta.base_revision != self.revision {
                    return Err("catalog base revision does not match local revision".to_owned());
                }
                if delta.revision == self.revision
                    && delta.packages.is_empty()
                    && delta.revoked_package_ids.is_empty()
                {
                    self.status = CatalogStatus::Current;
                    return Ok(self.status);
                }
                self.apply_delta(delta)?;
                self.status = CatalogStatus::Updated;
                Ok(self.status)
            }
            Err(error) => {
                self.status = if self.revision == 0 {
                    CatalogStatus::Offline
                } else {
                    CatalogStatus::Stale
                };
                Err(error)
            }
        }
    }

    /// Validate and atomically apply a catalog delta.
    pub fn apply_delta(&mut self, delta: CatalogDelta) -> Result<(), String> {
        if delta.base_revision != self.revision {
            return Err("catalog base revision does not match local revision".to_owned());
        }
        if delta.revision <= delta.base_revision {
            return Err("catalog revision must increase".to_owned());
        }

        let mut staged = BTreeMap::new();
        for candidate in delta.packages {
            if !valid_token(&candidate.package_id)
                || !valid_version(&candidate.version)
                || !valid_sha256(&candidate.sha256)
            {
                return Err("catalog contains malformed package metadata".to_owned());
            }

            let key = package_key(&candidate.package_id, &candidate.version);
            if staged.insert(key, candidate).is_some() {
                return Err("catalog delta contains duplicate package versions".to_owned());
            }
        }

        let mut next = self.packages.clone();
        for (key, candidate) in staged {
            next.insert(key, candidate);
        }

        for revoked in delta.revoked_package_ids {
            if !valid_token(&revoked) {
                return Err("catalog contains malformed revocation identity".to_owned());
            }
            next.retain(|_, item| item.package_id != revoked);
        }

        self.packages = next;
        self.revision = delta.revision;
        self.status = CatalogStatus::Updated;
        Ok(())
    }
}

fn package_key(package_id: &str, version: &str) -> String {
    format!("{package_id}@{version}")
}

fn valid_token(value: &str) -> bool {
    !value.is_empty()
        && value.len() <= 128
        && value
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || b"._-".contains(&byte))
}

fn valid_version(value: &str) -> bool {
    !value.is_empty() && value.len() <= 128 && !value.chars().any(char::is_whitespace)
}

fn valid_sha256(value: &str) -> bool {
    value.len() == 64
        && value
            .bytes()
            .all(|byte| byte.is_ascii_digit() || (b'a'..=b'f').contains(&byte))
}

/// Local artifact metadata used to plan cache retention.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CachedArtifact {
    /// Package identity.
    pub package_id: String,
    /// Version string.
    pub version: String,
    /// Number of cached bytes.
    pub size_bytes: u64,
    /// Last-use monotonic sequence number.
    pub last_used_sequence: u64,
    /// Explicitly pinned by a user or policy.
    pub pinned: bool,
    /// Retained for a recent rollback window.
    pub rollback_hold: bool,
}

/// A proposed cache eviction set. Applying it is the responsibility of a separate storage adapter.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EvictionPlan {
    /// Artifact identifiers in oldest-use-first order.
    pub removable: Vec<String>,
    /// Estimated bytes reclaimable.
    pub bytes_reclaimable: u64,
    /// Whether the target capacity can be met without evicting protected artifacts.
    pub fits: bool,
}

/// Plan LRU eviction without deleting files or touching the filesystem.
pub fn plan_cache_eviction(items: &[CachedArtifact], maximum_bytes: u64) -> EvictionPlan {
    let mut total = items
        .iter()
        .fold(0_u64, |sum, item| sum.saturating_add(item.size_bytes));
    let mut candidates: Vec<_> = items
        .iter()
        .filter(|item| !item.pinned && !item.rollback_hold)
        .collect();

    candidates.sort_by(|left, right| {
        left.last_used_sequence
            .cmp(&right.last_used_sequence)
            .then_with(|| left.package_id.cmp(&right.package_id))
            .then_with(|| left.version.cmp(&right.version))
    });

    let mut removable = Vec::new();
    let mut bytes_reclaimable = 0_u64;
    for item in candidates {
        if total <= maximum_bytes {
            break;
        }
        total = total.saturating_sub(item.size_bytes);
        bytes_reclaimable = bytes_reclaimable.saturating_add(item.size_bytes);
        removable.push(package_key(&item.package_id, &item.version));
    }

    EvictionPlan {
        removable,
        bytes_reclaimable,
        fits: total <= maximum_bytes,
    }
}

/// User-selected telemetry mode.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TelemetryMode {
    /// No telemetry leaves the device.
    Disabled,
    /// Only catalog freshness checks are permitted; no diagnostics are queued.
    UpdateChecksOnly,
    /// Aggregate stability counters may be queued after explicit opt-in.
    AnonymousStability,
}

/// Aggregated outcomes. No device ID, user name, local path, serial number or hardware fingerprint is included.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TelemetryAggregate {
    /// Successful outcomes.
    pub successes: u64,
    /// Failed outcomes.
    pub failures: u64,
    /// Explicit rollback outcomes.
    pub rollbacks: u64,
}

/// Explicit telemetry queue; it has no network sender.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TelemetryOutbox {
    capacity: usize,
    entries: VecDeque<TelemetryAggregate>,
}

impl TelemetryOutbox {
    /// Create an outbox with a finite queue capacity.
    pub fn new(capacity: usize) -> Self {
        Self {
            capacity: capacity.max(1),
            entries: VecDeque::new(),
        }
    }

    /// Queue one aggregate only after the anonymous-stability mode is selected.
    pub fn enqueue(
        &mut self,
        mode: TelemetryMode,
        aggregate: TelemetryAggregate,
    ) -> Result<(), &'static str> {
        if mode != TelemetryMode::AnonymousStability {
            return Err("telemetry consent is not enabled");
        }
        if self.entries.len() >= self.capacity {
            return Err("telemetry outbox is full");
        }
        self.entries.push_back(aggregate);
        Ok(())
    }

    /// Preview pending aggregate records for user review.
    pub fn preview(&self) -> Vec<TelemetryAggregate> {
        self.entries.iter().copied().collect()
    }

    /// Number of queued aggregate records.
    pub fn len(&self) -> usize {
        self.entries.len()
    }

    /// Whether no records are queued.
    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    struct EmptyProvider;

    impl CatalogProvider for EmptyProvider {
        fn fetch_delta(&self, since_revision: u64) -> Result<CatalogDelta, String> {
            Ok(CatalogDelta {
                base_revision: since_revision,
                revision: since_revision,
                packages: vec![],
                revoked_package_ids: vec![],
            })
        }
    }

    #[test]
    fn no_provider_keeps_offline_first_mode() {
        let mut cache = CatalogCache::default();
        assert_eq!(
            cache.refresh(None).unwrap(),
            CatalogStatus::NotConfigured
        );
    }

    #[test]
    fn unchanged_provider_does_not_bump_revision() {
        let mut cache = CatalogCache::default();
        assert_eq!(
            cache.refresh(Some(&EmptyProvider)).unwrap(),
            CatalogStatus::Current
        );
        assert_eq!(cache.revision(), 0);
    }

    struct WrongBaseProvider;

    impl CatalogProvider for WrongBaseProvider {
        fn fetch_delta(&self, _since_revision: u64) -> Result<CatalogDelta, String> {
            Ok(CatalogDelta {
                base_revision: 7,
                revision: 7,
                packages: vec![],
                revoked_package_ids: vec![],
            })
        }
    }

    #[test]
    fn same_revision_with_wrong_base_is_rejected() {
        let mut cache = CatalogCache::default();
        assert!(cache.refresh(Some(&WrongBaseProvider)).is_err());
        assert_eq!(cache.revision(), 0);
    }

    #[test]
    fn revision_mismatch_is_rejected_without_partial_mutation() {
        let mut cache = CatalogCache::default();
        let result = cache.apply_delta(CatalogDelta {
            base_revision: 5,
            revision: 6,
            packages: vec![],
            revoked_package_ids: vec![],
        });
        assert!(result.is_err());
        assert_eq!(cache.revision(), 0);
    }

    #[test]
    fn lru_plan_preserves_pinned_and_rollback_items() {
        let items = vec![
            CachedArtifact {
                package_id: "old".into(),
                version: "1".into(),
                size_bytes: 80,
                last_used_sequence: 1,
                pinned: false,
                rollback_hold: false,
            },
            CachedArtifact {
                package_id: "pinned".into(),
                version: "1".into(),
                size_bytes: 40,
                last_used_sequence: 2,
                pinned: true,
                rollback_hold: false,
            },
            CachedArtifact {
                package_id: "rollback".into(),
                version: "1".into(),
                size_bytes: 40,
                last_used_sequence: 3,
                pinned: false,
                rollback_hold: true,
            },
        ];

        let plan = plan_cache_eviction(&items, 80);
        assert_eq!(plan.removable, vec!["old@1"]);
        assert!(plan.fits);
    }

    #[test]
    fn telemetry_requires_opt_in_and_fails_closed_at_capacity() {
        let mut queue = TelemetryOutbox::new(1);
        let record = TelemetryAggregate {
            successes: 1,
            failures: 0,
            rollbacks: 0,
        };

        assert!(queue.enqueue(TelemetryMode::Disabled, record).is_err());
        queue
            .enqueue(TelemetryMode::AnonymousStability, record)
            .unwrap();
        assert!(
            queue
                .enqueue(TelemetryMode::AnonymousStability, record)
                .is_err()
        );
        assert_eq!(queue.len(), 1);
    }
}
