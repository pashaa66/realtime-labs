param(
    [Parameter(Mandatory = $true)][string]$Target,
    [ValidateSet('Debug', 'Release')][string]$Config = 'Debug',
    [switch]$NoRun
)
$root = Split-Path $PSScriptRoot -Parent
cmake -S $root -B "$root\build"
if ($LASTEXITCODE -ne 0) { exit 1 }
cmake --build "$root\build" --config $Config --target $Target
if ($LASTEXITCODE -ne 0) { exit 1 }
if ($NoRun) { exit 0 }
$exe = Get-ChildItem "$root\build" -Recurse -Filter "$Target.exe" |
    Where-Object { $_.FullName -match "\\$Config\\" } | Select-Object -First 1
if (-not $exe) { Write-Host 'exe not found'; exit 1 }
Write-Host "running $($exe.FullName)"
& $exe.FullName
