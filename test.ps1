param([Parameter(Mandatory)][string]$ZigPath,
      [Parameter(Mandatory)][string]$GameExecutable,
      [string]$InputProxyDll,
      [switch]$SkipBuild)
$ErrorActionPreference = 'Stop'
if (-not $SkipBuild) { & (Join-Path $PSScriptRoot 'build.ps1') -ZigPath $ZigPath }
$flags = @('-target','x86-windows-gnu','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-parameter')
$hooks = @('src/hook.c','src/buffer.c','src/trampoline.c','src/hde/hde32.c') |
    ForEach-Object { Join-Path $PSScriptRoot "tools/minhook/$_" }
function Run-Test {
    param([string]$Name,[string[]]$Files,[string[]]$Arguments=@())
    $program = Join-Path $PSScriptRoot "build/$Name.exe"
    & $ZigPath cc @flags @Files -o $program
    if ($LASTEXITCODE -ne 0) { throw "$Name compile failed." }
    & $program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Name failed." }
}
Run-Test -Name test_executable_guard -Files @((Join-Path $PSScriptRoot 'tests/test_executable_guard.c'),(Join-Path $PSScriptRoot 'source/executable_guard.c'))
Run-Test -Name test_config -Files @((Join-Path $PSScriptRoot 'tests/test_config.c'),(Join-Path $PSScriptRoot 'source/config_log.c'))
$native = @((Join-Path $PSScriptRoot 'tests/test_native_zoom.c'),(Join-Path $PSScriptRoot 'source/zoom_hook.c'),(Join-Path $PSScriptRoot 'source/engine.c')) + $hooks
Run-Test -Name test_native_zoom -Files $native -Arguments @($GameExecutable)
$proxyArguments = @((Join-Path $PSScriptRoot 'build/dsound.dll'))
if ($InputProxyDll) { $proxyArguments += $InputProxyDll }
Run-Test -Name test_proxy_coexistence -Files @(Join-Path $PSScriptRoot 'tests/test_proxy_coexistence.c') -Arguments $proxyArguments
