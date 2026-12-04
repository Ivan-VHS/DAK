plugins { id("com.android.application"); id("org.jetbrains.kotlin.android"); id("org.jetbrains.kotlin.plugin.compose") }
android {
 namespace = "org.ivanvhs.dakanthem"
 compileSdk = 35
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
 defaultConfig { applicationId = "org.ivanvhs.dakanthem"; minSdk = 26; targetSdk = 35; versionCode = 1; versionName = "0.1.0-preview" }\n buildFeatures { compose = true }\n buildTypes { getByName("release") { isMinifyEnabled = true; signingConfig = signingConfigs.getByName("release"); proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro") } }\n}
dependencies { implementation("androidx.core:core-ktx:1.15.0"); implementation("androidx.activity:activity-compose:1.10.0"); implementation(platform("androidx.compose:compose-bom:2024.12.01")); implementation("androidx.compose.ui:ui"); implementation("androidx.compose.ui:ui-tooling-preview"); implementation("androidx.compose.material3:material3"); debugImplementation("androidx.compose.ui:ui-tooling"); testImplementation("junit:junit:4.13.2") }
