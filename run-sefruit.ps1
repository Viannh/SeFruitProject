<#
.SYNOPSIS
    SeFruitProject — High-Performance 6GB VRAM Launcher & GPU Telemetry Runner
    Plug-and-play: auto-detects/prompts game folder on first run, auto-downloads
    official verified runtimes (D3D12, DLSS, FSR, SDL3, DLSS INT8), applies NVIDIA
    shader heap profile, cleans background VRAM hogs, and launches SeFruitProject.exe.
#>
param(
    [switch]$SkipCleanup,
    [switch]$ReconfigureGamePath,
    [switch]$ForcePreload,
    [int]$AutoTestSeconds = 0,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$utf8NoBom = New-Object System.Text.UTF8Encoding $false

$root       = $PSScriptRoot
$engineExe  = Join-Path $root 'SeFruitProject.exe'
$gameCfg    = Join-Path $root 'game-path.txt'
$nvFlagFile = Join-Path $root '.nvprofile-applied'

if (-not (Test-Path $engineExe)) {
    throw "SeFruitProject.exe not found at $engineExe"
}

function Resolve-GameDirectory {
    if (-not $ReconfigureGamePath -and (Test-Path $gameCfg)) {
        $saved = (Get-Content -LiteralPath $gameCfg -Raw -ErrorAction SilentlyContinue).Trim().Trim('"')
        if ($saved -and (Test-Path (Join-Path $saved 'game_scarlett_master.exe'))) {
            return $saved
        }
    }
    foreach ($candidate in @(
        (Join-Path $root 'Game'),
        (Join-Path (Split-Path $root -Parent) 'Game')
    )) {
        if (Test-Path (Join-Path $candidate 'game_scarlett_master.exe')) {
            [System.IO.File]::WriteAllText($gameCfg, $candidate, $utf8NoBom)
            return $candidate
        }
    }
    Write-Host '====================================================================' -ForegroundColor Yellow
    Write-Host ' SeFruitProject — First-Time Game Folder Setup' -ForegroundColor Yellow
    Write-Host '====================================================================' -ForegroundColor Yellow
    Write-Host 'Enter the full path to your game folder containing game_scarlett_master.exe'
    Write-Host '(Example: D:\Games\GTA6\Game)' -ForegroundColor DarkGray
    while ($true) {
        $inputPath = (Read-Host 'Game Folder Path').Trim().Trim('"')
        if ($inputPath -and (Test-Path (Join-Path $inputPath 'game_scarlett_master.exe'))) {
            [System.IO.File]::WriteAllText($gameCfg, $inputPath, $utf8NoBom)
            Write-Host "Saved game path to game-path.txt: $inputPath" -ForegroundColor Green
            return $inputPath
        }
        Write-Host "Could not find game_scarlett_master.exe inside '$inputPath'. Please try again." -ForegroundColor Red
    }
}

function Ensure-OfficialRuntimes {
    param([string]$GpuVendor = 'nvidia')
    $required = @(
        (Join-Path $root 'D3D12\D3D12Core.dll'),
        (Join-Path $root 'dlss\nvngx_dlss.dll'),
        (Join-Path $root 'fsr\amd_fidelityfx_loader_dx12.dll'),
        (Join-Path $root 'xess\libxess.dll'),
        (Join-Path $root 'xess\libxess_fg.dll'),
        (Join-Path $root 'xess\libxell.dll'),
        (Join-Path $root 'SDL3.dll')
    )
    $components = @('D3D12', 'DLSS', 'FSR', 'XeSS', 'SDL3')
    if ($GpuVendor -eq 'nvidia') {
        $required += (Join-Path $root 'dlss-int8\dlssg_sm86.dll')
        $components += 'DLSSINT8'
    }
    $missing = @($required | Where-Object { -not (Test-Path -LiteralPath $_) })
    if ($missing.Count -eq 0) { return }

    Write-Host "`nFirst-time setup: downloading official SHA-256 verified runtimes ($($components -join ', '))..." -ForegroundColor Cyan
    $dlScript = Join-Path $root 'scripts\get-runtimes.ps1'
    if (-not (Test-Path $dlScript)) {
        throw "Missing runtime downloader script: $dlScript"
    }
    & $dlScript -Destination $root -Components $components
}

function Ensure-NvidiaProfile {
    param([string]$GpuVendor = 'nvidia')
    if ($GpuVendor -ne 'nvidia') { return }
    if (Test-Path $nvFlagFile) { return }
    try {
        Write-Host 'Applying NVIDIA Driver Shader Heap profile for SeFruitProject.exe...' -ForegroundColor DarkCyan
        & $engineExe nvprofile 2>&1 | Out-Null
        [System.IO.File]::WriteAllText($nvFlagFile, (Get-Date -Format 'o'), $utf8NoBom)
    } catch {
        Write-Host "Note: nvprofile skipped ($($_.Exception.Message))" -ForegroundColor DarkGray
    }
}

function Get-GpuHardwareInfo {
    $name = 'Unknown GPU'
    $vendor = 'other'
    $vramMiB = 0

    try {
        $gpus = @(Get-CimInstance -ClassName Win32_VideoController -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -and $_.Name -notmatch 'Microsoft Basic|Parsec|Virtual|Meta|Citrix|RDP' })
        if ($gpus.Count -gt 0) {
            # Prefer discrete GPUs (NVIDIA -> AMD Radeon RX/discrete -> Intel Arc -> highest VRAM)
            $ranked = $gpus | Sort-Object -Descending -Property @(
                @{ Expression = {
                    $n = $_.Name
                    if ($n -match 'NVIDIA|GeForce|RTX|GTX') { 400 }
                    elseif ($n -match 'Radeon RX|Radeon PRO|AMD Radeon\(TM\) RX') { 350 }
                    elseif ($n -match 'Intel.*Arc') { 300 }
                    elseif ($n -match 'AMD|Radeon') { 200 }
                    elseif ($n -match 'Intel') { 100 }
                    else { 50 }
                }},
                @{ Expression = { [uint64]($_.AdapterRAM) } }
            )
            $best = $ranked | Select-Object -First 1
            $name = [string]$best.Name
            if ($name -match 'NVIDIA|GeForce|RTX|GTX') { $vendor = 'nvidia' }
            elseif ($name -match 'AMD|Radeon') { $vendor = 'amd' }
            elseif ($name -match 'Intel') { $vendor = 'intel' }
            if ($best.AdapterRAM -gt 0) {
                $vramMiB = [int][math]::Round(([double]$best.AdapterRAM) / 1MB)
            }
        }
    } catch {}

    # Exact 64-bit VRAM detection (WMI AdapterRAM caps at uint32 4095 MB)
    if ($vendor -eq 'nvidia') {
        $cmd = Get-Command 'nvidia-smi' -ErrorAction SilentlyContinue
        if ($cmd) {
            try {
                $out = & $cmd.Source --query-gpu=memory.total --format=csv,noheader,nounits 2>$null
                $val = 0
                if ($out -and [int]::TryParse(($out | Select-Object -First 1).Trim(), [ref]$val) -and $val -gt 0) {
                    $vramMiB = $val
                }
            } catch {}
        }
    } else {
        try {
            $regBase = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
            foreach ($sub in (Get-ChildItem -LiteralPath $regBase -ErrorAction SilentlyContinue)) {
                $props = Get-ItemProperty -LiteralPath $sub.PSPath -ErrorAction SilentlyContinue
                if (-not $props) { continue }
                $desc = [string]$props.DriverDesc
                $qw = $props.'HardwareInformation.qwMemorySize'
                if ($desc -and $qw -and ([uint64]$qw -gt 0)) {
                    if ($desc -eq $name -or ($vendor -eq 'amd' -and $desc -match 'Radeon') -or ($vendor -eq 'intel' -and $desc -match 'Arc|Intel')) {
                        $mb = [int][math]::Round(([double][uint64]$qw) / 1MB)
                        if ($mb -gt $vramMiB) { $vramMiB = $mb }
                    }
                }
            }
        } catch {}
    }

    if ($vramMiB -le 0) { $vramMiB = 6144 }
    return @{
        Name    = $name
        Vendor  = $vendor
        VramMiB = $vramMiB
    }
}

