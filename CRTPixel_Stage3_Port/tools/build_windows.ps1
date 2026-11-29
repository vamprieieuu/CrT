$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Build = Join-Path $Root 'build-windows-x64'
$AexOutput = Join-Path $Root 'CRTPixel.aex'
if (Test-Path $Build) { Remove-Item $Build -Recurse -Force }
if (Test-Path $AexOutput) { Remove-Item $AexOutput -Force }
$Sdk = Join-Path $Root 'extern/AfterEffectsSDK/Examples'
cmake -S $Root -B $Build -A x64 -DCMAKE_BUILD_TYPE=Release "-DCRTPX_AE_SDK_ROOT=$Sdk"
cmake --build $Build --config Release --target crtpixel_ae crtpixel_core_tests crtpixel_ae_ui_catalog_tests crtpixel_golden_compare --parallel
if ($LASTEXITCODE -ne 0) { throw "CMake/MSVC build failed with exit code $LASTEXITCODE" }
ctest --test-dir $Build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "CTest validation failed with exit code $LASTEXITCODE" }
$AexFiles = @(Get-ChildItem -Path $Build -Filter 'CRTPixel.aex' -Recurse -File)
if ($AexFiles.Count -ne 1) { throw "Expected exactly one CRTPixel.aex from the clean build; found $($AexFiles.Count)." }
Copy-Item $AexFiles[0].FullName $AexOutput -Force
if ((Get-Item $AexOutput).Length -lt 65536) { throw 'CRTPixel.aex is unexpectedly small; refusing to publish.' }
Write-Host "AEX_ONLY_OUTPUT=$AexOutput"
