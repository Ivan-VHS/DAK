// swift-tools-version: 6.0
import PackageDescription
let package = Package(name: "KaskadNativeK3", products: [.library(name: "K3Swift", targets: ["K3Swift"])], targets: [
 .target(name: "K3Core", path: "Sources/K3Core", publicHeadersPath: "include", cSettings: [.unsafeFlags(["-std=c11"])]),
 .target(name: "K3Swift", dependencies: ["K3Core"], path: "Sources/K3Swift"),
 .testTarget(name: "K3SwiftTests", dependencies: ["K3Swift"], path: "Tests/K3SwiftTests")
])