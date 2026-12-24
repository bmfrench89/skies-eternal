import java.io.File

plugins {
    id("com.android.application")
}

// The CMake build (preset android-arm64-release) produces libmain.so and
// fetches the SDL sources whose Java activity must match the SDL it linked. Point
// skiesNativeBuildDir at that build directory.
val nativeBuildDir: File = rootProject.file(
    providers.gradleProperty("skiesNativeBuildDir").getOrElse("../../build/android-arm64-release"))

fun cmakeCacheValue(name: String): String {
    val cache = File(nativeBuildDir, "CMakeCache.txt")
    if (!cache.exists()) {
        throw GradleException("No CMake build at $nativeBuildDir; build the android-arm64-release preset first")
    }
    return cache.readLines().firstOrNull { it.startsWith("$name:") }?.substringAfter("=")
        ?: throw GradleException("$name is not set in $cache")
}

// Fork: assembleDebug makes a debuggable APK; the name says nothing about the library inside.
// One from the android-arm64-debug preset is not optimised and showed the Thor 24 pictures a
// second where 58 were due (docs/android.md), so it is packaged only when asked for by name.
if (cmakeCacheValue("CMAKE_BUILD_TYPE") == "Debug" &&
    providers.gradleProperty("skiesDebugNative").orNull != "true") {
    throw GradleException(
        "$nativeBuildDir holds a library built without optimisation (CMAKE_BUILD_TYPE=Debug): " +
            "too slow to play or to time on a handheld. Build the android-arm64-release preset and " +
            "point skiesNativeBuildDir at it; assembleDebug still makes the debuggable APK. To " +
            "package this library anyway, pass -PskiesDebugNative=true.")
}

// Fork: the starter shader cache is put there by a step of its own, which a build script can
// leave out without noticing (docs/android.md, "The starter shader cache").
if (!File(nativeBuildDir, "android/assets/initial_pipeline_cache.db").exists()) {
    logger.warn("$nativeBuildDir has no starter shader cache, so a new install will draw its first " +
        "scenes with things missing. Before packaging, run " +
        "tools/android/pipeline_seed.py install --build <that folder>.")
}

android {
    namespace = "io.github.itsendymion.skieseternal"
    compileSdk = 35

    defaultConfig {
        // Fork: its own id, so it installs beside the official app (namespace and the Java
        // package stay upstream's). Its saves live in its own Android/data folder.
        applicationId = "io.github.bmfrench89.skieseternal"
        minSdk = 28
        targetSdk = 35
        // A release build (.github/workflows/release.yml) passes its tag's version.
        versionCode = providers.gradleProperty("skiesVersionCode").map { it.toInt() }.getOrElse(1)
        versionName = providers.gradleProperty("skiesVersionName").getOrElse("0.1")
        ndk {
            abiFilters += "arm64-v8a"
        }
    }

    // The release key, from the environment so it never sits in the tree: SKIES_KEYSTORE
    // (the keystore file), SKIES_KEYSTORE_PASSWORD, SKIES_KEY_ALIAS and SKIES_KEY_PASSWORD.
    // The release workflow writes them from the repository's secrets.
    // Without them assembleRelease makes an unsigned APK, which Android won't install.
    val releaseKeystore: String? = System.getenv("SKIES_KEYSTORE")
    signingConfigs {
        if (releaseKeystore != null) {
            create("release") {
                storeFile = File(releaseKeystore)
                storePassword = System.getenv("SKIES_KEYSTORE_PASSWORD")
                keyAlias = System.getenv("SKIES_KEY_ALIAS")
                keyPassword = System.getenv("SKIES_KEY_PASSWORD")
            }
        }
    }

    buildTypes {
        // Fork: the debuggable build (scripted runs, tools/android/bench.py) installs beside
        // the release one, so a test never touches the saves of the build that is played.
        getByName("debug") {
            applicationIdSuffix = ".dev"
        }
        getByName("release") {
            isMinifyEnabled = false
            if (releaseKeystore != null) {
                signingConfig = signingConfigs.getByName("release")
            }
        }
    }

    sourceSets["main"].apply {
        java.srcDirs(
            "src/main/java",
            cmakeCacheValue("AURORA_SDL3_JAVA_SOURCE_DIR"),
            cmakeCacheValue("AURORA_ANDROID_JAVA_SOURCE_DIR"))
        jniLibs.srcDirs(File(nativeBuildDir, "android/jniLibs"))
        // dcaudio's licence and source archive (tools/dcaudio/CMakeLists.txt), shipped
        // with the program as GPLv3 asks.
        assets.srcDirs(File(nativeBuildDir, "android/assets"))
    }

    // The launcher runs dcaudio, the Dreamcast music importer, as a program of its own
    // from the native library folder (libdcaudio.so). Android unpacks that folder only
    // for the legacy packaging; a library left inside the APK can't be run.
    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    lint {
        abortOnError = false
    }
}
