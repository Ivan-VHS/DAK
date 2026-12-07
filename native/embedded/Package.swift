// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "DuckKernelBridge",
    products: [.library(name: "DuckKernelBridge", targets: ["DuckKernelBridge"])],
    targets: [
        .target(name: "RepoBridgeC", path: "Sources/RepoBridgeC", publicHeadersPath: "include"),
        .target(name: "DuckKernelBridge", dependencies: ["RepoBridgeC"], path: "Sources/RepoBridgeSwift"),
        .testTarget(name: "RepoBridgeTests", dependencies: ["DuckKernelBridge"], path: "Tests/RepoBridgeTests")
    ]
)
