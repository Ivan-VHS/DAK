import XCTest
@testable import VentuAutoFillSwift

final class AutoFillPlannerTests: XCTestCase {
    func testDependencyOrderAndCompletePlan() throws {
        let candidates = [
            PluginCandidate(id: "master", provides: [.loudness], requires: [.dynamics], cost: 3, quality: 950, userApproved: true),
            PluginCandidate(id: "compressor", provides: [.dynamics], cost: 2, quality: 900, userApproved: true),
            PluginCandidate(id: "eq", provides: [.tone], cost: 1, quality: 800, userApproved: true)
        ]
        let plan = try AutoFillPlanner.makePlan(required: [.loudness, .tone], budget: 6, candidates: candidates)
        XCTAssertEqual(Set(plan.selectedPluginIDs), Set(["compressor", "master", "eq"]))
        XCTAssertTrue(plan.isComplete)
        XCTAssertEqual(plan.totalCost, 6)
    }

    func testUnapprovedAndUnavailableAreExcluded() throws {
        let candidates = [
            PluginCandidate(id: "no", provides: [.tone], cost: 0, quality: 1000),
            PluginCandidate(id: "off", provides: [.tone], cost: 0, quality: 1000, isAvailable: false, userApproved: true)
        ]
        let plan = try AutoFillPlanner.makePlan(required: [.tone], budget: 10, candidates: candidates)
        XCTAssertEqual(plan.selectedPluginIDs, [])
        XCTAssertEqual(plan.missing, [.tone])
    }

    func testBudgetAndExistingCapabilities() throws {
        let candidates = [
            PluginCandidate(id: "eq", provides: [.tone], cost: 4, quality: 700, userApproved: true),
            PluginCandidate(id: "stereo", provides: [.stereo], cost: 1, quality: 700, userApproved: true)
        ]
        let plan = try AutoFillPlanner.makePlan(
            required: [.tone, .stereo],
            alreadyPresent: [.cleanup],
            budget: 1,
            candidates: candidates
        )
        XCTAssertEqual(plan.selectedPluginIDs, ["stereo"])
        XCTAssertEqual(plan.missing, [.tone])
        XCTAssertEqual(plan.totalCost, 1)
    }

    func testOverBudgetConsumerDoesNotPullUnneededDependencies() throws {
        let candidates = [
            PluginCandidate(id: "too-expensive-master", provides: [.loudness], requires: [.dynamics], cost: 11, quality: 1000, userApproved: true),
            PluginCandidate(id: "compressor", provides: [.dynamics], cost: 1, quality: 900, userApproved: true)
        ]
        let plan = try AutoFillPlanner.makePlan(required: [.loudness], budget: 1, candidates: candidates)
        XCTAssertEqual(plan.selectedPluginIDs, [])
        XCTAssertEqual(plan.missing, [.loudness])
        XCTAssertEqual(plan.totalCost, 0)
    }

    func testDuplicateIDsRejected() {
        let candidates = [
            PluginCandidate(id: "same", provides: [.tone], cost: 1, quality: 1),
            PluginCandidate(id: "same", provides: [.stereo], cost: 1, quality: 1)
        ]
        XCTAssertThrowsError(try AutoFillPlanner.makePlan(required: [.tone], budget: 5, candidates: candidates))
    }
}
