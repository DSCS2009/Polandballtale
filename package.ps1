param([int]$Jobs = 6)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
& .\build.ps1 -Test -Jobs $Jobs
$dist = Join-Path $PSScriptRoot 'dist'
New-Item -ItemType Directory $dist -Force | Out-Null
$name = 'Polandballtale-beta1.0-Windows-x64'
$zip = Join-Path $dist "$name.zip"
$stage = Join-Path $dist ([guid]::NewGuid())
$root = Join-Path $stage $name
New-Item -ItemType Directory $root -Force | Out-Null
try {
    Copy-Item 'build/Polandballtale.exe','build/SDL3.dll','build/SDL3_image.dll','build/SDL3_ttf.dll','build/SDL3_mixer.dll','README.md','NOTICES.md','LICENSE' $root
    Copy-Item resources,build/licenses $root -Recurse
    & "$root/Polandballtale.exe" --smoke-test
    if ($LASTEXITCODE) { throw 'Packaged game failed smoke test' }
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $tempZip = Join-Path $stage 'package.zip'
    $archive = [IO.Compression.ZipFile]::Open($tempZip, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($file in Get-ChildItem $root -File -Recurse) {
            $entry = $file.FullName.Substring($stage.Length + 1).Replace('\','/')
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$file.FullName,$entry) | Out-Null
        }
    } finally {
        $archive.Dispose()
    }
    $verify = Join-Path $stage 'unpacked'
    [IO.Compression.ZipFile]::ExtractToDirectory($tempZip,$verify)
    & "$verify/$name/Polandballtale.exe" --smoke-test
    if ($LASTEXITCODE) { throw 'Extracted game failed smoke test' }
    Move-Item $tempZip $zip -Force
    $hash = (Get-FileHash -Algorithm SHA256 $zip).Hash.ToLowerInvariant()
    [IO.File]::WriteAllText("$zip.sha256", "$hash  $name.zip`n", [Text.Encoding]::ASCII)
    Write-Host "Packaged $zip ($hash)"
} finally {
    Remove-Item $stage -Recurse -Force
}
