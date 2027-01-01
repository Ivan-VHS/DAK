//! Deterministic hardware-ID matching and driver-candidate assessment.
//! Scores are ordering aids, not probabilities, certifications, or install permission.

use oplague_core::SignatureState;

/// Catalog release channel.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReleaseChannel {
    /// Stable vendor or operating-system release.
    Stable,
    /// Preview or beta release.
    Beta,
}

/// Catalog update priority.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum UpdatePriority {
    /// Security or stability correction.
    Critical,
    /// Recommended maintenance.
    Recommended,
    /// Optional or preview update.
    Optional,
}

/// Package provenance class.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PackageSource {
    /// Official vendor catalog.
    OfficialVendor,
    /// Operating-system catalog.
    OperatingSystem,
    /// Previously verified local cache.
    VerifiedLocalCache,
    /// Source cannot be established.
    Unknown,
}

/// Aggregated outcomes for comparable package installations.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StabilityEvidence {
    /// Successful application outcomes.
    pub successful_installs: u32,
    /// Failed application outcomes.
    pub failed_installs: u32,
    /// Explicit rollback outcomes.
    pub rollbacks: u32,
}

impl StabilityEvidence {
    /// Return a conservative 0..=20 ordering weight after ten observations.
    ///
    /// This is not a probability or a safety guarantee.
    pub fn ordering_weight(self) -> Option<u8> {
        let observed = self
            .successful_installs
            .saturating_add(self.failed_installs)
            .saturating_add(self.rollbacks);
        if observed < 10 {
            return None;
        }
        Some(
            ((u64::from(self.successful_installs.min(observed)) * 20) / u64::from(observed))
                as u8,
        )
    }
}

/// Candidate metadata supplied by a catalog manifest.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DriverCandidate {
    /// Stable package identity.
    pub package_id: String,
    /// Vendor-defined version string.
    pub version: String,
    /// Hardware identifiers explicitly supported by the package.
    pub hardware_ids: Vec<String>,
    /// Minimum supported operating-system build, when known.
    pub min_os_build: Option<u32>,
    /// Maximum supported operating-system build, when declared.
    pub max_os_build: Option<u32>,
    /// Supported target architectures.
    pub architectures: Vec<String>,
    /// Lowercase SHA-256 digest of the package artifact.
    pub sha256: String,
    /// Signature state returned by a platform verifier.
    pub signature: SignatureState,
    /// Package provenance.
    pub source: PackageSource,
    /// Release channel.
    pub channel: ReleaseChannel,
    /// Catalog priority.
    pub priority: UpdatePriority,
    /// Optional aggregated stability evidence.
    pub stability: Option<StabilityEvidence>,
    /// Package may require a reboot.
    pub requires_reboot: bool,
    /// Applying this package may interrupt the active network connection.
    pub may_reset_network: bool,
}

/// Local facts required for candidate ranking.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MatchingContext {
    /// Current operating-system build.
    pub os_build: u32,
    /// System architecture label.
    pub architecture: String,
    /// Whether beta candidates are permitted.
    pub allow_beta: bool,
    /// Pinned version for the device, if any.
    pub pinned_version: Option<String>,
}

/// Candidate disposition after evidence evaluation.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CandidateDisposition {
    /// Required evidence is present and no policy blocker was found.
    Eligible,
    /// Evidence is incomplete and needs human review.
    ManualReview,
    /// A known mismatch or policy restriction blocks the candidate.
    Blocked,
}

/// Explainable assessment for one package version.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CandidateAssessment {
    /// Stable package identity.
    pub package_id: String,
    /// Candidate version.
    pub version: String,
    /// Review disposition.
    pub disposition: CandidateDisposition,
    /// Deterministic ordering weight, not a probability.
    pub ordering_score: u16,
    /// Human-readable explanations.
    pub reasons: Vec<String>,
}

fn valid_token(value: &str) -> bool {
    !value.is_empty()
        && value.len() <= 128
        && value
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || b"._-".contains(&byte))
}

fn valid_sha256(value: &str) -> bool {
    value.len() == 64
        && value
            .bytes()
            .all(|byte| byte.is_ascii_digit() || (b'a'..=b'f').contains(&byte))
}

