param([Parameter(Mandatory)][string]$ZigPath,
      [Parameter(Mandatory)][string]$GameExecutable,
      [string]$InputProxyDll,
      [string[]]$MoreGameExecutables,
      [switch]$SkipBuild)
$ErrorActionPreference = 'Stop'
if (-not $SkipBuild) { & (Join-Path $PSScriptRoot 'build.ps1') -ZigPath $ZigPath }
$flags = @('-target','x86-windows-gnu','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-parameter')
$hooks = @('src/hook.c','src/buffer.c','src/trampoline.c','src/hde/hde32.c') |
    ForEach-Object { Join-Path $PSScriptRoot "tools/minhook/$_" }
function Run-Test {
    param([string]$Name,[string[]]$Files,[string[]]$Arguments=@(),[string[]]$Link=@())
    $program = Join-Path $PSScriptRoot "build/$Name.exe"
    & $ZigPath cc @flags @Files @Link -o $program
    if ($LASTEXITCODE -ne 0) { throw "$Name compile failed." }
    & $program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Name failed." }
}
Run-Test -Name test_executable_guard -Files @((Join-Path $PSScriptRoot 'tests/test_executable_guard.c'),(Join-Path $PSScriptRoot 'source/executable_guard.c'))
Run-Test -Name test_config -Files @((Join-Path $PSScriptRoot 'tests/test_config.c'),(Join-Path $PSScriptRoot 'source/config_log.c'))
$native = @((Join-Path $PSScriptRoot 'tests/test_native_zoom.c'),(Join-Path $PSScriptRoot 'source/zoom_hook.c'),(Join-Path $PSScriptRoot 'source/engine.c')) + $hooks
Run-Test -Name test_native_zoom -Files $native -Arguments @($GameExecutable)
# The same search in the running-game state (engine files mapped as images, never run). The test links
# away from 0x400000 at a fixed base, with a 1 MiB stack, so nothing of its own sits where the engine maps at its base. Pass every engine build to check.
$running = @((Join-Path $PSScriptRoot 'tests/test_running_image.c'),(Join-Path $PSScriptRoot 'source/engine.c'))
Run-Test -Name test_running_image -Files $running -Arguments (@($GameExecutable) + @($MoreGameExecutables | Where-Object { $_ })) -Link @('-Wl,--image-base=0x30000000','-Wl,--stack,0x100000','-Wl,--no-dynamicbase')
# With no limit table known at load (encrypted builds), the live camera's table is confirmed in the running game.
$learned = @((Join-Path $PSScriptRoot 'tests/test_learned_table.c'),(Join-Path $PSScriptRoot 'source/zoom_hook.c'),(Join-Path $PSScriptRoot 'source/engine.c')) + $hooks
Run-Test -Name test_learned_table -Files $learned -Arguments @($GameExecutable) -Link @('-Wl,--image-base=0x30000000','-Wl,--stack,0x100000','-Wl,--no-dynamicbase')
$proxyArguments = @((Join-Path $PSScriptRoot 'build/dsound.dll'))
if ($InputProxyDll) { $proxyArguments += $InputProxyDll }
Run-Test -Name test_proxy_coexistence -Files @(Join-Path $PSScriptRoot 'tests/test_proxy_coexistence.c') -Arguments $proxyArguments
