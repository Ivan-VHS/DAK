plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}

android {
    namespace = "org.ivanvhs.dakanthem"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    signingConfigs {
        create("release") {
            val ks = System.getenv("DAK_ANTHEM_KEYSTORE_PATH")
            if (!ks.isNullOrBlank()) {
                storeFile = file(ks)
                storePassword = System.getenv("DAK_ANTHEM_STORE_PASSWORD")
                keyAlias = System.getenv("DAK_ANTHEM_KEY_ALIAS")
                keyPassword = System.getenv("DAK_ANTHEM_KEY_PASSWORD")
            }
        }
    }

    defaultConfig {
        applicationId = "org.ivanvhs.dakanthem"
        minSdk = 26
        targetSdk = 35
        versionCode = 3
        versionName = "0.3.0-ecosystem-preview"
        ndk { abiFilters += listOf("armeabi-v7a", "arm64-v8a", "x86", "x86_64") }
        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=c++20", "-fvisibility=hidden")
                arguments += listOf("-DDAK_CONTINUUM_BUILD_TESTS=OFF")
            }
        }
    }

    buildFeatures { compose = true }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    buildTypes {
        getByName("release") {
            isMinifyEnabled = true
            signingConfig = signingConfigs.getByName("release")
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("androidx.activity:activity-compose:1.10.0")
    implementation(platform("androidx.compose:compose-bom:2024.12.01"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.ui:ui-tooling-preview")
    implementation("androidx.compose.material3:material3")
    debugImplementation("androidx.compose.ui:ui-tooling")
    testImplementation("junit:junit:4.13.2")
}
