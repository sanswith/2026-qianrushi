param(
    [string]$QtRoot = "D:\tools\QT\6.11.0",
    [string]$QtAndroidAbi = "android_arm64_v8a",
    [string]$BuildDir = "",
    [string]$Generator = "Ninja",
    [string]$RequiredAndroidPlatform = "android-36",
    [string]$RequiredBuildTools = "36.0.0",
    [string]$RequiredNdk = "27.2.12479018"
)

$ErrorActionPreference = "Stop"

function Get-AndroidSdkRoot {
    if (-not [string]::IsNullOrWhiteSpace($env:ANDROID_SDK_ROOT)) {
        return $env:ANDROID_SDK_ROOT
    }
    if (-not [string]::IsNullOrWhiteSpace($env:ANDROID_HOME)) {
        return $env:ANDROID_HOME
    }
    return ""
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $repoRoot "build\qt-android-arm64"
}

$readinessScript = Join-Path $PSScriptRoot "check_android_readiness.ps1"
if (-not (Test-Path -LiteralPath $readinessScript)) {
    Write-Error "Missing readiness helper: $readinessScript"
    exit 1
}

Write-Host "Running Android readiness gate..." -ForegroundColor Cyan
& $readinessScript `
    -QtRoot $QtRoot `
    -QtAndroidAbi $QtAndroidAbi `
    -RequiredAndroidPlatform $RequiredAndroidPlatform `
    -RequiredBuildTools $RequiredBuildTools `
    -RequiredNdk $RequiredNdk

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Android configure was not attempted because readiness checks failed." -ForegroundColor Yellow
    Write-Host "Install the missing Qt-for-Android, SDK/NDK, JDK, and adb prerequisites, then rerun this script." -ForegroundColor Yellow
    exit $LASTEXITCODE
}

$qtCMake = Join-Path (Join-Path $QtRoot $QtAndroidAbi) "bin\qt-cmake.bat"
$sdkRoot = Get-AndroidSdkRoot
$ndkRoot = if ([string]::IsNullOrWhiteSpace($env:ANDROID_NDK_ROOT)) {
    Join-Path $sdkRoot "ndk\$RequiredNdk"
} else {
    $env:ANDROID_NDK_ROOT
}

Write-Host ""
Write-Host "Configuring Android build directory:" -ForegroundColor Cyan
Write-Host "  Source: $repoRoot"
Write-Host "  Build:  $BuildDir"
Write-Host "  Qt:     $qtCMake"
Write-Host "  SDK:    $sdkRoot"
Write-Host "  NDK:    $ndkRoot"

& $qtCMake `
    -DANDROID_SDK_ROOT="$sdkRoot" `
    -DANDROID_NDK_ROOT="$ndkRoot" `
    -DDRAWLINE_BUILD_MOBILE_SKELETON=ON `
    -S "$repoRoot" `
    -B "$BuildDir" `
    -G "$Generator"

exit $LASTEXITCODE
