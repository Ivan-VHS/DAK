import VentuAutoFillCore

public struct AudioCapabilitySet: OptionSet, Sendable, Hashable {
    public let rawValue: UInt64
    public init(rawValue: UInt64) { self.rawValue = rawValue }
    public static let cleanup = Self(rawValue: 1 << 0), tone = Self(rawValue: 1 << 1), dynamics = Self(rawValue: 1 << 2), stereo = Self(rawValue: 1 << 3), loudness = Self(rawValue: 1 << 4), harmonic = Self(rawValue: 1 << 5)
}
public struct PluginCandidate: Sendable, Hashable {
    public let id: String; public let provides: AudioCapabilitySet; public let requires: AudioCapabilitySet
    public let cost: UInt32; public let quality: UInt16; public let isAvailable: Bool; public let userApproved: Bool
    public init(id: String, provides: AudioCapabilitySet, requires: AudioCapabilitySet = [], cost: UInt32, quality: UInt16, isAvailable: Bool = true, userApproved: Bool = false) {
        self.id = id; self.provides = provides; self.requires = requires; self.cost = cost; self.quality = quality; self.isAvailable = isAvailable; self.userApproved = userApproved
    }
}
public struct AutoFillPlan: Sendable, Equatable {
    public let selectedPluginIDs: [String]; public let covered: AudioCapabilitySet; public let missing: AudioCapabilitySet; public let totalCost: UInt32
    public var isComplete: Bool { missing.isEmpty }
}
public enum AutoFillError: Error, Equatable { case tooManyCandidates, duplicatePluginID(String), invalidQuality(String), plannerRejectedInput }
public enum AutoFillPlanner {
    /// Returns a proposal only. The existing product plugin host owns loading and execution.
    public static func makePlan(required: AudioCapabilitySet, alreadyPresent: AudioCapabilitySet = [], budget: UInt32, candidates: [PluginCandidate]) throws -> AutoFillPlan {
        guard candidates.count <= 64 else { throw AutoFillError.tooManyCandidates }
        var ids = Set<String>()
        for c in candidates { guard ids.insert(c.id).inserted else { throw AutoFillError.duplicatePluginID(c.id) }; guard c.quality <= 1000 else { throw AutoFillError.invalidQuality(c.id) } }
        let native = candidates.map { VentuPluginCandidate(provides: $0.provides.rawValue, requires: $0.requires.rawValue, cost: $0.cost, quality: $0.quality, available: $0.isAvailable ? 1 : 0, user_approved: $0.userApproved ? 1 : 0) }
        var result = VentuAutoFillPlan()
        let status = native.withUnsafeBufferPointer { buffer -> Int32 in
            var request = VentuAutoFillRequest(required_capabilities: required.rawValue, available_capabilities: alreadyPresent.rawValue, budget: budget, candidate_count: buffer.count, candidates: buffer.baseAddress)
            return ventu_autofill_plan(&request, &result)
        }
        guard status == 0 else { throw AutoFillError.plannerRejectedInput }
        let indices = [result.selected_indices.0, result.selected_indices.1, result.selected_indices.2, result.selected_indices.3, result.selected_indices.4, result.selected_indices.5, result.selected_indices.6, result.selected_indices.7, result.selected_indices.8, result.selected_indices.9, result.selected_indices.10, result.selected_indices.11, result.selected_indices.12, result.selected_indices.13, result.selected_indices.14, result.selected_indices.15]
        let selected = indices.prefix(Int(result.selected_count)).compactMap { rawIndex -> String? in let candidate = Int(rawIndex); return candidates.indices.contains(candidate) ? candidates[candidate].id : nil }
        return AutoFillPlan(selectedPluginIDs: selected, covered: .init(rawValue: result.covered_capabilities), missing: .init(rawValue: result.missing_capabilities), totalCost: result.total_cost)
    }
}