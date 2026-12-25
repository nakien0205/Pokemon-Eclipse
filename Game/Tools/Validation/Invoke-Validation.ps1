<#
.SYNOPSIS
    Builds the editor target and runs a headless Unreal Automation filter, then
    summarizes the exported index.json. One command for agents and the owner.

.DESCRIPTION
    Starts PIE only through tests that open their own play session (see the
    HARD STOP exception in AGENTS.md: agents run those headless only, never
    with -Rendered). Uses UnrealEditor-Cmd with -NullRHI, which skips tests
    flagged NonNullRHI; -Rendered runs with an offscreen renderer instead and
    includes them. The verdict comes from index.json counters, not the process
    exit code.

.EXAMPLE
    .\Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.C06A
.EXAMPLE
    .\Invoke-Validation.ps1 -Filter PokemonSolarus.Battle -SkipBuild -Label BattleAll
.EXAMPLE
    .\Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.DebugNextBattle -SkipBuild -Rendered
.EXAMPLE
    .\Invoke-Validation.ps1 -BuildOnly -ForceUnity
.EXAMPLE
    .\Invoke-Validation.ps1 -SummarizeOnly Game\Saved\Automation\SvS-TeamLabelVisual-20260925

.NOTES
    Exit codes: 0 pass, 1 test failures or not-run tests, 2 build failure,
    3 no report exported (crash or bad filter), 4 bad arguments.
