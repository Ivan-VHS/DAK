// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "KaskadK3Bridge",
    products: [.library(name: "KaskadK3Bridge", targets: ["KaskadK3Bridge"])],
    targets: [
        .target(name: "RepoBridgeC", path: "Sources/RepoBridgeC", publicHeadersPath: "include"),
        .target(name: "KaskadK3Bridge", dependencies: ["RepoBridgeC"], path: "Sources/RepoBridgeSwift"),
        .testTarget(name: "RepoBridgeTests", dependencies: ["KaskadK3Bridge"], path: "Tests/RepoBridgeTests")
    ]
)
