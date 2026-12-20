param([switch]$Test, [switch]$DepsOnly, [int]$Jobs = 6)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Set-Location -LiteralPath $PSScriptRoot
$toolchain = 'C:/Program Files/RedPanda-Cpp/MinGW64/bin'
$env:Path = "$toolchain;$env:Path"
if (!(Test-Path "$toolchain/g++.exe")) { throw "RedPanda MinGW64 not found at $toolchain" }
$cache = Join-Path $PSScriptRoot '.deps'
foreach ($d in '.deps', 'build', 'build/licenses') {
    New-Item -ItemType Directory -Force $d | Out-Null
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
function Get-Dependency($Name, $Url, $Hash, $Folder) {
    $zip = Join-Path $cache "$Name.zip"
    if (!(Test-Path $zip)) {
        Write-Host "Downloading $Name"
        & curl.exe --fail --location --retry 3 --silent --show-error -o "$zip.tmp" $Url
        if ($LASTEXITCODE) { throw "Download failed for $Url" }
        Move-Item "$zip.tmp" $zip -Force
    }
    if ((Get-FileHash -Algorithm SHA256 $zip).Hash -ne $Hash) {
        throw "SHA256 mismatch. Delete $zip and retry."
    }
    $target = Join-Path $cache $Folder
    if (!(Test-Path "$target/.ready")) {
        $temp = Join-Path $cache ([guid]::NewGuid())
        try {
            [IO.Compression.ZipFile]::ExtractToDirectory($zip, $temp)
            if (Test-Path $target) { throw "Incomplete dependency directory $target" }
            Move-Item "$temp/$Folder" $target
            Set-Content "$target/.ready" $Hash
        } finally {
            if (Test-Path $temp) { Remove-Item $temp -Recurse -Force }
        }
    }
    return $target
}
function Get-SDL($Component, $Version, $Hash) {
    $lib = "SDL3$Component"
    $name = "$lib-devel-$Version-mingw"
    $url = "https://github.com/libsdl-org/SDL$Component/releases/download/release-$Version/$name.zip"
    $dir = Get-Dependency $name $url $Hash "$lib-$Version"
    $arch = "$dir/x86_64-w64-mingw32"
    $dll = "$arch/bin/$lib.dll"
    if (!(Test-Path "build/$lib.dll") -or
        (Get-FileHash $dll).Hash -ne (Get-FileHash "build/$lib.dll").Hash) {
        Copy-Item $dll build -Force
    }
    Copy-Item "$arch/share/licenses/$lib" build/licenses -Force -Recurse
}
Get-SDL ''       '3.4.22' '18ae5d4d6fd5ee3d2f1b1333d317f849a3e0ac4dc1c607e2d8adc20a652ad24f'
Get-SDL '_image' '3.4.10' '98feba1342dffc9f0616c3e6b088ff5a2fca4c41a22e6613f058a6c347db86e4'
Get-SDL '_ttf'   '3.2.2'  'e44e78d6dec080f1d96bd8ac1bac98ddc2574eff980d777c223c799c5a03b1ba'
Get-SDL '_mixer' '3.2.6'  '9bac2d07b70c807c830b1137d3bdb971e1e39653da8ab1565007895c80818457'
$json = Get-Dependency 'jsoncpp' 'https://codeload.github.com/open-source-parsers/jsoncpp/zip/refs/tags/1.9.8' '822b68a364ca7a6ae1d9a222c1e5f2bc3aca1666ddde297348b0841418f44feb' 'jsoncpp-1.9.8'
$crypto = Get-Dependency 'cryptopp' 'https://codeload.github.com/weidai11/cryptopp/zip/refs/tags/CRYPTOPP_8_9_0' 'b885403cb13d490bebe90f25fad7150b88857f7acf3bd8b9ca1cec04c9ec8a51' 'cryptopp-CRYPTOPP_8_9_0'
Copy-Item "$json/LICENSE" build/licenses/jsoncpp.txt -Force
Copy-Item "$crypto/License.txt" build/licenses/cryptopp.txt -Force
& "$toolchain/g++.exe" --version | Select-Object -First 1
& "$toolchain/mingw32-make.exe" "-j$Jobs" $(if ($DepsOnly) { "deps" } else { "all" })
if ($LASTEXITCODE) { throw 'Build failed' }
if ($DepsOnly) { return }
if (Test-Path resources) { Copy-Item resources build -Force -Recurse }
if ($Test) {
    & "$toolchain/mingw32-make.exe" "-j$Jobs" tests
    if ($LASTEXITCODE) { throw 'Test build failed' }
    $trace = $null
    foreach ($rate in 60, 75, 120, 144) {
        $result = & .\build\Tests.exe $rate
        $result | Write-Host
        if ($LASTEXITCODE) { throw 'Tests failed' }
        $current = $result | Where-Object { $_ -like 'Trace *' }
        if (!$current -or ($trace -and $trace -ne $current)) { throw 'Logic trace mismatch' }
        $trace = $current
    }
    & .\build\Polandballtale.exe --smoke-test
    if ($LASTEXITCODE) { throw 'Smoke test failed' }
}
