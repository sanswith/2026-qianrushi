# Android Mobile Readiness

## Purpose

This document records the repository-side Android packaging state, the current local toolchain gaps on this workspace, and the exact validation path needed before `drawLineMobileShell` can be treated as a real Qt-for-Android deliverable.

It exists because the repository already contains meaningful Android-facing work:

- `mobile/android/AndroidManifest.xml`
- `QT_ANDROID_PACKAGE_SOURCE_DIR` wiring in `mobile/CMakeLists.txt`
- QML `FileDialog` import flow
- `content://`-aware import normalization in `MobileSessionFacade`

What it does **not** yet prove is a successful Android configure/build/deploy run on this machine.

## Current Repo State

The repository is already prepared for a Qt-for-Android target in these ways:

1. `drawLineMobileShell` is an optional Qt Quick target under `mobile/`.
2. `mobile/CMakeLists.txt` applies `QT_ANDROID_PACKAGE_SOURCE_DIR` when targeting Android.
3. `mobile/android/AndroidManifest.xml` declares the Qt activity, Internet permission, and a `FileProvider`.
4. The mobile shell already uses `FileDialog` and allows `content://` import paths to flow into the shared CSV importer.

This means the repo is beyond "no Android shape at all", but still short of a validated Android pipeline.

## Local Audit Snapshot

Audit date for this workspace: July 5, 2026.

Observed local state:

1. `D:\tools\QT\6.11.0` currently contains only `mingw_64`; no Qt-for-Android ABI directories such as `android_arm64_v8a` are installed.
2. `JAVA_HOME` is set to `C:\Program Files\Java\jdk-1.8`.
3. No `ANDROID_SDK_ROOT`, `ANDROID_HOME`, `ANDROID_NDK_ROOT`, or similar Android environment variables are present.
4. `adb` is not on `PATH`.
5. The desktop/mobile MinGW workflow is healthy, but Android build prerequisites are not present locally.

Inference from the local filesystem:

- This machine can continue desktop and host-side mobile-shell development.
- This machine cannot yet perform a real Qt-for-Android configure/build/deploy loop.

## Qt 6.11 Requirements

The official Qt 6.11 Android docs currently indicate:

1. JDK 21 or above is required.
2. Android SDK Platform Tools, SDK Platform, and Build Tools are required.
3. For Qt 6.11, the documented SDK packages are:
   - `platform-tools`
   - `platforms;android-36`
   - `build-tools;36.0.0`
4. Qt 6.11 uses Android NDK `27.2.12479018`.
5. Supported Qt-for-Android ABIs include `arm64-v8a`, `x86_64`, `x86`, and `armeabi-v7a`.

Authoritative references:

- Qt for Android prerequisites:
  - https://doc.qt.io/qt-6/android-configure-dev-environment.html
- Qt for Android supported configurations:
  - https://doc.qt.io/qt-6/android.html
- Building Qt for Android projects from command line:
  - https://doc.qt.io/qt-6/android-building-projects-from-commandline.html
- `QT_ANDROID_PACKAGE_SOURCE_DIR` behavior:
  - https://doc.qt.io/qt-6/cmake-target-property-qt-android-package-source-dir.html

## Gaps To Close On This Machine

Before Android validation can start here, the following gaps must be closed:

1. Replace or supplement the current JDK 8 setup with JDK 21+.
2. Install Android SDK Command Line Tools.
3. Install the Qt 6.11 Android SDK package for at least `android_arm64_v8a`.
4. Install Android SDK Platform 36, Build Tools 36.0.0, Platform Tools, and NDK `27.2.12479018`.
5. Make sure `adb` is available on `PATH` or through the SDK Platform Tools directory.
6. Configure Qt Creator or command-line builds to point at the Android SDK and NDK.

## Recommended Local Install Target

For this repository, the minimum practical Android setup is:

1. Qt 6.11 Android ABI:
   - `D:\tools\QT\6.11.0\android_arm64_v8a`
2. JDK:
   - JDK 21+
