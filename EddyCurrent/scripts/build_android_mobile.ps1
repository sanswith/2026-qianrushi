param(
    [string]$QtRoot = "D:\tools\QT\6.11.0",
    [string]$QtAndroidAbi = "android_arm64_v8a",
    [string]$BuildDir = "",
    [ValidateSet("apk", "aab", "aar")]
    [string]$PackageTarget = "apk",
    [string]$CMakeExe = "D:\tools\QT\Tools\CMake_64\bin\cmake.exe",
    [int]$Parallel = 0,
    [string]$RequiredAndroidPlatform = "android-36",
    [string]$RequiredBuildTools = "36.0.0",
    [string]$RequiredNdk = "27.2.12479018"
)

$ErrorActionPreference = "Stop"

function Resolve-CMakeExe {
    param([string]$RequestedPath)

    if (-not [string]::IsNullOrWhiteSpace($RequestedPath) -and (Test-Path -LiteralPath $RequestedPath)) {
        return (Resolve-Path -LiteralPath $RequestedPath).Path
    }

    $cmakeCommand = Get-Command "cmake" -ErrorAction SilentlyContinue
    if ($cmakeCommand) {
        return $cmakeCommand.Source
    }

    throw "CMake was not found. Pass -CMakeExe or add cmake to PATH."
}

function Test-CacheMarker {
    param(
        [string]$CacheText,
        [string[]]$Markers
    )

    foreach ($marker in $Markers) {
        if ($CacheText -match [regex]::Escape($marker)) {
            return $true
        }
    }
    return $false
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
    Write-Host "Android package build was not attempted because readiness checks failed." -ForegroundColor Yellow
    Write-Host "Install the missing Android prerequisites, then rerun scripts/configure_android_mobile.ps1 before this build helper." -ForegroundColor Yellow
    exit $LASTEXITCODE
}

if (-not (Test-Path -LiteralPath $BuildDir)) {
    Write-Host ""
    Write-Host "Android build directory does not exist: $BuildDir" -ForegroundColor Yellow
    Write-Host "Run scripts/configure_android_mobile.ps1 first." -ForegroundColor Yellow
    exit 1
}

$cacheFile = Join-Path $BuildDir "CMakeCache.txt"
if (-not (Test-Path -LiteralPath $cacheFile)) {
    Write-Host ""
    Write-Host "Android build directory is not configured: $cacheFile is missing." -ForegroundColor Yellow
    Write-Host "Run scripts/configure_android_mobile.ps1 first." -ForegroundColor Yellow
    exit 1
}

$cacheText = Get-Content -Raw -LiteralPath $cacheFile
$androidMarkers = @(
    "CMAKE_SYSTEM_NAME:INTERNAL=Android",
    "CMAKE_SYSTEM_NAME:STRING=Android",
    "CMAKE_SYSTEM_NAME:UNINITIALIZED=Android",
    "ANDROID_PLATFORM:STRING=",
    "ANDROID_ABI:STRING=",
    "CMAKE_ANDROID_ARCH_ABI"
)

if (-not (Test-CacheMarker -CacheText $cacheText -Markers $androidMarkers)) {
    Write-Host ""
    Write-Host "Build directory does not look like an Android CMake build: $BuildDir" -ForegroundColor Yellow
    Write-Host "Refusing to build package target '$PackageTarget' from a non-Android directory." -ForegroundColor Yellow
    exit 1
}

if ($cacheText -notmatch "(?m)^DRAWLINE_BUILD_MOBILE_SKELETON:BOOL=ON$") {
    Write-Host ""
    Write-Host "Build directory was not configured with DRAWLINE_BUILD_MOBILE_SKELETON=ON: $BuildDir" -ForegroundColor Yellow
    Write-Host "Run scripts/configure_android_mobile.ps1 to configure the mobile Android shell." -ForegroundColor Yellow
    exit 1
}

$resolvedCMake = Resolve-CMakeExe $CMakeExe
$buildArgs = @("--build", $BuildDir, "--target", $PackageTarget)
if ($Parallel -gt 0) {
    $buildArgs += @("--parallel", $Parallel)
} else {
    $buildArgs += "--parallel"
}

Write-Host ""
Write-Host "Building Android package target:" -ForegroundColor Cyan
Write-Host "  Build:  $BuildDir"
Write-Host "  Target: $PackageTarget"
Write-Host "  CMake:  $resolvedCMake"

& $resolvedCMake @buildArgs
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$artifactPattern = switch ($PackageTarget) {
    "apk" { "*.apk" }
    "aab" { "*.aab" }
    "aar" { "*.aar" }
}

$artifacts = @(Get-ChildItem -Path $BuildDir -Recurse -Filter $artifactPattern -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 10)

Write-Host ""
if ($artifacts.Count -eq 0) {
    Write-Host "Build finished, but no $artifactPattern artifact was found under $BuildDir." -ForegroundColor Yellow
    Write-Host "Check the CMake and Gradle output above for the package location." -ForegroundColor Yellow
    exit 0
}

Write-Host "Android package artifact candidates:" -ForegroundColor Green
foreach ($artifact in $artifacts) {
    Write-Host " - $($artifact.FullName) ($($artifact.Length) bytes)"
}

exit 0
