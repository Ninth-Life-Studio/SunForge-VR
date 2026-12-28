# Build a self-contained PICO test APK. No device install or distribution signing.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$EngineRoot,
    [string]$AndroidHome = $env:ANDROID_HOME,
    [string]$JavaHome = $env:JAVA_HOME,
    [string]$ArchiveDirectory,
    [switch]$MeshPreview,
    [switch]$GoldPreview,
    [switch]$GatePreview,
    [switch]$SkipEditorBuild
)
$ErrorActionPreference = 'Stop'
if (($MeshPreview -and $GoldPreview) -or ($GatePreview -and ($MeshPreview -or $GoldPreview))) {
    throw 'Choose only one of -MeshPreview, -GoldPreview or -GatePreview.'
}
$projectDir = Split-Path -Parent $PSScriptRoot
$project = Join-Path $projectDir 'SunForgeVR.uproject'
$batch = Join-Path $EngineRoot 'Engine\Build\BatchFiles'
if (!$AndroidHome) { $AndroidHome = $env:ANDROID_SDK_ROOT }
if (!$AndroidHome -or !$JavaHome) { throw 'Supply -AndroidHome and -JavaHome or set ANDROID_HOME and JAVA_HOME.' }
if (!$ArchiveDirectory) {
    $leaf = if ($GatePreview) { 'GatePreview-v08' } elseif ($GoldPreview) { 'GoldPreview-v02' }
        elseif ($MeshPreview) { 'MeshPreview-v01' } else { 'Reality-v18' }
    $ArchiveDirectory = Join-Path (Split-Path -Parent $projectDir) "Builds\SunForgeVR\$leaf"
}
# UE 5.9 passes the final NDK path component to Gradle as the NDK version.
$ndk = Join-Path $AndroidHome 'ndk\27.2.12479018'
$apkTools = Join-Path $AndroidHome 'build-tools\36.0.0'
$requiredFiles = @("$batch\Build.bat", "$batch\RunUAT.bat", "$JavaHome\bin\java.exe",
    "$ndk\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-strip.exe", "$apkTools\apksigner.bat",
    "$AndroidHome\platforms\android-36\android.jar")
$cookOptions = @()
$mainGame = !($MeshPreview -or $GoldPreview -or $GatePreview)
if ($mainGame -or $GatePreview) {
    # Runtime loads do not create map references. Share the gate assets but
    # keep the voice audition and the inspection map out of the main game.
    $gateAssets = @(
        'Art/BP_Reality_Gate_01','Art/Materials/M_GateDawn','Art/Materials/M_GateStone',
        'Art/Meshes/SM_GateDragonColumn','Art/Meshes/SM_GateDragonColumn_Far','Art/Materials/M_GateDragonColumn',
        'Art/Meshes/SM_GateDragon','Art/Meshes/SM_GateDragon_Far',
        'Art/Materials/M_GateEmber','Art/Materials/M_GateResponse','Art/Materials/M_GateCloud',
        'Art/Materials/M_GateSpill','Art/Materials/M_GateFrame','Art/Materials/M_GateDust','Art/Materials/M_GateVeil',
        'Audio/SW_GateApproach','Audio/SW_GateKnock','Audio/SW_GateRumble',
        'Audio/SW_GateVisitor','Audio/SW_GateMusic'
    )
    if ($GatePreview) { $gateAssets += 'Audio/SW_GateGuide' }
    $gatePackages = foreach ($item in $gateAssets) {
        $asset = "SunForgeVR/Scenes/Reality/$item"
        $requiredFiles += "$projectDir/Content/$asset.uasset"
        "/Game/$asset"
    }
    if ($mainGame) {
        $requiredFiles += "$EngineRoot/Engine/Content/MapTemplates/Sky/DaylightAmbientCubemap.uasset"
        $gatePackages += '/Engine/MapTemplates/Sky/DaylightAmbientCubemap'
    }
    $cookOptions = @("-AdditionalCookerOptions=-Package=$($gatePackages -join '+')")
}
if ($GatePreview) {
    $gateMap = 'SunForgeVR/Scenes/Reality/Maps/L_GatePreview'
    $requiredFiles += "$projectDir/Content/$gateMap.umap"
    $maps = "/Game/$gateMap"
} else {
    $maps = '/Game/SunForgeVR/Maps/L_Opening+/Game/SunForgeVR/Maps/L_Startup'
    $requiredFiles += @("$projectDir\Content\Movies\SunForgeVR\Opening.mp4",
        "$projectDir\Content\SunForgeVR\Scenes\Reality\Audio\SW_UI_Glow.uasset",
        "$projectDir\Content\SunForgeVR\Scenes\Reality\Audio\SW_UI_Cinders.uasset",
        "$projectDir\Content\SunForgeVR\Scenes\Reality\UI\Location.sfr")
}
foreach ($file in $requiredFiles) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing required file: $file" }
}
if (!(Select-String -Path "$ndk\source.properties" -Pattern '^Pkg\.Revision\s*=\s*27\.2\.12479018\s*$' -Quiet)) {
    throw 'Unexpected NDK revision. Expected r27c (27.2.12479018).'
}

