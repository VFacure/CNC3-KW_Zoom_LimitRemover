param([string]$ZigPath)
$ErrorActionPreference = 'Stop'
if (-not $ZigPath) { $ZigPath = $env:ZIG_EXE }
if (-not $ZigPath) {
    $command = Get-Command zig -ErrorAction SilentlyContinue
    if ($command) { $ZigPath = $command.Source }
}
if (-not $ZigPath -or -not (Test-Path -LiteralPath $ZigPath)) { throw 'Pass -ZigPath for Zig 0.13.0.' }
if ((& $ZigPath version) -ne '0.13.0') { throw 'Zig 0.13.0 is required.' }
$sources = @('extension.c','executable_guard.c','engine.c','zoom_hook.c','config_log.c','dsound_proxy.c','dsound.def') |
    ForEach-Object { Join-Path $PSScriptRoot "source/$_" }
$hooks = @('src/hook.c','src/buffer.c','src/trampoline.c','src/hde/hde32.c') |
    ForEach-Object { Join-Path $PSScriptRoot "tools/minhook/$_" }
New-Item -ItemType Directory -Path (Join-Path $PSScriptRoot 'build') -Force | Out-Null
& $ZigPath cc -target x86-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-parameter -shared @sources @hooks -o (Join-Path $PSScriptRoot 'build/dsound.dll')
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
Get-FileHash -LiteralPath (Join-Path $PSScriptRoot 'build/dsound.dll') -Algorithm SHA256
