# Offline Windows regression test. The generated key is a throwaway test key only.
# No GitHub network requests, no real signing key and no installer execution.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
foreach ($file in (Get-ChildItem -LiteralPath $PSScriptRoot -File | Where-Object Extension -in '.ps1','.psm1')) {
    $tokens = $null
    $errors = $null
    $null = [System.Management.Automation.Language.Parser]::ParseFile($file.FullName, [ref]$tokens, [ref]$errors)
    if ($errors.Count -ne 0) {
        throw "PowerShell parse failed in $($file.Name): $($errors -join '; ')"
    }
}
Import-Module (Join-Path $PSScriptRoot 'release-key.psm1') -Force
$temp = Join-Path ([IO.Path]::GetTempPath()) ('batteryhub-signing-test-' + [guid]::NewGuid().ToString('N'))
$clone = Join-Path $temp 'clone'
$assets = Join-Path $temp 'assets'
$keyFile = Join-Path $temp 'test-only.wbk'
$manifest = Join-Path $assets 'SHA256SUMS.txt'
$sig = Join-Path $assets 'SHA256SUMS.txt.sig'
$version = '9.8.7'
$password = ConvertTo-SecureString 'throwaway-CI-fixture-password' -AsPlainText -Force
$private = $null
$key = $null
$testSigner = $null

function Expect-Failure([scriptblock]$Action, [string]$Expected) {
    $failed = $false
    try { & $Action } catch {
        if ($_.Exception.Message -notlike "*$Expected*") { throw }
        $failed = $true
    }
    if (-not $failed) { throw "Unexpected success: $Expected" }
    if (Test-Path -LiteralPath $sig) { throw 'Rejected manifest produced a signature.' }
}

try {
    New-Item -ItemType Directory -Force (Join-Path $clone 'scripts'), (Join-Path $clone 'src'), $assets | Out-Null
    Copy-Item (Join-Path $PSScriptRoot 'sign-release.ps1'), (Join-Path $PSScriptRoot 'release-key.psm1') (Join-Path $clone 'scripts')
    $sign = Join-Path $clone 'scripts\sign-release.ps1'
    $params = New-Object Security.Cryptography.CngKeyCreationParameters
    $params.ExportPolicy = [Security.Cryptography.CngExportPolicies]::AllowPlaintextExport
    $key = [Security.Cryptography.CngKey]::Create([Security.Cryptography.CngAlgorithm]::ECDsaP256, [NullString]::Value, $params)
    $private = $key.Export([Security.Cryptography.CngKeyBlobFormat]::EccPrivateBlob)
    $pub = Get-PublicKeyText $key
    [IO.File]::WriteAllBytes($keyFile, (Protect-ReleaseKey $private $password))
    [IO.File]::WriteAllText((Join-Path $clone 'src\update_public_key.h'), '"' + $pub + '"')
    $names = @("BatteryHub-MonsGeek-Setup-$version.exe", "BatteryHub-MonsGeek-$version-portable.zip", "BatteryHub-MonsGeek-$version-source.zip")
    $lines = foreach ($name in $names) {
        $path = Join-Path $assets $name
        [IO.File]::WriteAllText($path, "Synthetic fixture: $name")
        "$((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant())  $name"
    }
    $valid = ($lines -join [char]10) + [char]10
    $utf8 = [Text.UTF8Encoding]::new($false)
    [IO.File]::WriteAllText($manifest, ($valid + $lines[0] + [char]10), $utf8)
    Expect-Failure { & $sign -Version $version -KeyFile $keyFile -SumsFile $manifest -OutFile $sig -Password $password -Yes } 'Duplicate'
    [IO.File]::WriteAllText($manifest, ($valid + 'invalid line' + [char]10), $utf8)
    Expect-Failure { & $sign -Version $version -KeyFile $keyFile -SumsFile $manifest -OutFile $sig -Password $password -Yes } 'Malformed'
    [IO.File]::WriteAllText($manifest, (($lines[0..1] -join [char]10) + [char]10), $utf8)
    Expect-Failure { & $sign -Version $version -KeyFile $keyFile -SumsFile $manifest -OutFile $sig -Password $password -Yes } 'Required release asset'
    [IO.File]::WriteAllText($manifest, $valid, $utf8)
    $asset = Join-Path $assets $names[0]
    [IO.File]::WriteAllText($asset, 'tampered')
    Expect-Failure { & $sign -Version $version -KeyFile $keyFile -SumsFile $manifest -OutFile $sig -Password $password -Yes } 'checksum mismatch'
    Remove-Item -LiteralPath $asset
    Expect-Failure { & $sign -Version $version -KeyFile $keyFile -SumsFile $manifest -OutFile $sig -Password $password -Yes } 'Download the release asset'
    [IO.File]::WriteAllText($asset, "Synthetic fixture: $($names[0])")
    & $sign -Version $version -KeyFile $keyFile -SumsFile $manifest -OutFile $sig -Password $password -Yes
    $signature = [Convert]::FromBase64String([IO.File]::ReadAllText($sig).Trim())
    if ($signature.Length -ne 64 -or -not (Test-ReleaseSignature ([IO.File]::ReadAllBytes($manifest)) $signature $pub)) {
        throw 'Round-trip signing test failed.'
    }
    $testName = 'BatteryHub.MonsGeek.Test.' + [guid]::NewGuid().ToString('N')
    $params = New-Object Security.Cryptography.CngKeyCreationParameters
    $params.ExportPolicy = [Security.Cryptography.CngExportPolicies]::None
    $testSigner = [Security.Cryptography.CngKey]::Create([Security.Cryptography.CngAlgorithm]::ECDsaP256, $testName, $params)
    $windowsPublic = Get-PublicKeyText $testSigner
    $v2 = Join-Path $assets 'SHA256SUMS.v2.sig'
    $rejected = $false
    try { & $sign -Version $version -WindowsKeyName $testName -SumsFile $manifest -Yes }
    catch { if ($_.Exception.Message -notlike '*does not match*') { throw }; $rejected = $true }
    if (!$rejected -or (Test-Path -LiteralPath $v2)) { throw 'Accepted an untrusted Windows signer.' }
    [IO.File]::AppendAllText((Join-Path $clone 'src\update_public_key.h'), [Environment]::NewLine + '"' + $windowsPublic + '"')
    & $sign -Version $version -WindowsKeyName $testName -SumsFile $manifest -Yes
    $windowsSig = [Convert]::FromBase64String([IO.File]::ReadAllText($v2).Trim())
    if (!(Test-ReleaseSignature ([IO.File]::ReadAllBytes($manifest)) $windowsSig $windowsPublic)) { throw 'Windows signing failed.' }
    Write-Host 'PASS: non-exportable Windows key, wrong signer rejected, v2 signature verified.'
    Write-Host 'PASS: PowerShell syntax, duplicate/malformed/missing/tampered assets and local ECDSA signing round-trip.'
} finally {
    if ($testSigner) { $testSigner.Delete(); $testSigner.Dispose() }
    if ($key) { $key.Dispose() }
    if ($private) { [Array]::Clear($private, 0, $private.Length) }
    Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
}