function Set-IniSectionKey {
    param([string]$IniPath, [string]$Section, [string]$Key, [string]$Value)
    if (-not (Test-Path -LiteralPath $IniPath)) { return }
    try {
        $text = [System.IO.File]::ReadAllText($IniPath)
        $pattern = "(?m)^\s*" + [regex]::Escape($Key) + "\s*=.*$"
        if ([regex]::IsMatch($text, $pattern)) {
            $updated = [regex]::Replace($text, $pattern, "$Key = $Value")
        } else {
            $secPat = "(?m)^(\[" + [regex]::Escape($Section) + "\]\s*)$"
            if ([regex]::IsMatch($text, $secPat)) {
                $updated = [regex]::Replace($text, $secPat, "`$1`r`n$Key = $Value", 1)
            } else {
                return
            }
        }
        if ($updated -ne $text) {
            [System.IO.File]::WriteAllText($IniPath, $updated, $utf8NoBom)
        }
    } catch {}
}

function Get-GpuFreeVramMiB {
    $cmd = Get-Command 'nvidia-smi' -ErrorAction SilentlyContinue
    if (-not $cmd) { return $null }
    try {
        $out = & $cmd.Source --query-gpu=memory.free --format=csv,noheader,nounits 2>$null
        $val = 0
        if ($out -and [int]::TryParse(($out | Select-Object -First 1).Trim(), [ref]$val)) {
            return $val
        }
    } catch {}
    return $null
}

