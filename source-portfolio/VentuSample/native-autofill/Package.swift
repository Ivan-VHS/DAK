// swift-tools-version: 6.0
import PackageDescription
let package = Package(name: "VentuNativeAutoFill", products: [.library(name: "VentuAutoFillSwift", targets: ["VentuAutoFillSwift"])], targets: [
 .target(name: "VentuAutoFillCore", path: "Sources/VentuAutoFillCore", publicHeadersPath: "include", cSettings: [.unsafeFlags(["-std=c11"])]),
 .target(name: "VentuAutoFillSwift", dependencies: ["VentuAutoFillCore"], path: "Sources/VentuAutoFillSwift"),
 .testTarget(name: "VentuAutoFillSwiftTests", dependencies: ["VentuAutoFillSwift"], path: "Tests/VentuAutoFillSwiftTests")
])