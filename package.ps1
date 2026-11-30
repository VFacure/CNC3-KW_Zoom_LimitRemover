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
$zip = Join-Path $out "Zoom_LimitRemover_KW-$version.zip"
Get-ChildItem -LiteralPath $out -Filter 'Zoom_LimitRemover_KW-*.zip' | Remove-Item -Force
Compress-Archive -LiteralPath $files -DestinationPath $zip -Force
$zipHash = (Get-FileHash -LiteralPath $zip).Hash.ToLowerInvariant()
# The release's checksums: the download, and the DLL inside it.
[IO.File]::WriteAllText((Join-Path $out 'SHA256SUMS'), "$zipHash  Zoom_LimitRemover_KW-$version.zip`n$hash  dsound.dll`n", [Text.Encoding]::ASCII)
Get-Content -LiteralPath (Join-Path $out 'SHA256SUMS')
