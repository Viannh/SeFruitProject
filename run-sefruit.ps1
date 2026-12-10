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
    $required = @(
        (Join-Path $root 'D3D12\D3D12Core.dll'),
        (Join-Path $root 'dlss\nvngx_dlss.dll'),
        (Join-Path $root 'fsr\amd_fidelityfx_loader_dx12.dll'),
        (Join-Path $root 'xess\libxess.dll'),
        (Join-Path $root 'xess\libxess_fg.dll'),
        (Join-Path $root 'xess\libxell.dll'),
        (Join-Path $root 'SDL3.dll'),
        (Join-Path $root 'dlss-int8\dlssg_sm86.dll')
    )
    $missing = @($required | Where-Object { -not (Test-Path -LiteralPath $_) })
    if ($missing.Count -eq 0) { return }

    Write-Host "`nFirst-time setup: downloading official SHA-256 verified runtimes (D3D12, DLSS, FSR, XeSS 3.0.2, SDL3, DLSS INT8)..." -ForegroundColor Cyan
    $dlScript = Join-Path $root 'scripts\get-runtimes.ps1'
    if (-not (Test-Path $dlScript)) {
        throw "Missing runtime downloader script: $dlScript"
    }
    & $dlScript -Destination $root -Components D3D12,DLSS,FSR,XeSS,SDL3,DLSSINT8
}

