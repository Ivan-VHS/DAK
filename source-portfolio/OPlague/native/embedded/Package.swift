// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "OPlagueEvidenceBridge",
    products: [.library(name: "OPlagueEvidenceBridge", targets: ["OPlagueEvidenceBridge"])],
    targets: [
        .target(name: "RepoBridgeC", path: "Sources/RepoBridgeC", publicHeadersPath: "include"),
        .target(name: "OPlagueEvidenceBridge", dependencies: ["RepoBridgeC"], path: "Sources/RepoBridgeSwift"),
        .testTarget(name: "RepoBridgeTests", dependencies: ["OPlagueEvidenceBridge"], path: "Tests/RepoBridgeTests")
    ]
)
