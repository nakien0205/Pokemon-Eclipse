<#
.SYNOPSIS
Runs the move interaction sweep end to end: plan -> damage oracle -> engine -> report.

.DESCRIPTION
Plans one case per interaction class for the chosen moves, predicts damage with @smogon/calc,
plays every case in the engine (headless Automation test PokemonSolarus.Battle.MoveSweep.Plan,
never PIE), and judges the results into out/report.md.

The engine reads the imported Unreal DataTables, so import new source rows first; a move the
engine does not know shows up as FAULT.

Exit code: 0 when no case is FAIL or FAULT.

.EXAMPLE
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Moves Move.Earthquake
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Changed -SkipBuild
#>
param(
    # Move ids to sweep, for example Move.Earthquake.
    [string[]]$Moves = @(),
    # Also sweep every move added or changed in moves.json since git HEAD.
    [switch]$Changed,
    # Sweep every move in the catalog.
    [switch]$All,
    # Skip the C++ build (use when only data or the plan changed).
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$out = Join-Path $here 'out'
$validation = Join-Path $here '..\Validation\Invoke-Validation.ps1'

function Invoke-Step([string]$Name, [scriptblock]$Body) {
    Write-Host "== $Name"
    & $Body
    if ($LASTEXITCODE -ne 0) { throw "$Name failed (exit $LASTEXITCODE)." }
}

$planArgs = @($Moves)
if ($Changed) { $planArgs += '--changed' }
if ($All) { $planArgs += '--all' }
if ($planArgs.Count -eq 0) { throw 'Name moves, or pass -Changed or -All.' }

Push-Location $here
try {
    Invoke-Step 'Plan' { python move_sweep_plan.py @planArgs }
    if (-not (Test-Path (Join-Path $here 'oracle\node_modules\@smogon\calc'))) {
        Invoke-Step 'Install oracle' { Push-Location oracle; try { npm install --ignore-scripts --no-fund --no-audit } finally { Pop-Location } }
    }
    Invoke-Step 'Oracle' { node oracle/damage_oracle.mjs }

    Remove-Item (Join-Path $out 'engine.json') -ErrorAction SilentlyContinue
    Write-Host '== Engine'
    $validationArgs = @('-NoProfile', '-File', $validation, '-Filter', 'PokemonSolarus.Battle.MoveSweep', '-Label', 'MoveSweep')
    if ($SkipBuild) { $validationArgs += '-SkipBuild' }
    & pwsh @validationArgs | Select-Object -Last 4 | ForEach-Object { Write-Host $_ }
    if (-not (Test-Path (Join-Path $out 'engine.json'))) { throw 'The engine run wrote no results (see the validation output above).' }

    Write-Host '== Report'
    python move_sweep_compare.py
    exit $LASTEXITCODE
}
finally {
    Pop-Location
}
