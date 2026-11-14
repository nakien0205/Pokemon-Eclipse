<#
    Claude Code hooks for Pokemon Solarus. Enforces AGENTS.md hard rules.
    Usage: claude-hooks.ps1 pretool | session   (hook JSON arrives on stdin)
#>
param([Parameter(Mandatory)][ValidateSet('pretool', 'session')][string]$Mode)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path (Split-Path $PSScriptRoot)

function Send-Decision([string]$decision, [string]$reason) {
    @{ hookSpecificOutput = @{
            hookEventName            = 'PreToolUse'
            permissionDecision       = $decision
            permissionDecisionReason = $reason
        } } | ConvertTo-Json -Compress -Depth 4
    exit 0
}

if ($Mode -eq 'session') {
    $state = Join-Path $repoRoot 'production/session-state/active.md'
    if (-not (Test-Path -LiteralPath $state)) {
        Write-Output 'WARNING: production/session-state/active.md is missing.'
        exit 0
    }
    $lines = Get-Content -LiteralPath $state -Encoding UTF8
    $status = $lines | Where-Object { $_ -match '^(Mode|Milestone|State):' }
    Write-Output 'Pokemon Solarus - current state (production/session-state/active.md):'
    $status | ForEach-Object { Write-Output "  $_" }
    $bytes = (Get-Item -LiteralPath $state).Length
    if ($bytes -gt 5120) {
        Write-Output "WARNING: active.md is $bytes bytes (target ~3-5 KB). Move finished detail to production/session-state/history/ before adding more."
    }
    exit 0
}

# pretool
$payload = [Console]::In.ReadToEnd() | ConvertFrom-Json
$tool = $payload.tool_name
$input_ = $payload.tool_input

if ($tool -in @('Bash', 'PowerShell')) {
    $cmd = [string]$input_.command
    # PIE belongs to the user. Headless Automation (-NullRHI ... RunTests) stays allowed.
    if ($cmd -match '(?i)(UnrealEditor(\.exe)?["'']?\s[^|;&]*\s-game\b|PlayInEditor|RequestPlaySession|StartPIE|\bplay_in_editor\b|-ExecCmds=["'']?[^"'']*\bPIE\b)') {
        Send-Decision 'deny' 'AGENTS.md HARD STOP: PIE belongs to the user. Hand over the PIE test expectation instead of launching or controlling PIE.'
    }
    if ($cmd -match '(?i)\bgit\s+(-C\s+\S+\s+)?(commit|push|reset|checkout|switch|rebase|merge|add|stage|stash|clean|restore\s+--staged|branch\s+-[dDmM]|tag)\b') {
        Send-Decision 'ask' 'AGENTS.md: Git operations need explicit task-specific approval from the user.'
    }
    exit 0
}

if ($tool -in @('Edit', 'Write', 'NotebookEdit')) {
    $path = [string]($input_.file_path ?? $input_.notebook_path)
    if ($path -match '(?i)[\\/]Game[\\/](Intermediate|Binaries|Saved|DerivedDataCache)[\\/]') {
        Send-Decision 'deny' "AGENTS.md: $($Matches[1]) is generated Unreal output; do not hand-edit it."
    }
}
exit 0
