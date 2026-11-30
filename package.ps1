$ErrorActionPreference = 'Stop'
$version = (Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'VERSION')).Trim()
$out = Join-Path $PSScriptRoot 'release'
New-Item -ItemType Directory -Path $out -Force | Out-Null
$dll = Join-Path $PSScriptRoot 'build/dsound.dll'
Copy-Item -LiteralPath $dll -Destination (Join-Path $out 'dsound.dll') -Force
foreach ($name in @('README.md','CHANGELOG.md','LICENSE','THIRD-PARTY-NOTICES.txt','Zoom_LimitRemover.ini.example')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $out $name) -Force
}
$hash = (Get-FileHash -LiteralPath $dll).Hash.ToLowerInvariant()
[IO.File]::WriteAllText((Join-Path $out 'SHA256SUMS.txt'), "$hash  dsound.dll`n", [Text.Encoding]::ASCII)
$names = @('dsound.dll','README.md','CHANGELOG.md','LICENSE','THIRD-PARTY-NOTICES.txt','Zoom_LimitRemover.ini.example','SHA256SUMS.txt')
$files = $names | ForEach-Object { Join-Path $out $_ }
$zip = Join-Path $PSScriptRoot "Zoom_LimitRemover_KW-$version.zip"
Compress-Archive -LiteralPath $files -DestinationPath $zip -Force
Get-FileHash -LiteralPath $zip