function Close-BackgroundInterference {
    $protected = @(
        'powershell', 'pwsh', 'cmd', 'conhost', 'WindowsTerminal', 'explorer', 'dwm',
        'NVDisplay.Container', 'System', 'Registry', 'smss', 'csrss', 'wininit', 'services', 'lsass', 'svchost'
    )
    $allowClose = @(
        'msedge', 'firefox', 'brave', 'opera', 'vivaldi',
        'MuMuNxMain', 'MuMuVMMHeadless', 'MuMuPlayer', 'CefViewWing', 'LDPlayer', 'dnmultiplayerex',
        'steam', 'steamwebhelper', 'EpicGamesLauncher', 'Battle.net', 'EADesktop',
        'Overwolf', 'DS4Windows', 'Discord', 'Spotify',
        'RadeonSoftware', 'AMDRSServ', 'AMDRSSrcExt'
    )

    $vramBefore = Get-GpuFreeVramMiB
    $targets = Get-Process -ErrorAction SilentlyContinue | Where-Object {
        $n = $_.ProcessName
        ($allowClose -contains $n) -and ($protected -notcontains $n)
    }
    if (-not $targets -or @($targets).Count -eq 0) {
        Write-Host "Background cleanup: no interfering apps running (Free VRAM: $vramBefore MiB)." -ForegroundColor DarkGray
        return
    }

    $closedSummary = @{}
    foreach ($proc in $targets) {
        if (-not $closedSummary.ContainsKey($proc.ProcessName)) { $closedSummary[$proc.ProcessName] = 0 }
        $closedSummary[$proc.ProcessName] += 1
        if ($proc.MainWindowHandle -ne [IntPtr]::Zero) {
            try { $null = $proc.CloseMainWindow() } catch {}
        }
    }
    Start-Sleep -Milliseconds 1500
    foreach ($proc in $targets) {
        try { if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue } } catch {}
    }
    Start-Sleep -Milliseconds 1200
    $vramAfter = Get-GpuFreeVramMiB
    $freedVram = if ($null -ne $vramBefore -and $null -ne $vramAfter) { $vramAfter - $vramBefore } else { 0 }
    $closedList = ($closedSummary.GetEnumerator() | Sort-Object Name | ForEach-Object { "$($_.Key) ($($_.Value))" }) -join ', '
    Write-Host "Background cleanup closed: $closedList (Free VRAM: $vramBefore -> $vramAfter MiB, delta +$freedVram MiB)" -ForegroundColor Yellow
}

$gameDir = Resolve-GameDirectory
$title   = Join-Path $gameDir 'game_scarlett_master.exe'
$gpuInfo = Get-GpuHardwareInfo
$gpuVendor   = $gpuInfo.Vendor
$gpuName     = $gpuInfo.Name
$vramTotalMiB = $gpuInfo.VramMiB

if (-not $DryRun) {
    Ensure-OfficialRuntimes -GpuVendor $gpuVendor
    Ensure-NvidiaProfile -GpuVendor $gpuVendor
}

$cacheDir    = Join-Path $root 'cache'
$dataDir     = Join-Path $root 'data'
$titleData   = Join-Path $dataDir '7952987A'
$logsDir     = Join-Path $root 'logs'
$runsDir     = Join-Path $root 'runs'
$controlsIni = Join-Path $root 'controls.ini'
New-Item -ItemType Directory -Force -Path $cacheDir, $titleData, $logsDir, $runsDir | Out-Null

# Load optional launcher-settings.json (written by SeFruitLauncher.exe)
$launcherCfgPath = Join-Path $root 'launcher-settings.json'
$lcfg = @{
    preset          = 'balanced'
    console         = 'series-s'
    resolution      = '1664x936'
    upscaler        = 'dlss'
    upscaler_mode   = 'performance'
    dlss_int8       = 'm-perf'
    dlss_preset     = 'default'
    frame_gen       = '2x'
    frame_generator = 'xess'
    frame_rate      = '60'
    display_mode    = 'borderless'
    crowd_density   = '25%'
    traffic_density = '25%'
    engine_boost       = $true
    frame_warp         = $false
    ds_triggers        = $false
    ds_speaker         = $true
    high_priority      = $true
    rain_fix           = $true
    residency_priority = $true
    pipeline_grace     = $true
    ram_trim           = $true
    audio_device_ms    = '40'
    prompts            = 'playstation'
    perf_overlay       = 'simple'
    skip_cleanup       = $false
}
$boolKeys = @('engine_boost', 'frame_warp', 'ds_triggers', 'ds_speaker', 'high_priority', 'rain_fix', 'residency_priority', 'pipeline_grace', 'ram_trim', 'skip_cleanup')
$hasLauncherCfg = Test-Path -LiteralPath $launcherCfgPath
if ($hasLauncherCfg) {
    try {
        $parsed = Get-Content -LiteralPath $launcherCfgPath -Raw | ConvertFrom-Json
        foreach ($k in @($lcfg.Keys)) {
            $val = $parsed.$k
            if ($null -eq $val) { continue }
            if ($boolKeys -contains $k) {
                $lcfg[$k] = [System.Convert]::ToBoolean($val)
            } elseif (-not [string]::IsNullOrWhiteSpace([string]$val)) {
                $lcfg[$k] = [string]$val
            }
        }
    } catch {
        Write-Host "Note: could not parse launcher-settings.json, using defaults ($($_.Exception.Message))" -ForegroundColor DarkYellow
    }
}

