// swift-tools-version: 6.0
import PackageDescription
let package = Package(name: "DAKBootEvidence", products: [.library(name: "DAKBootEvidenceSwift", targets: ["DAKBootEvidenceSwift"])], targets: [
 .target(name: "DAKBootEvidenceCore", path: "Sources/DAKBootEvidenceCore", publicHeadersPath: "include", cSettings: [.unsafeFlags(["-std=c11"])]),
 .target(name: "DAKBootEvidenceSwift", dependencies: ["DAKBootEvidenceCore"], path: "Sources/DAKBootEvidenceSwift"),
 .testTarget(name: "DAKBootEvidenceSwiftTests", dependencies: ["DAKBootEvidenceSwift"], path: "Tests/DAKBootEvidenceSwiftTests")
])