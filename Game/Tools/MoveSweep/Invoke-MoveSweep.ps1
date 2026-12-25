<#
.SYNOPSIS
Runs the move interaction sweep and the held-item checks end to end: plan -> damage oracle -> engine -> report.

.DESCRIPTION
Plans one case per interaction class for the chosen moves, predicts damage with @smogon/calc,
plays every case in the engine (headless Automation test PokemonSolarus.Battle.MoveSweep.Plan,
never PIE), and judges the results into out/report.md.

The engine reads the imported Unreal DataTables, so import new source rows first; a move the
engine does not know shows up as FAULT.

-Items checks held items directly: moves that must trigger the item and one that must not.
-Moves, -Items, and -Changed add up: everything named is checked.

Exit code: 0 when no case is FAIL or FAULT, and when -Changed finds nothing to check.

.EXAMPLE
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Moves Move.Earthquake
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Items Item.Charcoal,Item.LifeOrb -SkipBuild
Game/Tools/MoveSweep/Invoke-MoveSweep.ps1 -Changed -SkipBuild
#>
param(
    # Move ids to sweep, for example Move.Earthquake.
    [string[]]$Moves = @(),
    # Held item ids to check directly, for example Item.Charcoal; All checks every held item.
    [string[]]$Items = @(),
    # Also check every move and held item added or changed in the source JSON since git HEAD.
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
if ($Items) { $planArgs += @('--items') + @($Items | ForEach-Object { $_ -split ',' }) }
if ($planArgs.Count -eq 0) { throw 'Name moves or items, or pass -Changed or -All.' }

Push-Location $here
try {
    Write-Host '== Plan'
    python move_sweep_plan.py @planArgs
    if ($LASTEXITCODE -eq 3) { exit 0 }  # -Changed found nothing; do not replay an older plan
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }  # the planner printed why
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
