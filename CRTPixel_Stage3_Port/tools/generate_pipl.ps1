param(
  [Parameter(Mandatory=$true)][string]$Compiler,
  [Parameter(Mandatory=$true)][string]$SdkHeaders,
  [Parameter(Mandatory=$true)][string]$PiPLTool,
  [Parameter(Mandatory=$true)][string]$InputR,
  [Parameter(Mandatory=$true)][string]$OutputRc
)
$ErrorActionPreference = 'Stop'
$OutputDir = Split-Path -Parent $OutputRc
$Stem = [System.IO.Path]::Combine($OutputDir, 'CRTPixel_PiPL')
$Rr = "$Stem.rr"
$Rrc = "$Stem.rrc"

if (-not (Test-Path -LiteralPath $Compiler -PathType Leaf)) { throw "MSVC compiler not found: $Compiler" }
if (-not (Test-Path -LiteralPath $PiPLTool -PathType Leaf)) { throw "Adobe PiPLtool not found: $PiPLTool" }
if (-not (Test-Path -LiteralPath $InputR -PathType Leaf)) { throw "PiPL resource source not found: $InputR" }

# Invoke cl.exe directly from PowerShell. Avoid cmd.exe redirection and nested
# quoting, which breaks on runner paths containing spaces.
$Preprocessed = & $Compiler /nologo "/I$SdkHeaders" /D AE_OS_WIN=1 /D AE_PROC_INTELx64=1 /EP $InputR
if ($LASTEXITCODE -ne 0) { throw "MSVC PiPL preprocessing failed: $LASTEXITCODE" }
[System.IO.File]::WriteAllText($Rr, (($Preprocessed -join [Environment]::NewLine) + [Environment]::NewLine), [System.Text.Encoding]::ASCII)

& $PiPLTool $Rr $Rrc
if ($LASTEXITCODE -ne 0) { throw "Adobe PiPLtool failed: $LASTEXITCODE" }
if (-not (Test-Path -LiteralPath $Rrc -PathType Leaf)) { throw "PiPLtool did not create $Rrc" }

$ResourceOutput = & $Compiler /nologo /D MSWindows /EP $Rrc
if ($LASTEXITCODE -ne 0) { throw "MSVC PiPL resource compilation failed: $LASTEXITCODE" }
[System.IO.File]::WriteAllText($OutputRc, (($ResourceOutput -join [Environment]::NewLine) + [Environment]::NewLine), [System.Text.Encoding]::ASCII)
if (-not (Test-Path -LiteralPath $OutputRc -PathType Leaf)) { throw "PiPL resource output missing: $OutputRc" }
Write-Host "Generated PiPL resource: $OutputRc"
