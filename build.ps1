param(
	[string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"

$src = @("LUCIFER.C", "cli.c")
$out = Join-Path $PSScriptRoot "lucifer.exe"

Write-Host "Building lucifer ($Configuration)..."

$cl = Get-Command cl -ErrorAction SilentlyContinue
if (-not $cl) {
	Write-Error "MSVC cl.exe not found. Run from 'Developer PowerShell for VS' or call 'vcvarsall.bat' first."
}

$defines = @()
# To enable algorithm variant, uncomment next line
# $defines += "/DENHANCE"

$cmd = @(
	"/nologo",
	"/W3",
	"/O2",
	"/EHsc",
	"/Fe$out"
) + $defines + $src

& cl $cmd

Write-Host "Done. Output: $out"
