// swift-tools-version: 6.0
import PackageDescription
let package = Package(name: "PytylikiNativeReports", products: [.library(name: "PytylikiSwift", targets: ["PytylikiSwift"])], targets: [
 .target(name: "PytylikiCore", path: "Sources/PytylikiCore", publicHeadersPath: "include", cSettings: [.unsafeFlags(["-std=c11"])]),
 .target(name: "PytylikiSwift", dependencies: ["PytylikiCore"]),
 .testTarget(name: "PytylikiSwiftTests", dependencies: ["PytylikiSwift"])
])