/// Normalize a hardware ID for exact, case-insensitive comparison.
pub fn normalize_hardware_id(value: &str) -> Option<String> {
    let normalized = value.trim().to_ascii_uppercase();
    if normalized.is_empty()
        || normalized.len() > 512
        || !normalized
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || b"\\&._-*#{}".contains(&byte))
    {
        return None;
    }
    Some(normalized)
}

/// Evaluate one candidate without downloading or applying its payload.
pub fn evaluate_candidate(
    candidate: &DriverCandidate,
    device_hardware_ids: &[String],
    context: &MatchingContext,
) -> CandidateAssessment {
    let mut blocked = false;
    let mut review = false;
    let mut score = 0_u16;
    let mut reasons = Vec::new();

    let matched_id = candidate.hardware_ids.iter().find_map(|candidate_id| {
        let left = normalize_hardware_id(candidate_id)?;
        device_hardware_ids.iter().find_map(|device_id| {
            let right = normalize_hardware_id(device_id)?;
            (left == right).then_some(right)
        })
    });

    if let Some(id) = matched_id {
        score += 100;
        reasons.push(format!("Точное совпадение аппаратного ID: {id}"));
    } else {
        blocked = true;
        reasons.push("Нет точного совпадения аппаратного ID".to_owned());
    }

    if !valid_token(&candidate.package_id)
        || candidate.version.trim().is_empty()
        || candidate.version.len() > 128
        || candidate.version.chars().any(char::is_whitespace)
    {
        blocked = true;
        reasons.push("Некорректный идентификатор пакета или версия".to_owned());
    }

    if !valid_sha256(&candidate.sha256) {
        blocked = true;
        reasons.push("SHA-256 отсутствует или имеет неверный формат".to_owned());
    }

    if let Some(pinned) = &context.pinned_version {
        if pinned != &candidate.version {
            blocked = true;
            reasons.push(format!("Версия закреплена: {pinned}"));
        }
    }

    if candidate.channel == ReleaseChannel::Beta && !context.allow_beta {
        blocked = true;
        reasons.push("Beta-канал запрещён локальной политикой".to_owned());
    }

    match candidate.signature {
        SignatureState::Verified => {
            score += 100;
            reasons.push("Подпись подтверждена".to_owned());
        }
        SignatureState::Unknown => {
            review = true;
            reasons.push("Статус подписи неизвестен".to_owned());
        }
        SignatureState::Invalid => {
            blocked = true;
            reasons.push("Подпись недействительна".to_owned());
        }
    }

    match candidate.source {
        PackageSource::OfficialVendor | PackageSource::OperatingSystem => score += 50,
        PackageSource::VerifiedLocalCache => score += 25,
        PackageSource::Unknown => {
            review = true;
            reasons.push("Источник пакета не подтверждён".to_owned());
        }
    }

    match candidate.min_os_build {
        Some(minimum) if context.os_build < minimum => {
            blocked = true;
            reasons.push(format!("Требуется сборка ОС не ниже {minimum}"));
        }
        Some(_) => score += 25,
        None => {
            review = true;
            reasons.push("Минимальная сборка ОС не указана".to_owned());
        }
    }

    if let Some(maximum) = candidate.max_os_build {
        if context.os_build > maximum {
            blocked = true;
            reasons.push(format!("Пакет ограничен сборкой ОС не выше {maximum}"));
        }
    }

    if candidate.architectures.is_empty() {
        review = true;
        reasons.push("Архитектура пакета не указана".to_owned());
    } else if candidate
        .architectures
        .iter()
        .any(|architecture| architecture.eq_ignore_ascii_case(&context.architecture))
    {
        score += 25;
    } else {
        blocked = true;
        reasons.push("Архитектура пакета не совпадает".to_owned());
    }

    score += match candidate.priority {
        UpdatePriority::Critical => 30,
        UpdatePriority::Recommended => 15,
        UpdatePriority::Optional => 0,
    };

    if candidate.channel == ReleaseChannel::Stable {
        score += 10;
    }

    if let Some(weight) = candidate
        .stability
        .and_then(StabilityEvidence::ordering_weight)
    {
        score += u16::from(weight);
    }

    let disposition = if blocked {
        CandidateDisposition::Blocked
    } else if review {
        CandidateDisposition::ManualReview
    } else {
        CandidateDisposition::Eligible
    };

    CandidateAssessment {
        package_id: candidate.package_id.clone(),
        version: candidate.version.clone(),
        disposition,
        ordering_score: score,
        reasons,
    }
}

