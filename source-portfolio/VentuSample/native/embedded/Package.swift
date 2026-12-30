// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "VentuEmbeddedDSPBridge",
    products: [.library(name: "VentuEmbeddedDSPBridge", targets: ["VentuEmbeddedDSPBridge"])],
    targets: [
        .target(name: "RepoBridgeC", path: "Sources/RepoBridgeC", publicHeadersPath: "include"),
        .target(name: "VentuEmbeddedDSPBridge", dependencies: ["RepoBridgeC"], path: "Sources/RepoBridgeSwift"),
        .testTarget(name: "RepoBridgeTests", dependencies: ["VentuEmbeddedDSPBridge"], path: "Tests/RepoBridgeTests")
    ]
)
