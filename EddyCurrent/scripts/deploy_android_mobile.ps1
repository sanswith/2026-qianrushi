param(
    [string]$QtRoot = "D:\tools\QT\6.11.0",
    [string]$QtAndroidAbi = "android_arm64_v8a",
    [string]$BuildDir = "",
    [string]$ApkPath = "",
    [string]$PackageName = "",
    [string]$ActivityName = "",
    [string]$DeviceSerial = "",
    [switch]$AllowDowngrade,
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

function Resolve-AdbCommand {
    $adbCommand = Get-Command "adb" -ErrorAction SilentlyContinue
    if ($adbCommand) {
        return $adbCommand.Source
    }

    $sdkRoot = Get-AndroidSdkRoot
    if (-not [string]::IsNullOrWhiteSpace($sdkRoot)) {
        $candidate = Join-Path $sdkRoot "platform-tools\adb.exe"
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw "adb was not found. Add Android Platform Tools to PATH or set ANDROID_SDK_ROOT."
}

function Resolve-AaptCommand {
    param(
        [string]$SdkRoot,
        [string]$BuildToolsVersion
    )

    if (-not [string]::IsNullOrWhiteSpace($SdkRoot)) {
        foreach ($name in @("aapt.exe", "aapt2.exe")) {
            $candidate = Join-Path $SdkRoot "build-tools\$BuildToolsVersion\$name"
            if (Test-Path -LiteralPath $candidate) {
                return $candidate
            }
        }
    }

    foreach ($name in @("aapt", "aapt2")) {
        $command = Get-Command $name -ErrorAction SilentlyContinue
        if ($command) {
            return $command.Source
        }
    }

    return ""
}

function Get-LatestApk {
    param([string]$SearchRoot)

    if (-not (Test-Path -LiteralPath $SearchRoot)) {
        return ""
    }

    $apks = @(Get-ChildItem -Path $SearchRoot -Recurse -Filter "*.apk" -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending |
        Select-Object -First 1)

    if ($apks.Count -eq 0) {
        return ""
    }
    return $apks[0].FullName
}

function Read-ApkMetadata {
    param(
        [string]$AaptCommand,
        [string]$ResolvedApkPath
    )

    $metadata = [pscustomobject]@{
        PackageName = ""
        ActivityName = ""
    }

    if ([string]::IsNullOrWhiteSpace($AaptCommand) -or -not (Test-Path -LiteralPath $AaptCommand)) {
        return $metadata
    }

    try {
        $badging = & $AaptCommand dump badging $ResolvedApkPath 2>$null
    } catch {
        return $metadata
    }

    foreach ($line in $badging) {
        if ([string]::IsNullOrWhiteSpace($metadata.PackageName) -and $line -match "package: name='([^']+)'") {
            $metadata.PackageName = $Matches[1]
        }
        if ([string]::IsNullOrWhiteSpace($metadata.ActivityName) -and $line -match "launchable-activity: name='([^']+)'") {
            $metadata.ActivityName = $Matches[1]
        }
    }

    return $metadata
}

function Get-ConnectedDeviceSerial {
    param(
        [string]$AdbCommand,
        [string]$RequestedSerial
    )

    $devicesOutput = & $AdbCommand devices
    $devices = @()
    foreach ($line in $devicesOutput) {
        if ($line -match "^([^\s]+)\s+device$") {
            $devices += $Matches[1]
        }
    }

    if (-not [string]::IsNullOrWhiteSpace($RequestedSerial)) {
        if ($devices -contains $RequestedSerial) {
            return $RequestedSerial
        }
        throw "Requested Android device is not connected or authorized: $RequestedSerial"
    }

    if ($devices.Count -eq 0) {
        throw "No authorized Android device was found by adb. Connect a device or start an emulator, then confirm 'adb devices' shows status 'device'."
    }

    if ($devices.Count -gt 1) {
        throw "Multiple Android devices are connected. Re-run with -DeviceSerial. Devices: $($devices -join ', ')"
    }

    return $devices[0]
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
    Write-Host "Android deploy was not attempted because readiness checks failed." -ForegroundColor Yellow
    Write-Host "Install the missing Android prerequisites, then configure and build the APK before deploying." -ForegroundColor Yellow
    exit $LASTEXITCODE
}

if ([string]::IsNullOrWhiteSpace($ApkPath)) {
    $ApkPath = Get-LatestApk $BuildDir
}

if ([string]::IsNullOrWhiteSpace($ApkPath) -or -not (Test-Path -LiteralPath $ApkPath)) {
    Write-Host ""
    Write-Host "No APK was found to deploy." -ForegroundColor Yellow
    Write-Host "Run scripts/build_android_mobile.ps1 first, or pass -ApkPath with an explicit APK file." -ForegroundColor Yellow
    exit 1
}

$resolvedApkPath = (Resolve-Path -LiteralPath $ApkPath).Path
$adb = Resolve-AdbCommand
$device = Get-ConnectedDeviceSerial -AdbCommand $adb -RequestedSerial $DeviceSerial
$sdkRoot = Get-AndroidSdkRoot
$aapt = Resolve-AaptCommand -SdkRoot $sdkRoot -BuildToolsVersion $RequiredBuildTools
$metadata = Read-ApkMetadata -AaptCommand $aapt -ResolvedApkPath $resolvedApkPath

if ([string]::IsNullOrWhiteSpace($PackageName)) {
    $PackageName = $metadata.PackageName
}
if ([string]::IsNullOrWhiteSpace($ActivityName)) {
    $ActivityName = $metadata.ActivityName
}

Write-Host ""
Write-Host "Deploying Android APK:" -ForegroundColor Cyan
Write-Host "  APK:    $resolvedApkPath"
Write-Host "  Device: $device"
if (-not [string]::IsNullOrWhiteSpace($PackageName)) {
    Write-Host "  Package: $PackageName"
}
if (-not [string]::IsNullOrWhiteSpace($ActivityName)) {
    Write-Host "  Activity: $ActivityName"
}

$installArgs = @("-s", $device, "install", "-r")
if ($AllowDowngrade) {
    $installArgs += "-d"
}
$installArgs += $resolvedApkPath

& $adb @installArgs
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if ([string]::IsNullOrWhiteSpace($PackageName)) {
    Write-Host ""
    Write-Host "APK installed, but package name could not be detected. Pass -PackageName to launch automatically." -ForegroundColor Yellow
    exit 0
}

Write-Host ""
Write-Host "Launching installed app..." -ForegroundColor Cyan
if (-not [string]::IsNullOrWhiteSpace($ActivityName)) {
    & $adb -s $device shell am start -n "$PackageName/$ActivityName"
} else {
    & $adb -s $device shell monkey -p $PackageName -c android.intent.category.LAUNCHER 1
}

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host ""
Write-Host "Android deploy and launch command completed." -ForegroundColor Green
exit 0
