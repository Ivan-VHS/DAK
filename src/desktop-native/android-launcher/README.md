# DAK Shell Android launcher

This is a separate Android HOME launcher companion for Android 12–14. It is not the DAK Anthem mobile operating system, not an Android ROM, and not the DAK Anthem Compose/JNI app.

## Build

Requirements: JDK 17, Android SDK platform/build-tools 35, Gradle 8.9. From the repository root:

```sh
gradle -p src/desktop-native/android-launcher :app:testDebugUnitTest
gradle -p src/desktop-native/android-launcher :app:assembleDebug
```

The debug APK is written to `src/desktop-native/android-launcher/app/build/outputs/apk/debug/`. Install it on a test device, open DAK Shell and choose it as the default Home app. Android may also show the Home chooser when the Home button is pressed.

## Permissions and trust

The launcher asks for no runtime permissions. It lists public launcher activities through PackageManager and launches only activities returned by the system. It does not run shell commands, access private app data, change device-admin state, use Accessibility Services or overlay other applications.

## Preview limitations

The current project has a debug build and no release signing configuration. Do not distribute this APK as a production or Play Store release until a production signing key, reproducible dependency lock/verification and physical-device QA have been completed.