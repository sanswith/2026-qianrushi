param(
    [string]$QtRoot = "D:\tools\QT\6.11.0",
    [string]$QtAndroidAbi = "android_arm64_v8a",
    [string]$RequiredAndroidPlatform = "android-36",
    [string]$RequiredBuildTools = "36.0.0",
    [string]$RequiredNdk = "27.2.12479018"
)

$ErrorActionPreference = "Continue"

function Test-PathStatus {
    param(
        [string]$Label,
        [string]$Path,
        [bool]$Required = $true
    )

    $exists = -not [string]::IsNullOrWhiteSpace($Path) -and (Test-Path -LiteralPath $Path)
    [pscustomobject]@{
        Area = "Path"
        Check = $Label
        Status = if ($exists) { "OK" } elseif ($Required) { "MISSING" } else { "WARN" }
        Detail = if ([string]::IsNullOrWhiteSpace($Path)) { "<empty>" } else { $Path }
    }
}

function Test-CommandStatus {
    param(
        [string]$Label,
        [string]$Command,
        [string[]]$Arguments = @()
    )

    $found = Get-Command $Command -ErrorAction SilentlyContinue
    if (-not $found) {
        return [pscustomobject]@{
            Area = "Tool"
            Check = $Label
            Status = "MISSING"
            Detail = "$Command is not on PATH"
        }
    }

    $detail = $found.Source
    try {
        if ($Arguments.Count -gt 0) {
            $output = & $Command @Arguments 2>&1 | Select-Object -First 1
            if ($output) {
                $detail = "$detail | $output"
            }
        }
    } catch {
        $detail = "$detail | version check failed: $($_.Exception.Message)"
    }

    [pscustomobject]@{
        Area = "Tool"
        Check = $Label
        Status = "OK"
        Detail = $detail
    }
}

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
$qtAndroidRoot = Join-Path $QtRoot $QtAndroidAbi
$qtCMake = Join-Path $qtAndroidRoot "bin\qt-cmake.bat"
$sdkRoot = Get-AndroidSdkRoot
$ndkRoot = if ([string]::IsNullOrWhiteSpace($env:ANDROID_NDK_ROOT)) {
    if ([string]::IsNullOrWhiteSpace($sdkRoot)) { "" } else { Join-Path $sdkRoot "ndk\$RequiredNdk" }
} else {
    $env:ANDROID_NDK_ROOT
}

$checks = @()
$checks += Test-PathStatus "Qt root" $QtRoot
$checks += Test-PathStatus "Qt Android ABI ($QtAndroidAbi)" $qtAndroidRoot
$checks += Test-PathStatus "Qt Android qt-cmake" $qtCMake
$checks += Test-PathStatus "ANDROID_SDK_ROOT/ANDROID_HOME" $sdkRoot
$checks += Test-PathStatus "Android platform $RequiredAndroidPlatform" $(if ($sdkRoot) { Join-Path $sdkRoot "platforms\$RequiredAndroidPlatform" } else { "" })
$checks += Test-PathStatus "Android build-tools $RequiredBuildTools" $(if ($sdkRoot) { Join-Path $sdkRoot "build-tools\$RequiredBuildTools" } else { "" })
$checks += Test-PathStatus "Android NDK $RequiredNdk" $ndkRoot
$checks += Test-PathStatus "mobile Android manifest" (Join-Path $repoRoot "mobile\android\AndroidManifest.xml")
$checks += Test-PathStatus "mobile Android launcher icon" (Join-Path $repoRoot "mobile\android\res\drawable\icon.xml")
$checks += Test-PathStatus "mobile Android provider paths" (Join-Path $repoRoot "mobile\android\res\xml\qtprovider_paths.xml")
$checks += Test-CommandStatus "java" "java" @("-version")
$checks += Test-CommandStatus "adb" "adb" @("version")

$checks | Format-Table -AutoSize

$missing = @($checks | Where-Object { $_.Status -eq "MISSING" })
$warnings = @($checks | Where-Object { $_.Status -eq "WARN" })

Write-Host ""
if ($missing.Count -eq 0 -and $warnings.Count -eq 0) {
    Write-Host "Android readiness check passed. You can try the qt-cmake configure command from docs/android-mobile-readiness.md." -ForegroundColor Green
    exit 0
}

Write-Host "Android readiness check is incomplete." -ForegroundColor Yellow
if ($missing.Count -gt 0) {
    Write-Host "Missing required items:" -ForegroundColor Yellow
    foreach ($item in $missing) {
        Write-Host " - $($item.Check): $($item.Detail)" -ForegroundColor Yellow
    }
}
if ($warnings.Count -gt 0) {
    Write-Host "Warnings:" -ForegroundColor Yellow
    foreach ($item in $warnings) {
        Write-Host " - $($item.Check): $($item.Detail)" -ForegroundColor Yellow
    }
}

Write-Host ""
Write-Host "See docs/android-mobile-readiness.md for the expected Qt 6.11 Android SDK, NDK, JDK, and adb setup." -ForegroundColor Yellow
exit 1
