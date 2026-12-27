// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "OPlagueNativeInspection",
    products: [
        .library(name: "OPlagueSwift", targets: ["OPlagueSwift"])
    ],
    targets: [
        .target(name: "OPlagueCore", publicHeadersPath: "include"),
        .target(name: "OPlagueSwift", dependencies: ["OPlagueCore"]),
        .testTarget(name: "OPlagueSwiftTests", dependencies: ["OPlagueSwift"])
    ]
)