param([switch]$Offline)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    $dir = (New-Item -ItemType Directory -Force build/fixtures).FullName
    function Invoke-ReaderTest($File, $Expected, $Dimensions = @()) {
        $before = (Get-FileHash -LiteralPath $File).Hash
        Write-Host "Testing $File ($Expected)"
        & ./build/test-host.exe $File $Expected @Dimensions
        if ($LASTEXITCODE) { throw "Reader test failed for $File" }
        if ((Get-FileHash -LiteralPath $File).Hash -ne $before) { throw "Source changed: $File" }
    }

    # Small malformed inputs also run on machines without the Store codecs.
    $negative = @(
        @{ Name = 'empty'; Data = [byte[]]@() },
        @{ Name = 'short'; Data = [byte[]](0,0,0,16,102,116,121,112) },
        @{ Name = 'wrong'; Data = [byte[]]::new(32) },
        @{ Name = 'badsize'; Data = [byte[]](0,0,0,64,102,116,121,112,104,101,105,99,0,0,0,0) },
        @{ Name = 'avif'; Data = [byte[]](0,0,0,16,102,116,121,112,97,118,105,102,0,0,0,0) }
    )
    foreach ($case in $negative) {
        $path = Join-Path $dir ($case.Name + '.heic')
        [IO.File]::WriteAllBytes($path, $case.Data)
        Invoke-ReaderTest $path reject
    }
    [IO.File]::WriteAllBytes("$dir/truncated.heic",[byte[]](0,0,0,16,102,116,121,112,104,101,105,99,0,0,0,0))
    Invoke-ReaderTest "$dir/truncated.heic" corrupt

    $pillow = 'bigcat88/pillow_heif/43c45d46a2f8d1fa89a47bedf9a988b3a684cc4e/tests/images'
    $fixtures = @(
        @{ Path = 'strukturag/libheif/12a259a5882dd99d45ec5fc77e296a3b620d1e2e/examples/example.heic'
           Hash = '7f8b363e4936c0666a25f64f3a92fda10bd8e5453be4592530b65a55dd98f3f2'; Size = @(1280,854) },
        @{ Path = "$pillow/heif_other/arrow.heic"
           Hash = '73f604d7353df4848505a1f45a5517f736857fe047372f95c2f3d671df92c22c'; Size = @(3024,4032) },
        @{ Path = "$pillow/heif/RGB_8__29x100.heif"
           Hash = 'a28a4106084425aaf4b5b77aba75c397ed4a0d87857c1f349bd0ab7bb35fc884'; Size = @(29,100) }
    )
    foreach ($sample in $fixtures) {
        $file = Join-Path $dir (Split-Path $sample.Path -Leaf)
        if (!(Test-Path -LiteralPath $file)) {
            if ($Offline) { throw "Missing cached test file $file" }
            Invoke-WebRequest -UseBasicParsing -Uri ("https://raw.githubusercontent.com/" + $sample.Path) -OutFile $file
        }
        if ((Get-FileHash -LiteralPath $file).Hash -ne $sample.Hash) { throw "Unexpected contents: $file" }
        Invoke-ReaderTest $file ok $sample.Size
    }
    Write-Host 'All reader tests passed.'
} finally { Pop-Location }
