[CmdletBinding()]
param(
    [string]$Token = $(if ($env:GITHUB_TOKEN) { $env:GITHUB_TOKEN } elseif ($env:GH_TOKEN) { $env:GH_TOKEN } else { '' }),
    [string]$Owner = 'yaowang1212',
    [string]$Repo  = 'Exhibit',
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
if (-not $root) { $root = (Get-Location).Path }

$changelogPath = Join-Path $root 'CHANGELOG.md'
if (-not (Test-Path -LiteralPath $changelogPath)) {
    Write-Error "CHANGELOG.md not found: $changelogPath"
    exit 1
}

# --- read changelog and split into per-version sections ---
$lines = Get-Content -LiteralPath $changelogPath -Encoding UTF8
$sections = @{}
$cur = $null
$buf = New-Object System.Collections.Generic.List[string]

foreach ($ln in $lines) {
    if ($ln -match '^##\s+\[(?<v>[^\]]+)\]') {
        if ($cur) { $sections[$cur] = ($buf -join "\n").Trim() }
        $cur = $Matches['v'].Trim()
        $buf.Clear()
        continue
    }
    if ($cur) { $buf.Add($ln) }
}
if ($cur) { $sections[$cur] = ($buf -join "\n").Trim() }

# --- version tags, oldest first ---
$tags = @(& git -C $root tag -l)
if ($tags.Count -eq 0) {
    Write-Error 'No git tags found in this repository.'
    exit 1
}

if (-not $DryRun -and [string]::IsNullOrWhiteSpace($Token)) {
    Write-Error 'No token found. Set it first, e.g.  $env:GITHUB_TOKEN = "github_pat_xxx"'
    exit 1
}

$headers = @{
    Authorization          = "Bearer $Token"
    Accept                 = 'application/vnd.github+json'
    'X-GitHub-Api-Version' = '2022-11-28'
    'User-Agent'           = 'exhibit-release-script'
}

Write-Host ("Repo {0}/{1} | {2} tags found" -f $Owner, $Repo, $tags.Count)
Write-Host ''

foreach ($tag in $tags) {
    $notes = $sections[$tag]
    if (-not $notes) {
        $notes = "Release $tag"
        Write-Host ("[warn] no CHANGELOG section for {0}" -f $tag) -ForegroundColor Yellow
    }

    if ($DryRun) {
        Write-Host ("[dry-run] {0,-7} {1,4} chars of notes" -f $tag, $notes.Length) -ForegroundColor Cyan
        continue
    }

    $payload = @{
        tag_name   = $tag
        name       = $tag
        body       = $notes
        draft      = $false
        prerelease = $false
    } | ConvertTo-Json -Depth 4

    try {
        $bytes = [System.Text.Encoding]::UTF8.GetBytes($payload)
        $resp  = Invoke-RestMethod -Method Post -Uri "https://api.github.com/repos/$Owner/$Repo/releases" -Headers $headers -Body $bytes -ContentType 'application/json; charset=utf-8'
        Write-Host ("[ok]   {0} -> {1}" -f $tag, $resp.html_url) -ForegroundColor Green
    } catch {
        $code = $null
        try { $code = $_.Exception.Response.StatusCode.value__ } catch { }
        if ($code -eq 422) {
            Write-Host ("[skip] {0} already has a release" -f $tag) -ForegroundColor DarkGray
        } else {
            Write-Host ("[fail] {0}: {1}" -f $tag, $_.Exception.Message) -ForegroundColor Red
        }
    }
}
