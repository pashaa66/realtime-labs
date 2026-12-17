# needs pandoc: winget install JohnMacFarlane.Pandoc
param([Parameter(Mandatory = $true)][string]$Lab)
$root = Split-Path $PSScriptRoot -Parent
$dir = Join-Path $root "$Lab\report"
if (-not (Test-Path "$dir\report.md")) { Write-Host "not found: $dir\report.md"; exit 1 }
Push-Location $dir
pandoc report.md -o report.docx --resource-path=.
Pop-Location
Write-Host "done: $dir\report.docx"