# Vendor-aware upscaler auto-routing (AMD Radeon -> FSR 3.1.6, Intel Arc -> XeSS 3.0.2)
$settingsIniPath = Join-Path $titleData 'settings.ini'
if ($gpuVendor -ne 'nvidia') {
    if ($lcfg.upscaler -eq 'dlss') {
        $lcfg.upscaler = if ($gpuVendor -eq 'intel') { 'xess' } else { 'fsr' }
        if (-not $DryRun) {
            Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'upscaler' -Value $lcfg.upscaler
        }
    }
    $lcfg.frame_warp = $false
}

# Hardware-aware zero-visual-loss budget, VRAM tier & streaming auto-scaling
$cpuThreads = [Environment]::ProcessorCount
if ($vramTotalMiB -gt 10752) {
    $vramTier = '12GB+ HIGH'
    $streamBudget = '6000'; $cardBudget = '9500'; $keptMipsMb = '320'
    $vramGuardAggr = '0'
} elseif ($vramTotalMiB -gt 6656) {
    $vramTier = '8GB+ BALANCED-HIGH'
    $streamBudget = '4500'; $cardBudget = '6500'; $keptMipsMb = '192'
    $vramGuardAggr = '0'
} else {
    $vramTier = '6GB SMART-TRIM'
    if ($lcfg.resolution -eq '1920x1080') {
        $streamBudget = '1400'; $cardBudget = '3400'; $keptMipsMb = '16'
    } else {
        $streamBudget = '2200'; $cardBudget = '4000'; $keptMipsMb = '32'
    }
    $vramGuardAggr = '1'
}
$inWorldWorkers = if ($cpuThreads -ge 16) { '2' } else { '1' }

# Auto-apply VRAM tier texture/LOD upgrades on 8GB+ GPUs if user hasn't customized via launcher yet
$autoPresetFlag = Join-Path $root '.hw-autopreset-applied'
if (-not $DryRun -and -not $hasLauncherCfg -and -not (Test-Path -LiteralPath $autoPresetFlag)) {
    if ($vramTotalMiB -gt 6656) {
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'texture_detail' -Value 'full'
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'untested' -Key 'lod_scale' -Value '1'
        if ($vramTotalMiB -gt 10752) {
            Set-IniSectionKey -IniPath $settingsIniPath -Section 'untested' -Key 'reflection_quality' -Value 'high'
            Set-IniSectionKey -IniPath $settingsIniPath -Section 'untested' -Key 'vehicle_max_texture_quality' -Value 'high'
        }
    }
    [System.IO.File]::WriteAllText($autoPresetFlag, "$gpuVendor|$vramTotalMiB|$vramTier", $utf8NoBom)
}

$scaleMap = @{
    'native'            = '1.0'
    'ultra quality'     = '0.77'
    'quality'           = '0.6666667'
    'balanced'          = '0.58'
    'performance'       = '0.5'
    'ultra performance' = '0.3333333'
}
$upscalerScale = if ($scaleMap.ContainsKey($lcfg.upscaler_mode)) { $scaleMap[$lcfg.upscaler_mode] } else { '0.5' }
# 1080p 6 GB VRAM Lockdown: 0.44 internal (845x475 -> 1920x1080 DLSS INT8 M + 0.65 sharpening, saves ~220 MB G-buffer/RT)
if ($vramTotalMiB -le 6656 -and $lcfg.resolution -eq '1920x1080' -and $lcfg.upscaler_mode -eq 'performance' -and $lcfg.upscaler -ne 'off') {
    $upscalerScale = '0.44'
}

# Preserve explicit caller A/B and telemetry LARP_* overrides across env cleanup
$preservedLarpKeys = @(
    'LARP_SUBMIT_AHEAD',
    'LARP_ASYNC_CLOSE',
    'LARP_CBV_SCRATCH_REUSE',
    'LARP_STRIPED_SWEEP',
    'LARP_THIN_THREADS',
    'LARP_THIN_PRIORITY',
    'LARP_THIN_TRACE_MS',
    'LARP_P11_SPLIT',
    'LARP_LIGHTING_SPLIT',
    'LARP_BUNDLE_RUNS',
    'LARP_SEND_AS_PREPARED',
    'LARP_CARD_TIMES',
    'LARP_DLSS_INT8_FG',
    'LARP_PERF_OVERLAY'
)
$userLarpOverrides = @{}
foreach ($k in $preservedLarpKeys) {
    $val = [Environment]::GetEnvironmentVariable($k, 'Process')
    if (-not [string]::IsNullOrWhiteSpace($val)) {
        $userLarpOverrides[$k] = $val.Trim()
    }
}

# Clean LARP_* environment
Get-ChildItem env:LARP_* -ErrorAction SilentlyContinue | ForEach-Object { Remove-Item "env:$($_.Name)" }

$env:LARP_GAME_DIR              = $gameDir
$env:LARP_CACHE_DIR             = $cacheDir
$env:LARP_DATA_DIR              = $dataDir
$env:LARP_MODS_DIR              = Join-Path $root 'mods'
$env:LARP_DLSS_PATH             = Join-Path $root 'dlss'
$env:LARP_FSR_PATH              = Join-Path $root 'fsr'
$env:LARP_XESS_PATH             = Join-Path $root 'xess'
$env:LARP_SDL_PATH              = $root

