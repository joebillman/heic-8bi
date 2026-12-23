param([string]$Zig = $env:ZIG)
$ErrorActionPreference = 'Stop'
if (!$Zig) { $Zig = 'zig' }
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build/Plug-ins | Out-Null
    $flags = @('cc','-std=c11','-target','x86_64-windows-gnu','-Os','-Wall','-Wextra','-Werror','-s')
    & $Zig @flags -shared src/heic.c src/heic.rc -lole32 -lwindowscodecs -o build/HEIC.dll
    if ($LASTEXITCODE) { throw 'Plug-in compilation failed' }
    Copy-Item build/HEIC.dll build/Plug-ins/HEIC.8bi -Force
    & $Zig @flags tests/host.c -municode -o build/test-host.exe
    if ($LASTEXITCODE) { throw 'Test host compilation failed' }
    Get-FileHash build/Plug-ins/HEIC.8bi | Format-List
} finally { Pop-Location }