#>
[CmdletBinding()]
param(
    # Automation test path prefix, e.g. PokemonSolarus.Battle.C06A
    [string]$Filter,
    # Folder name under Game/Saved/Automation (default: derived from filter + timestamp)
    [string]$Label,
    [switch]$SkipBuild,
    [switch]$BuildOnly,
    # Forced-Unity build (use for structural C++ splits)
    [switch]$ForceUnity,
    # Use an offscreen renderer (for tests that read layout or pixels)
    [switch]$Rendered,
    # Print the commands without running them
    [switch]$DryRun,
    # Only summarize an existing run folder (or its report/index.json)
    [string]$SummarizeOnly,
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8'
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$uproject = Join-Path $repoRoot 'Game\PokemonSolarus.uproject'
$automationRoot = Join-Path $repoRoot 'Game\Saved\Automation'

function Write-Summary([string]$runDir) {
    if ($runDir -like '*index.json') { $index = $runDir; $runDir = Split-Path $runDir }
    else {
        $index = Join-Path $runDir 'report\index.json'
        if (-not (Test-Path -LiteralPath $index)) { $index = Join-Path $runDir 'index.json' }
    }
    if (-not (Test-Path -LiteralPath $index)) {
        Write-Host "RESULT: NO REPORT - index.json not found under $runDir"
        $log = Join-Path $runDir 'automation.log'
        if (Test-Path -LiteralPath $log) {
            Write-Host '--- last error lines from automation.log ---'
            Select-String -LiteralPath $log -Pattern 'Assertion failed|Fatal error|Unhandled Exception|No automation tests matched|Ensure condition failed' |
                Select-Object -First 5 | ForEach-Object { Write-Host $_.Line.Trim() }
            Select-String -LiteralPath $log -Pattern 'UnrealEditor-PokemonSolarus\.dll!' |
                Select-Object -First 5 | ForEach-Object { Write-Host ($_.Line -replace '^.*\[Callstack\] 0x[0-9a-f]+ ', '  at ') }
        }
        return 3
    }

    $report = Get-Content -LiteralPath $index -Raw -Encoding UTF8 | ConvertFrom-Json
    $total = @($report.tests).Count
    Write-Host ("Tests: {0}  Passed: {1}  Warnings: {2}  Failed: {3}  NotRun: {4}  Duration: {5:N1}s" -f `
        $total, $report.succeeded, $report.succeededWithWarnings, $report.failed, $report.notRun, $report.totalDuration)

    $bad = @($report.tests | Where-Object { $_.state -ne 'Success' })
    foreach ($test in $bad) {
        Write-Host "  [$($test.state)] $($test.fullTestPath)"
        $errors = @($test.entries | Where-Object { $_.event.type -in @('Error', 'Warning') }) | Select-Object -First 3
        foreach ($entry in $errors) {
            $where = if ($entry.filename) { " ($(Split-Path $entry.filename -Leaf):$($entry.lineNumber))" } else { '' }
            Write-Host "      $($entry.event.type): $($entry.event.message)$where"
        }
    }

    if ($total -eq 0) { Write-Host 'RESULT: NO TESTS MATCHED THE FILTER'; return 3 }
    if ($report.failed -gt 0 -or $report.notRun -gt 0) { Write-Host 'RESULT: FAIL'; return 1 }
    Write-Host 'RESULT: PASS'
    Write-Host "Report: $index"
    return 0
}

if ($SummarizeOnly) {
    exit (Write-Summary (Resolve-Path -LiteralPath $SummarizeOnly).Path)
}

if (-not $BuildOnly -and [string]::IsNullOrWhiteSpace($Filter)) {
    Write-Output 'ERROR: pass -Filter <TestPathPrefix>, -BuildOnly, or -SummarizeOnly <dir>.'
    exit 4
}

# Call UnrealBuildTool through the bundled dotnet directly. Build.bat launches
# dotnet via cmd, which Windows refuses with "requires elevation" on this machine.
$dotnetExe = Join-Path $EngineRoot 'Engine\Binaries\ThirdParty\DotNet\10.0\win-x64\dotnet.exe'
$ubtDll = Join-Path $EngineRoot 'Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll'
$editorCmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'

if (-not $SkipBuild) {
    $buildArgs = @('PokemonSolarusEditor', 'Win64', 'Development', $uproject, '-WaitMutex', '-NoUBA')
    if ($ForceUnity) { $buildArgs += @('-ForceUnity', '-DisableAdaptiveUnity') }
    Write-Output "BUILD: `"$dotnetExe`" `"$ubtDll`" $($buildArgs -join ' ')"
    if (-not $DryRun) {
        if (Get-Process -Name 'UnrealEditor' -ErrorAction SilentlyContinue) {
            Write-Output 'NOTE: Unreal Editor is open. If the build fails with a Live Coding error, save and close the editor or use Live Coding instead.'
        }
        $buildLog = Join-Path $env:TEMP "PokemonSolarus-build-$(Get-Date -Format yyyyMMddTHHmmss).log"
        & $dotnetExe $ubtDll @buildArgs *> $buildLog
        $buildExit = $LASTEXITCODE
        if ($buildExit -ne 0) {
            Write-Output "RESULT: BUILD FAILED (exit $buildExit). Log: $buildLog"
            Select-String -LiteralPath $buildLog -Pattern 'error [A-Z]+\d+|: error|fatal error' |
                Select-Object -First 15 | ForEach-Object { $_.Line.Trim() }
            exit 2
        }
        Write-Output 'BUILD: succeeded'
    }
}

if ($BuildOnly) { exit 0 }

if ([string]::IsNullOrWhiteSpace($Label)) {
    $Label = ($Filter -replace '^PokemonSolarus\.', '' -replace '[^A-Za-z0-9]+', '-') + '-' + (Get-Date -Format 'yyyyMMddTHHmmss')
}
$runDir = Join-Path $automationRoot $Label
$testArgs = @(
    $uproject, '-Unattended', '-NoSplash', $(if ($Rendered) { '-RenderOffScreen' } else { '-NullRHI' }), '-NoSound', '-NoP4',
    "-ExecCmds=Automation RunTests $Filter; Quit",
    '-TestExit=Automation Test Queue Empty',
    "-ReportOutputPath=$(Join-Path $runDir 'report')",
    "-abslog=$(Join-Path $runDir 'automation.log')"
)
Write-Output "TEST: `"$editorCmd`" $($testArgs -join ' ')"
if (-not $Rendered) { Write-Output 'NOTE: tests that need a renderer are skipped; run them with -Rendered.' }
if ($DryRun) { exit 0 }

New-Item -ItemType Directory -Force -Path $runDir | Out-Null
& $editorCmd @testArgs *> $null
exit (Write-Summary $runDir)