# Frame Generation routing (XeSS FG via LARP_XESS_FG, FSR FG or DLSS FG via settings.ini + Streamline)
if ($lcfg.frame_gen -ne 'off' -and $lcfg.frame_generator -eq 'xess') {
    $fgMult = switch ($lcfg.frame_gen) { '4x' { '4' } '3x' { '3' } default { '2' } }
    $env:LARP_XESS_FG        = $fgMult
    $env:LARP_STREAMLINE_DIR = Join-Path $root 'streamline-off'
    if (-not $DryRun) {
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generation' -Value 'off'
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generator' -Value 'xess'
    }
} elseif ($lcfg.frame_gen -ne 'off' -and $lcfg.frame_generator -eq 'dlss' -and $gpuVendor -eq 'nvidia') {
    $env:LARP_XESS_FG        = '0'
    $env:LARP_STREAMLINE_DIR = Join-Path $root 'streamline'
    if (-not $DryRun) {
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generation' -Value $lcfg.frame_gen
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generator' -Value 'dlss'
    }
} elseif ($lcfg.frame_gen -ne 'off' -and $lcfg.frame_generator -eq 'fsr') {
    $env:LARP_XESS_FG        = '0'
    $env:LARP_STREAMLINE_DIR = Join-Path $root 'streamline-off'
    if (-not $DryRun) {
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generation' -Value $lcfg.frame_gen
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generator' -Value 'fsr'
    }
} else {
    $env:LARP_XESS_FG        = '0'
    $env:LARP_STREAMLINE_DIR = Join-Path $root 'streamline-off'
    if (-not $DryRun) {
        Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_generation' -Value 'off'
    }
}

# Upscaler & RTX 20/30 INT8 DLSS Accelerator / SR Preset
$env:LARP_UPSCALER              = $lcfg.upscaler
if ($lcfg.upscaler -ne 'off') {
    $env:LARP_UPSCALER_SCALE    = $upscalerScale
}
if ($lcfg.upscaler -eq 'dlss' -and $gpuVendor -eq 'nvidia') {
    if ($lcfg.dlss_int8 -ne 'off' -and (Test-Path -LiteralPath (Join-Path $root 'dlss-int8\dlssg_sm86.dll'))) {
        $env:LARP_DLSS_INT8     = $lcfg.dlss_int8
        $env:LARP_DLSS_INT8_DIR = Join-Path $root 'dlss-int8'
        $useSm86Fg = ($lcfg.frame_gen -ne 'off' -and $lcfg.frame_generator -eq 'dlss' -and $gpuName -match 'RTX\s*(20|30)')
        $env:LARP_DLSS_INT8_FG  = if ($useSm86Fg) { '1' } else { '0' }
    } else {
        $env:LARP_DLSS_INT8     = 'off'
        if ($lcfg.dlss_preset -and $lcfg.dlss_preset -ne 'default') {
            $env:LARP_DLSS_PRESET = $lcfg.dlss_preset
        }
    }
} else {
    $env:LARP_DLSS_INT8         = 'off'
}

# Dynamic VRAM Guard mode hint for vram_guard.dll v2.0 (85% aggressive on <=6 GB, 82% dynamic on 8 GB+)
$env:SEFRUIT_VRAM_GUARD_AGGRESSIVE = $vramGuardAggr

# Display, density, rain fix, overlay, controls & DualSense
$env:LARP_RESOLUTION            = $lcfg.resolution
$env:LARP_FRAME_RATE            = $lcfg.frame_rate
$env:LARP_DISPLAY_MODE          = $lcfg.display_mode
$env:LARP_CROWD_DENSITY         = $lcfg.crowd_density
$env:LARP_TRAFFIC_DENSITY       = $lcfg.traffic_density
$env:LARP_PERF_OVERLAY          = $lcfg.perf_overlay
$env:LARP_RAIN_FIX              = if ($lcfg.rain_fix) { '1' } else { '0' }
$env:LARP_DS_TRIGGERS           = if ($lcfg.ds_triggers) { '1' } else { '0' }
$env:LARP_DS_SPEAKER            = if ($lcfg.ds_speaker) { '1' } else { '0' }
$env:LARP_DS_HAPTICS            = if ($lcfg.ds_speaker) { 'auto' } else { '0' }
$env:LARP_PROMPTS               = $lcfg.prompts
$env:LARP_RESIDENCY_PRIORITY    = if ($lcfg.residency_priority) { '1' } else { '0' }
$env:VIKING_PIPELINE_DROP_MS    = if ($lcfg.pipeline_grace) { '3000' } else { '0' }
$env:LARP_RAM_TRIM              = if ($lcfg.ram_trim) { '1' } else { '0' }
if ($lcfg.audio_device_ms -and $lcfg.audio_device_ms -ne '0') {
    $env:LARP_AUDIO_DEVICE_MS   = $lcfg.audio_device_ms
}