/// Assess and sort candidates deterministically: eligible, review, then blocked.
pub fn rank_candidates(
    candidates: &[DriverCandidate],
    device_hardware_ids: &[String],
    context: &MatchingContext,
) -> Vec<CandidateAssessment> {
    let mut ranked: Vec<_> = candidates
        .iter()
        .map(|item| evaluate_candidate(item, device_hardware_ids, context))
        .collect();

    ranked.sort_by(|left, right| {
        let rank = |value| match value {
            CandidateDisposition::Eligible => 0_u8,
            CandidateDisposition::ManualReview => 1,
            CandidateDisposition::Blocked => 2,
        };

        rank(left.disposition)
            .cmp(&rank(right.disposition))
            .then_with(|| right.ordering_score.cmp(&left.ordering_score))
            .then_with(|| left.package_id.cmp(&right.package_id))
            .then_with(|| left.version.cmp(&right.version))
    });

    ranked
}

#[cfg(test)]
mod tests {
    use super::*;

    fn candidate() -> DriverCandidate {
        DriverCandidate {
            package_id: "vendor.network.adapter".to_owned(),
            version: "2.4.1".to_owned(),
            hardware_ids: vec!["PCI\\VEN_1234&DEV_ABCD".to_owned()],
            min_os_build: Some(19045),
            max_os_build: None,
            architectures: vec!["x86_64".to_owned()],
            sha256: "a".repeat(64),
            signature: SignatureState::Verified,
            source: PackageSource::OfficialVendor,
            channel: ReleaseChannel::Stable,
            priority: UpdatePriority::Recommended,
            stability: Some(StabilityEvidence {
                successful_installs: 95,
                failed_installs: 3,
                rollbacks: 2,
            }),
            requires_reboot: false,
            may_reset_network: true,
        }
    }

    fn context() -> MatchingContext {
        MatchingContext {
            os_build: 22631,
            architecture: "x86_64".to_owned(),
            allow_beta: false,
            pinned_version: None,
        }
    }

    #[test]
    fn exact_id_and_verified_metadata_are_eligible() {
        let result = evaluate_candidate(
            &candidate(),
            &["pci\\ven_1234&dev_abcd".to_owned()],
            &context(),
        );
        assert_eq!(result.disposition, CandidateDisposition::Eligible);
    }

    #[test]
    fn substring_match_is_not_accepted() {
        let result = evaluate_candidate(
            &candidate(),
            &["PCI\\VEN_1234".to_owned()],
            &context(),
        );
        assert_eq!(result.disposition, CandidateDisposition::Blocked);
    }

    #[test]
    fn invalid_signature_and_pinned_version_block() {
        let mut item = candidate();
        item.signature = SignatureState::Invalid;
        let mut host = context();
        host.pinned_version = Some("1.9.0".to_owned());

        let result = evaluate_candidate(
            &item,
            &["PCI\\VEN_1234&DEV_ABCD".to_owned()],
            &host,
        );
        assert_eq!(result.disposition, CandidateDisposition::Blocked);
    }

    #[test]
    fn unknown_signature_requires_review() {
        let mut item = candidate();
        item.signature = SignatureState::Unknown;
        let result = evaluate_candidate(
            &item,
            &["PCI\\VEN_1234&DEV_ABCD".to_owned()],
            &context(),
        );
        assert_eq!(result.disposition, CandidateDisposition::ManualReview);
    }

    #[test]
    fn ranking_is_stable_and_prefers_eligible() {
        let mut uncertain = candidate();
        uncertain.package_id = "vendor.unknown".to_owned();
        uncertain.signature = SignatureState::Unknown;

        let ranked = rank_candidates(
            &[uncertain, candidate()],
            &["PCI\\VEN_1234&DEV_ABCD".to_owned()],
            &context(),
        );
        assert_eq!(ranked[0].disposition, CandidateDisposition::Eligible);
        assert_eq!(ranked[1].disposition, CandidateDisposition::ManualReview);
    }
}
