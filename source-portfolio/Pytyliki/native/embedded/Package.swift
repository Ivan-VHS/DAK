// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "PytylikiEmbeddedBridge",
    products: [.library(name: "PytylikiEmbeddedBridge", targets: ["PytylikiEmbeddedBridge"])],
    targets: [
        .target(name: "RepoBridgeC", path: "Sources/RepoBridgeC", publicHeadersPath: "include"),
        .target(name: "PytylikiEmbeddedBridge", dependencies: ["RepoBridgeC"], path: "Sources/RepoBridgeSwift"),
        .testTarget(name: "RepoBridgeTests", dependencies: ["PytylikiEmbeddedBridge"], path: "Tests/RepoBridgeTests")
    ]
)