# Sync Reflex 2 Frame Warp toggle cleanly into settings.ini ([picture])
if (-not $DryRun) {
    Set-IniSectionKey -IniPath $settingsIniPath -Section 'picture' -Key 'frame_warp' -Value $(if ($lcfg.frame_warp) { 'on' } else { 'off' })
}
if ($lcfg.frame_warp -and $lcfg.frame_gen -ne 'off') {
    $env:LARP_FRAME_WARP_WITH_FG = '1'
}

# Smart cache detection:
# - Cold start (< 2000 pipeline blobs on disk): disable LARP_LAZY_PIPELINES so shaders/pipelines
#   compile upfront with the progress bar (prevents blackscreen / long freezes on first launch!).
# - Warm cache (>= 2000 blobs built or copied from compatible v0.4.14/v0.4.15): enable
#   LARP_LAZY_PIPELINES=1 for ~9s fast boot to menu!
$blobDir = Join-Path $cacheDir 'pipelines\blobs'
$cacheWarm = $false
if (-not $ForcePreload -and (Test-Path -LiteralPath $blobDir)) {
    $blobCount = 0
    foreach ($f in [System.IO.Directory]::EnumerateFiles($blobDir, '*', [System.IO.SearchOption]::AllDirectories)) {
        $blobCount++
        if ($blobCount -ge 2000) {
            $cacheWarm = $true
            break
        }
    }
}

if ($cacheWarm) {
    $env:LARP_LAZY_PIPELINES = '1'
    if ($lcfg.engine_boost) {
        $env:LARP_LAZY_DRAWN_REPLAY = '1'
        $cacheStatus = 'WARM CACHE -> Fast Boot + Drawn-Pipeline Replay (zero mid-drive hitch)'
    } else {
        $cacheStatus = 'WARM CACHE -> Fast Boot ON (LARP_LAZY_PIPELINES=1 + Compute Preload)'
    }
} else {
    $env:LARP_LAZY_PIPELINES = '0'
    $cacheStatus = 'COLD START -> Preloading shader/pipeline cache with progress bar (auto-switches to Fast Boot next run!)'
}
$env:LARP_KEEP_DRAWN_PIPELINES      = '0'
$env:LARP_KEEP_WORLD_LOAD           = '1'
$env:LARP_PIPELINE_WAIT_MS          = '8'
$env:LARP_IN_WORLD_PIPELINE_WORKERS = $inWorldWorkers
$env:LARP_KEPT_MIPS_MB              = $keptMipsMb
if ($vramTotalMiB -le 6656) {
    # Tighter D3D12MA texture blocks (16 MB) & card buffer heaps (32 MB) cut ~300-550 MB stranded VRAM slack on 6 GB GPUs
    $env:LARP_TEX_BLOCK_MB          = '16'
    $env:LARP_CARD_HEAP_MB          = '32'
    $env:LARP_SMART_TRIM            = '1'
} else {
    $env:LARP_SMART_TRIM            = 'auto'
}

# Zero-visual-loss CPU/GPU throughput optimizations + VODKA v0.8.1 Turbo + Smart Trim
$env:LARP_COALESCE_SENDS        = '1'
$env:LARP_ASYNC_COMPUTE         = '1'
if ($lcfg.engine_boost) {
    $env:LARP_THIN_LARGEST_FIRST  = '1'
    $env:LARP_THIN_EARLY_PRIORITY = '1'
    $env:LARP_PSO_PREBIND         = '1'
    $env:LARP_TEXTURE_AT_CACHE    = '1'
    $env:LARP_ASYNC_CLOSE         = '1'
    $env:LARP_CBV_SCRATCH_REUSE   = '1'
    $env:LARP_STRIPED_SWEEP       = '1'
    # Keep LARP_SUBMIT_AHEAD=0: A/B benchmark on RTX 3060 6GB showed +10.7ms p99 regression & hitches
    $env:LARP_SUBMIT_AHEAD        = '0'
    $env:VODKA_SCOPED_BARRIERS    = '1'
    $env:VODKA_BATCH_DETILE       = '1'
}
if ($vramTotalMiB -gt 6656) {
    $env:LARP_KEEP_GRAPHICS_PIPELINES = 'base'
}

# Re-apply explicit caller A/B overrides (takes priority over script defaults)
foreach ($entry in $userLarpOverrides.GetEnumerator()) {
    [Environment]::SetEnvironmentVariable($entry.Key, $entry.Value, 'Process')
}

