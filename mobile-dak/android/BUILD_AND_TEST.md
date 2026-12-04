# Build and test DAK ANTHEM Android

## Toolchain currently selected
- JDK 17
- Android Gradle Plugin 8.7.3
- Gradle 8.9 in CI
- Kotlin 2.0.21 and matching Compose compiler plugin
- Android SDK platform 35 / build-tools 35.0.0
- minSdk 26, targetSdk 35

CI provisions Gradle by version. A checked-in Gradle wrapper JAR and dependency verification/lockfiles are still required before claiming fully reproducible local builds.

## Commands
From the repository root:
```sh
gradle -p mobile-dak/android :app:testDebugUnitTest
gradle -p mobile-dak/android :app:assembleDebug
```

Install the resulting debug APK only on a test device/emulator. No production signed package is currently available.

## Verification record
The dedicated GitHub Actions workflow performs Node bridge tests, JSON parse checks, Android unit tests, debug APK build and artifact upload. The first successful run must be linked here before the milestone is marked green.