3. Android SDK:
   - a standard SDK root such as `C:\Users\<USER>\AppData\Local\Android\Sdk`
4. Android NDK:
   - `<SDK>\ndk\27.2.12479018`

Optional but useful:

1. `android_x86_64` Qt kit for emulator work
2. Android Emulator package
3. Google USB driver on Windows if physical-device deployment is needed

## Validation Sequence

Once the missing toolchain pieces are installed, validate in this order:

0. Run the repository readiness helper:

```powershell
.\scripts\check_android_readiness.ps1
```

If local script execution policy blocks direct invocation, use:

```powershell
C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/check_android_readiness.ps1
```

This script is read-only. It checks the local Qt-for-Android ABI, Android SDK/NDK package paths, `java`, `adb`, and the repository Android package template resources.

1. Confirm the Qt-for-Android ABI exists:

```powershell
Get-ChildItem D:\tools\QT\6.11.0
```

2. Confirm Java and Android tools:

```powershell
java -version
adb version
```

3. Confirm the required SDK/NDK packages exist:

```powershell
Get-ChildItem "$env:ANDROID_SDK_ROOT\platforms"
Get-ChildItem "$env:ANDROID_SDK_ROOT\build-tools"
Get-ChildItem "$env:ANDROID_SDK_ROOT\ndk"
```

4. Configure the Android build from command line using the guarded helper:

```powershell
C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/configure_android_mobile.ps1
```

The helper runs `scripts/check_android_readiness.ps1` first and stops without creating a half-configured build directory when required Android prerequisites are missing.

The underlying `qt-cmake` command is:

```powershell
D:\tools\QT\6.11.0\android_arm64_v8a\bin\qt-cmake.bat `
  -DANDROID_SDK_ROOT=$env:ANDROID_SDK_ROOT `
  -DANDROID_NDK_ROOT="$env:ANDROID_SDK_ROOT\ndk\27.2.12479018" `
  -DDRAWLINE_BUILD_MOBILE_SKELETON=ON `
  -S D:\Projects\QT6\EddyCurrent `
  -B D:\Projects\QT6\EddyCurrent\build\qt-android-arm64 `
  -GNinja
```

5. Build the mobile shell package using the guarded build helper:

```powershell
C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/build_android_mobile.ps1
```

The helper runs `scripts/check_android_readiness.ps1` first, verifies that the Android build directory already exists, confirms that `CMakeCache.txt` looks like an Android build configured with `DRAWLINE_BUILD_MOBILE_SKELETON=ON`, then builds the Qt Android package target. By default it builds the `apk` target. Use `-PackageTarget aab` or `-PackageTarget aar` if that package format is needed later.

The underlying CMake command is:

```powershell
D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build D:\Projects\QT6\EddyCurrent\build\qt-android-arm64 --target apk --parallel
```

6. Deploy and launch the APK on a connected Android device or emulator using the guarded deploy helper:

```powershell
C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/deploy_android_mobile.ps1
```

The helper runs `scripts/check_android_readiness.ps1` first, finds the latest APK under the Android build directory when `-ApkPath` is not supplied, checks `adb devices`, installs the APK with `adb install -r`, and then tries to launch the app. If more than one Android device is connected, pass `-DeviceSerial <serial>`. If package metadata cannot be detected from the APK, pass `-PackageName` and optionally `-ActivityName`.

7. After deployment, validate the tablet runtime workflow:
   - app launch
   - TCP live session startup
   - CSV import through `FileDialog`
   - `content://` import behavior
   - live recording/export path behavior

## Why No Android Preset Was Added Yet

No Android-specific `CMakePresets.json` entry was added in this slice because the current machine does not have a usable Qt-for-Android SDK, Android SDK/NDK, or `adb` installation to validate against.

Adding an unvalidated preset here would create repo noise without proving any real build path.

The next Android-oriented slice should happen only after the missing local prerequisites above are installed, at which point a concrete Android preset becomes worth adding and testing.