function Ensure-NvidiaProfile {
    if (Test-Path $nvFlagFile) { return }
    try {
        Write-Host 'Applying NVIDIA Driver Shader Heap profile for SeFruitProject.exe...' -ForegroundColor DarkCyan
        & $engineExe nvprofile 2>&1 | Out-Null
        [System.IO.File]::WriteAllText($nvFlagFile, (Get-Date -Format 'o'), $utf8NoBom)
    } catch {
        Write-Host "Note: nvprofile skipped ($($_.Exception.Message))" -ForegroundColor DarkGray
    }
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
        'chrome', 'msedge', 'firefox', 'brave', 'opera', 'vivaldi',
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

if (-not $DryRun) {
    Ensure-OfficialRuntimes
    Ensure-NvidiaProfile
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
    preset       = 'balanced'
    resolution   = '1664x936'
    upscaler     = 'dlss'
    upscaler_mode = 'performance'
    frame_gen    = '2x'
    frame_rate   = '60'
    display_mode = 'borderless'
}
if (Test-Path -LiteralPath $launcherCfgPath) {
    try {
        $parsed = Get-Content -LiteralPath $launcherCfgPath -Raw | ConvertFrom-Json
        foreach ($k in @($lcfg.Keys)) {
            if ($null -ne $parsed.$k -and -not [string]::IsNullOrWhiteSpace([string]$parsed.$k)) {
                $lcfg[$k] = [string]$parsed.$k
            }
        }
    } catch {
        Write-Host "Note: could not parse launcher-settings.json, using defaults ($($_.Exception.Message))" -ForegroundColor DarkYellow
    }
}

$scaleMap = @{
    'quality'           = '0.6667'
    'balanced'          = '0.58'
    'performance'       = '0.5'
    'ultra performance' = '0.3333'
}
$upscalerScale = if ($scaleMap.ContainsKey($lcfg.upscaler_mode)) { $scaleMap[$lcfg.upscaler_mode] } else { '0.5' }

# Clean LARP_* environment
Get-ChildItem env:LARP_* -ErrorAction SilentlyContinue | ForEach-Object { Remove-Item "env:$($_.Name)" }

$env:LARP_GAME_DIR              = $gameDir
$env:LARP_CACHE_DIR             = $cacheDir
$env:LARP_DATA_DIR              = $dataDir
$env:LARP_MODS_DIR              = Join-Path $root 'mods'
$env:LARP_DLSS_PATH             = Join-Path $root 'dlss'
$env:LARP_FSR_PATH              = Join-Path $root 'fsr'
$env:LARP_XESS_PATH             = Join-Path $root 'xess'
$env:LARP_XESS_FG               = if ($lcfg.frame_gen -eq '2x') { '2' } else { '0' }
# Disable Streamline proxy so Intel XeSS 3.0.2 FG 2x (and FSR fallback) runs cleanly & vram_guard hooks D3D12 directly
$env:LARP_STREAMLINE_DIR        = Join-Path $root 'streamline-off'
$env:LARP_SDL_PATH              = $root

# Upscaler & RTX 30xx/Ampere+ INT8 DLSS Preset M
$env:LARP_UPSCALER              = $lcfg.upscaler
if ($lcfg.upscaler -ne 'off') {
    $env:LARP_UPSCALER_SCALE    = $upscalerScale
}
if ($lcfg.upscaler -eq 'dlss') {
    $env:LARP_DLSS_INT8         = 'm-perf'
    $env:LARP_DLSS_INT8_DIR     = Join-Path $root 'dlss-int8'
    $env:LARP_DLSS_INT8_FG      = '0'
} else {
    $env:LARP_DLSS_INT8         = 'off'
}

# Display, controls & DualSense
$env:LARP_RESOLUTION            = $lcfg.resolution
$env:LARP_FRAME_RATE            = $lcfg.frame_rate
$env:LARP_DISPLAY_MODE          = $lcfg.display_mode
$env:LARP_PERF_OVERLAY          = 'simple'
$env:LARP_DS_TRIGGERS           = '1'
$env:LARP_DS_HAPTICS            = '0'
$env:LARP_PROMPTS               = 'playstation'
if (Test-Path $controlsIni) {
    $env:LARP_CONTROLS_INI      = $controlsIni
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
    $cacheStatus = 'WARM CACHE detected -> Fast Boot ON (LARP_LAZY_PIPELINES=1 + Compute Preload)'
} else {
    $env:LARP_LAZY_PIPELINES = '0'
    $cacheStatus = 'COLD START -> Preloading shader/pipeline cache with progress bar (auto-switches to ~9s Fast Boot next run!)'
}
$env:LARP_KEEP_DRAWN_PIPELINES  = '0'
$env:LARP_KEEP_WORLD_LOAD       = '1'
$env:LARP_PIPELINE_WAIT_MS      = '8'
$env:LARP_KEPT_MIPS_MB          = '32'

# Zero-visual-loss CPU/GPU throughput optimizations + ported LarpCity Neo switches
$env:LARP_COALESCE_SENDS        = '1'
$env:LARP_ASYNC_COMPUTE         = '1'
$env:LARP_OPT_RECORD_PRIORITY   = '1'
$env:LARP_NEO_RT_COUNTS_ON_CARD = '1'
$env:LARP_NEO_CARD_RESERVE      = '1'
$env:LARP_NEO_CARD_TRIM         = '0'
$env:LARP_ASYNC_PIPELINES       = '1'

$engineArgs = @(
    'run', "`"$title`"", '--execute', '--console', 'series-s',
    '--stream-budget', '3000', '--card-budget', '4500',
    '--', '-skipToIIS'
)

Write-Host '====================================================================' -ForegroundColor Cyan
Write-Host " SeFruitProject — $($lcfg.preset.ToUpper()) ($($lcfg.resolution) | $($lcfg.upscaler.ToUpper()) $($lcfg.upscaler_mode) | FG $($lcfg.frame_gen))" -ForegroundColor Cyan
Write-Host '====================================================================' -ForegroundColor Cyan
Write-Host "Executable   : $engineExe"
Write-Host "Game         : $title (Series S mode)"
Write-Host "Budgets      : stream_budget=3000 MB | card_budget=4500 MB"
Write-Host "Display / FG : $($lcfg.resolution) $($lcfg.display_mode) @ $($lcfg.frame_rate) FPS | $($lcfg.upscaler.ToUpper()) ($($lcfg.upscaler_mode)) | XeSS FG $($lcfg.frame_gen)"
Write-Host "Mods         : perf_opt.dll (F6 TP + Dynamic Pop), vram_guard.dll (WDDM Guard) + Menyoo DX12 (F8)"
Write-Host "Cache Mode   : $cacheStatus" -ForegroundColor $(if ($cacheWarm) { 'Green' } else { 'Yellow' })

if ($DryRun) {
    Write-Host "`n--- Environment ---" -ForegroundColor Yellow
    Get-ChildItem env:LARP_* | Sort-Object Name | ForEach-Object {
        Write-Host ("  {0,-30} = {1}" -f $_.Name, $_.Value)
    }
    Write-Host "`nDryRun complete." -ForegroundColor Green
    exit 0
}

if (-not $SkipCleanup) {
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

Write-Host "`nLaunching SeFruitProject (F8=Menyoo, F9=Overlay, F10=Menu, F6=Waypoint TP, Ctrl+F11=VRAM Guard)..." -ForegroundColor Green
Write-Host "Telemetry CSV : $gpuCsv"
Write-Host "Live Log      : $playLog"

Set-Location $root
$sw = [System.Diagnostics.Stopwatch]::StartNew()
$exitCode = -1
$p = $null
try {
    $p = Start-Process -FilePath $engineExe -ArgumentList $engineArgs -NoNewWindow -PassThru `
        -RedirectStandardOutput $playLog -RedirectStandardError $errLog
    $null = $p.Handle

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
