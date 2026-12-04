# Build and test DAK ANTHEM Android

## Toolchain currently selected

- JDK 17
- Android Gradle Plugin 8.7.3
- Gradle 8.9 (provisioned by CI)
- Kotlin 2.0.21 and matching Compose compiler plugin
- Android SDK platform 35 / build-tools 35.0.0
- Android NDK 27.2.12479018
- Android CMake 3.22.1
- minSdk 26, targetSdk 35
- Native ABIs: arm64-v8a and x86_64

## Commands

From the repository root:

```sh
gradle -p mobile-dak/android :app:testDebugUnitTest
gradle -p mobile-dak/android :app:assembleDebug
```

The native C11 state tests can be run separately on a host with CMake and a C11 compiler:

```sh
cmake -S mobile-dak/native -B build/dak-continuum -DDAK_CONTINUUM_BUILD_TESTS=ON
cmake --build build/dak-continuum --parallel
ctest --test-dir build/dak-continuum --output-on-failure
```

Install the resulting debug APK only on a test device/emulator. No production signed package is currently available.

## Reproducibility boundary

The project does not yet check in a Gradle Wrapper JAR or dependency-verification/lockfiles. CI installs Gradle 8.9 and pins the Android NDK/CMake versions. This is a controlled CI toolchain, but not yet a fully hermetic/reproducible offline Gradle build.

## Verification record

The dedicated GitHub Actions workflow performs Node bridge tests, JSON parse checks, native CTest, ASan/UBSan configuration, Android unit tests, debug APK assembly and artifact upload. The latest native and Android runs are still queued; link a passing run here before marking the milestone green.