$engineArgs = @(
    'run', "`"$title`"", '--execute', '--console', $lcfg.console,
    '--stream-budget', $streamBudget, '--card-budget', $cardBudget,
    '--', '-skipToIIS'
)

$abActive = @()
foreach ($k in $preservedLarpKeys) {
    $v = [Environment]::GetEnvironmentVariable($k, 'Process')
    if (-not [string]::IsNullOrWhiteSpace($v)) {
        $abActive += "$($k.Replace('LARP_', ''))=$v"
    }
}
$abSuffix = if ($abActive.Count -gt 0) { " | A/B: $($abActive -join ', ')" } else { '' }
$boostLabel = if ($lcfg.engine_boost) { "ON (v0.8.1 Parallel Subrender + VSH5 + BLAS Compact + 2-Worker AsyncClose + Auto Smart Trim)$abSuffix" } else { "Standard$abSuffix" }
Write-Host '====================================================================' -ForegroundColor Cyan
Write-Host " SeFruitProject — $($lcfg.preset.ToUpper()) ($($lcfg.resolution) | $($lcfg.upscaler.ToUpper()) $($lcfg.upscaler_mode) | $($lcfg.frame_generator.ToUpper()) FG $($lcfg.frame_gen))" -ForegroundColor Cyan
Write-Host '====================================================================' -ForegroundColor Cyan
Write-Host "Executable   : $engineExe"
Write-Host "Game         : $title ($($lcfg.console) profile)"
Write-Host "GPU Detected : $gpuName ($($gpuVendor.ToUpper()), ${vramTotalMiB} MiB) -> Tier: $vramTier | vram_guard_aggr=$vramGuardAggr"
Write-Host "Auto-Scale   : ${cpuThreads}T CPU -> stream=$streamBudget MB | card=$cardBudget MB | kept_mips=$keptMipsMb MB | in_world_workers=$inWorldWorkers"
Write-Host "Display / FG : $($lcfg.resolution) $($lcfg.display_mode) @ $($lcfg.frame_rate) FPS | $($lcfg.upscaler.ToUpper()) ($($lcfg.upscaler_mode)) | $($lcfg.frame_generator.ToUpper()) FG $($lcfg.frame_gen) | FrameWarp=$(if ($lcfg.frame_warp) {'ON'} else {'OFF'})"
Write-Host "Crowd/Traffic: Crowd=$($lcfg.crowd_density) | Traffic=$($lcfg.traffic_density) | RainFix=$(if ($lcfg.rain_fix) {'ON'} else {'OFF'}) | Prompts=$($lcfg.prompts)"
Write-Host "Engine Turbo : $boostLabel"
Write-Host "Mods         : perf_opt.dll (F6 TP + Dynamic Pop), vram_guard.dll (WDDM Guard) + Menyoo DX12 (F7/F8)"
Write-Host "Cache Mode   : $cacheStatus" -ForegroundColor $(if ($cacheWarm) { 'Green' } else { 'Yellow' })

if ($DryRun) {
    Write-Host "`n--- Environment ---" -ForegroundColor Yellow
    Get-ChildItem env:LARP_* | Sort-Object Name | ForEach-Object {
        Write-Host ("  {0,-30} = {1}" -f $_.Name, $_.Value)
    }
    Write-Host "`nDryRun complete." -ForegroundColor Green
    exit 0
}

if (-not $SkipCleanup -and -not $lcfg.skip_cleanup) {
    Close-BackgroundInterference
}

$stamp      = Get-Date -Format 'yyyyMMdd-HHmmss'
$gpuCsv     = Join-Path $runsDir "$stamp-sefruit-gpu.csv"
$playLog    = Join-Path $logsDir 'play.log'
$errLog     = "$playLog.err"
$runPlayLog = Join-Path $runsDir "$stamp-sefruit-play.log"
$resultsMd  = Join-Path $root 'results.md'

if (-not (Test-Path $resultsMd)) {
    $header = @(
        '# SeFruitProject Session Telemetry',
        '',
        '| Timestamp | Duration (s) | Exit | Avg GPU % | Peak VRAM (MiB) | Min Free VRAM (MiB) | Peak Temp (C) | Avg Power (W) |',
        '|---|---:|---|---:|---:|---:|---:|---:|'
    ) -join "`r`n"
    [System.IO.File]::WriteAllText($resultsMd, ($header + "`r`n"), $utf8NoBom)
}

$nvsmiProc = $null
$nvsmiCmd = Get-Command 'nvidia-smi' -ErrorAction SilentlyContinue
if ($nvsmiCmd) {
    $nvsmiArgs = @('--query-gpu=timestamp,utilization.gpu,memory.used,memory.free,temperature.gpu,clocks.gr,power.draw', '--format=csv,nounits', '-l', '1')
    $nvsmiProc = Start-Process -FilePath $nvsmiCmd.Source -ArgumentList $nvsmiArgs -RedirectStandardOutput $gpuCsv -NoNewWindow -PassThru
}

Write-Host "`nLaunching SeFruitProject (F8=Menyoo, F9=Overlay, F10=Menu, F12/L1+R1+Down=VRAM Flush, F6=Waypoint TP)..." -ForegroundColor Green
Write-Host "Telemetry CSV : $gpuCsv"
Write-Host "Live Log      : $playLog"