if ($GoldPreview) {
    # UE 5.9 CookCommandlet accepts + separated long package names via -Package.
    # Forward these only for this invocation, without changing the project's Game.ini.
    $folder = 'SunForgeVR/Shared/VFX/GoldFlow'
    $goldPackages = foreach ($asset in @('BP_GoldFlow','M_GoldFlow','DA_CloudScroll','DA_SolarPlumes')) {
        $source = Join-Path $projectDir "Content/$folder/$asset.uasset"
        if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing gold preview asset: $source" }
        "/Game/$folder/$asset"
    }
    $cookOptions = @("-AdditionalCookerOptions=-Package=$($goldPackages -join '+')")
}

$oldEnv = @{}
$previewConfig = Join-Path $projectDir 'Config\Android\AndroidEngine.ini'
$previewConfigCreated = $false
$gameConfig = Join-Path $projectDir 'Config\Android\AndroidGame.ini'
$gameConfigCreated = $false
foreach ($name in @('ANDROID_HOME','ANDROID_SDK_ROOT','NDKROOT','ANDROID_NDK_ROOT','JAVA_HOME','PATH','NO_PROXY','HTTP_PROXY')) {
    $oldEnv[$name] = [Environment]::GetEnvironmentVariable($name, 'Process')
}
try {
    if ($MeshPreview -or $GoldPreview -or $GatePreview) {
        $templateName = if ($GatePreview) { 'GatePreviewEngine.ini' }
            elseif ($GoldPreview) { 'GoldPreviewEngine.ini' } else { 'MeshPreviewEngine.ini' }
        $template = Join-Path $PSScriptRoot "Reality\$templateName"
        New-Item -ItemType Directory -Path (Split-Path -Parent $previewConfig) -Force | Out-Null
        [IO.File]::Copy($template, $previewConfig, $false)
        $previewConfigCreated = $true
        if ($GatePreview) {
            [IO.File]::Copy((Join-Path $PSScriptRoot 'Reality\GatePreviewGame.ini'), $gameConfig, $false)
            $gameConfigCreated = $true
        }
    }
    $env:ANDROID_HOME = $AndroidHome
    $env:ANDROID_SDK_ROOT = $AndroidHome
    $env:NDKROOT = $ndk
    $env:ANDROID_NDK_ROOT = $ndk
    $env:JAVA_HOME = $JavaHome
    $env:Path = "$JavaHome\bin;$env:Path"
    # AutomationTool connects directly to the local Zen server, even on a proxied desktop.
    $settings = Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Internet Settings' -ErrorAction SilentlyContinue
    if (!$env:HTTP_PROXY -and $settings.ProxyEnable -and $settings.ProxyServer -match '^(http://)?127\.0\.0\.1:\d+$') {
        $env:HTTP_PROXY = 'http://' + ($settings.ProxyServer -replace '^http://','')
    }
    $env:NO_PROXY = (@($env:NO_PROXY,'localhost','127.0.0.1','::1','[::1]') -ne '') -join ','
    if (!$SkipEditorBuild) {
        & "$batch\Build.bat" SunForgeVREditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
        if ($LASTEXITCODE -ne 0) { throw 'Editor build failed.' }
    }
    $report = Join-Path $projectDir 'Saved\Logs\PicoShipping.log'
    New-Item -Path (Split-Path -Parent $report) -ItemType Directory -Force | Out-Null
    & "$batch\RunUAT.bat" -WaitForUATMutex BuildCookRun "-project=$project" -nop4 -platform=Android -cookflavor=ASTC -clientconfig=Shipping -compressed `
        -build -UbtArgs=-WaitMutex -cook "-map=$maps" @cookOptions `
        -stage -pak -iostore -package -archive "-archivedirectory=$ArchiveDirectory" `
        -nocompileeditor -unattended -utf8output -nodebuginfo -nocrashreporter 2>&1 | Tee-Object -FilePath $report
    if ($LASTEXITCODE -ne 0) { throw "Android build failed. See $report" }
    if (Select-String -LiteralPath $report -Pattern 'Unable to strip|CXX1103' -Quiet) {
        throw "Native symbols may be present. Check NDK version and $report"
    }
    $apk = Join-Path $ArchiveDirectory 'Android_ASTC\SunForgeVR-Android-Shipping-arm64.apk'
    & "$apkTools\apksigner.bat" verify $apk
    if ($LASTEXITCODE -ne 0) { throw "APK signature verification failed: $apk" }
    $packageName = if ($GatePreview) { 'com.NinthLifeStudio.SunForgeGate' }
        elseif ($GoldPreview) { 'com.NinthLifeStudio.SunForgeGold' }
        elseif ($MeshPreview) { 'com.NinthLifeStudio.SunForgeMesh' } else { 'com.NinthLifeStudio.SunForgeVR' }
    if ((& "$apkTools\aapt.exe" dump badging $apk | Select-Object -First 1) -notlike "*name='$packageName'*") {
        throw "Unexpected application ID. Expected $packageName."
    }
    Get-Item -LiteralPath $apk | Select-Object FullName,Length
}
finally {
    if ($gameConfigCreated) { Remove-Item -LiteralPath $gameConfig }
    if ($previewConfigCreated) { Remove-Item -LiteralPath $previewConfig }
    foreach ($name in $oldEnv.Keys) {
        [Environment]::SetEnvironmentVariable($name,$oldEnv[$name],'Process')
    }
}