Set-Location $root
$timerActive = $false
if ($lcfg.high_priority) {
    try {
        if (-not ('SeFruitTimer' -as [type])) {
            Add-Type -TypeDefinition 'using System.Runtime.InteropServices; public static class SeFruitTimer { [DllImport("winmm.dll")] public static extern uint timeBeginPeriod(uint ms); [DllImport("winmm.dll")] public static extern uint timeEndPeriod(uint ms); }'
        }
        $null = [SeFruitTimer]::timeBeginPeriod(1)
        $timerActive = $true
    } catch {}
}
$sw = [System.Diagnostics.Stopwatch]::StartNew()
$exitCode = -1
$p = $null
try {
    $p = Start-Process -FilePath $engineExe -ArgumentList $engineArgs -NoNewWindow -PassThru `
        -RedirectStandardOutput $playLog -RedirectStandardError $errLog
    $null = $p.Handle
    if ($lcfg.high_priority) {
        try { $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::AboveNormal } catch {}
    }

    if ($AutoTestSeconds -le 0) {
        $p.WaitForExit()
        $exitCode = $p.ExitCode
    } else {
        $deadline = ([DateTime]::UtcNow).AddSeconds($AutoTestSeconds)
        while (-not $p.HasExited -and ([DateTime]::UtcNow -lt $deadline)) {
            Start-Sleep -Seconds 2
        }
    }
} finally {
    $sw.Stop()
    if ($timerActive) {
        try { $null = [SeFruitTimer]::timeEndPeriod(1) } catch {}
    }
    if ($p -and -not $p.HasExited) {
        try { $null = $p.CloseMainWindow() } catch {}
        if (-not $p.WaitForExit(5000) -and -not $p.HasExited) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            $p.WaitForExit(5000) | Out-Null
        }
    }
    if ($p) {
        try { $p.Refresh(); if ($p.HasExited) { $exitCode = $p.ExitCode } } catch {}
    }
    if ($nvsmiProc -and -not $nvsmiProc.HasExited) {
        Stop-Process -Id $nvsmiProc.Id -Force -ErrorAction SilentlyContinue
        $nvsmiProc.WaitForExit(3000) | Out-Null
    }
    if (Test-Path $errLog) {
        Get-Content -LiteralPath $errLog -ErrorAction SilentlyContinue | Add-Content -LiteralPath $playLog -ErrorAction SilentlyContinue
        Remove-Item -LiteralPath $errLog -Force -ErrorAction SilentlyContinue
    }
    if (Test-Path $playLog) {
        Copy-Item -LiteralPath $playLog -Destination $runPlayLog -Force
    }
}

$durationSec = [math]::Round($sw.Elapsed.TotalSeconds, 1)
$exitHex = ('0x{0:X8}' -f ($exitCode -band 0xFFFFFFFF))
$exitLabel = if ($exitCode -eq 0) { '0 (OK)' } else { "$exitCode ($exitHex)" }

$avgGpu = '-'; $peakVram = '-'; $minFreeVram = '-'; $peakTemp = '-'; $avgPower = '-'
if (Test-Path $gpuCsv) {
    $lines = Get-Content -LiteralPath $gpuCsv -ErrorAction SilentlyContinue | Select-Object -Skip 1
    $gpuVals = New-Object System.Collections.Generic.List[double]
    $vramVals = New-Object System.Collections.Generic.List[double]
    $freeVals = New-Object System.Collections.Generic.List[double]
    $tempVals = New-Object System.Collections.Generic.List[double]
    $pwrVals = New-Object System.Collections.Generic.List[double]
    foreach ($ln in $lines) {
        if ([string]::IsNullOrWhiteSpace($ln)) { continue }
        $cols = $ln -split ',' | ForEach-Object { $_.Trim() }
        if ($cols.Count -lt 7) { continue }
        $v = 0.0
        if ([double]::TryParse($cols[1], [ref]$v)) { $gpuVals.Add($v) }
        if ([double]::TryParse($cols[2], [ref]$v)) { $vramVals.Add($v) }
        if ([double]::TryParse($cols[3], [ref]$v)) { $freeVals.Add($v) }
        if ([double]::TryParse($cols[4], [ref]$v)) { $tempVals.Add($v) }
        if ([double]::TryParse($cols[6], [ref]$v)) { $pwrVals.Add($v) }
    }
    if ($gpuVals.Count -gt 0)  { $avgGpu = [math]::Round(($gpuVals | Measure-Object -Average).Average, 1) }
    if ($vramVals.Count -gt 0) { $peakVram = [math]::Round(($vramVals | Measure-Object -Maximum).Maximum, 0) }
    if ($freeVals.Count -gt 0) { $minFreeVram = [math]::Round(($freeVals | Measure-Object -Minimum).Minimum, 0) }
    if ($tempVals.Count -gt 0) { $peakTemp = [math]::Round(($tempVals | Measure-Object -Maximum).Maximum, 1) }
    if ($pwrVals.Count -gt 0)  { $avgPower = [math]::Round(($pwrVals | Measure-Object -Average).Average, 1) }
}

$mdRow = "| $stamp | $durationSec | $exitLabel | $avgGpu | $peakVram | $minFreeVram | $peakTemp | $avgPower |"
[System.IO.File]::AppendAllText($resultsMd, ($mdRow + "`r`n"), $utf8NoBom)
Write-Host "`nRun finished: ${durationSec}s | Exit: $exitLabel | Avg GPU: $avgGpu% | Peak VRAM: $peakVram MiB | Peak Temp: $peakTemp C" -ForegroundColor Cyan
Write-Host "Saved log: $runPlayLog" -ForegroundColor Green
exit $exitCode
