# Sign an audited Custom Edition release locally. No private key belongs in GitHub or CI.
# Download every asset named in SHA256SUMS.txt, then pass the local manifest with -SumsFile.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Version,
    [string]$KeyFile = (Join-Path $env:USERPROFILE '.batteryhub-monsgeek\release-key.wbk'),
    [string]$SumsFile,
    [string]$OutFile,
    [Security.SecureString]$Password,
    [ValidatePattern('^BatteryHub[.]MonsGeek[.][a-zA-Z0-9.-]+$')][string]$WindowsKeyName,
    [switch]$Yes
)
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'release-key.psm1') -Force
$repo = 'bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition'
$root = Split-Path $PSScriptRoot -Parent
if ($Version -notmatch '^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$' -or $Version -eq '0.0.0') {
    throw 'Version must be a nonzero MAJOR.MINOR.PATCH.'
}
foreach ($part in $Version.Split('.')) {
    if ($part.Length -gt 5 -or [int]$part -gt 65535) { throw 'Version component exceeds 65535.' }
}
if ($WindowsKeyName -and ($PSBoundParameters.ContainsKey('KeyFile') -or $PSBoundParameters.ContainsKey('Password'))) {
    throw 'Select either a Windows key or a password-protected key file.'
}
if (!$WindowsKeyName -and !(Test-Path -LiteralPath $KeyFile -PathType Leaf)) { throw "No release key file: $KeyFile" }
if (-not $SumsFile) {
    $SumsFile = Join-Path (Get-Location) 'SHA256SUMS.txt'
    if (Test-Path -LiteralPath $SumsFile) { throw 'Pass -SumsFile for an existing local manifest.' }
    $url = "https://github.com/$repo/releases/download/monsgeek-v$Version/SHA256SUMS.txt"
    Write-Host "Downloading $url"
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest $url -OutFile $SumsFile -UseBasicParsing
}
$manifestPath = (Resolve-Path -LiteralPath $SumsFile).Path
$manifestDir = Split-Path $manifestPath -Parent
$sigName = if ($WindowsKeyName) { 'SHA256SUMS.v2.sig' } else { 'SHA256SUMS.txt.sig' }
if (-not $OutFile) { $OutFile = Join-Path $manifestDir $sigName }
if ([IO.Path]::GetFullPath($OutFile) -eq [IO.Path]::GetFullPath($manifestPath)) {
    throw 'Signature output must not overwrite the manifest.'
}
$data = [IO.File]::ReadAllBytes($manifestPath)
if ($data.Length -eq 0 -or $data.Length -gt 65536) { throw 'Invalid manifest size.' }
$text = [Text.Encoding]::ASCII.GetString($data)
$required = @(
    "BatteryHub-MonsGeek-Setup-$Version.exe",
    "BatteryHub-MonsGeek-$Version-portable.zip",
    "BatteryHub-MonsGeek-$Version-source.zip"
)
$seen = @{}
foreach ($rawLine in ($text -split '\n')) {
    $line = $rawLine.TrimEnd([char]13)
    if ($line.Length -eq 0) { continue }
    if ($line -cnotmatch '^([0-9a-fA-F]{64}) [ *]([A-Za-z0-9][A-Za-z0-9._-]*)$') {
        throw 'Malformed checksum entry or unsafe asset name.'
    }
    $name = $Matches[2]
    $expectedHash = $Matches[1].ToUpperInvariant()
    if ($name.EndsWith('.') -or $name -match '^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\.|$)' -or $name -match '^SHA256SUMS\.(txt(\.sig)?|v2\.sig)$' -or $seen.ContainsKey($name)) {
        throw "Duplicate or unsafe asset name: $name"
    }
    $seen[$name] = $true
    # Deliberately do not fall back to another folder or a different build.
    $local = Join-Path $manifestDir $name
    if (-not (Test-Path -LiteralPath $local -PathType Leaf)) {
        throw "Download the release asset next to SHA256SUMS.txt before signing: $name"
    }
    $file = Get-Item -LiteralPath $local
    if (($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
        throw "Refusing a linked release asset: $name"
    }
    $hash = (Get-FileHash -LiteralPath $local -Algorithm SHA256).Hash
    if ($hash -ne $expectedHash) { throw "Release asset checksum mismatch: $name" }
    Write-Host "  $name : verified"
}
foreach ($name in $required) {
    if (-not $seen.ContainsKey($name)) { throw "Required release asset missing from manifest: $name" }
}

Write-Host ''
Write-Host $text
if (-not $Yes) {
    $answer = Read-Host "Sign this verified list for Custom Edition $Version? Only sign a release you have audited (y/n)"
    if ($answer -ne 'y') { Write-Host 'Not signed.'; return }
}
if (!$WindowsKeyName -and !$Password) { $Password = Read-Host 'Key password' -AsSecureString }

$private = $null
$key = $null
$ecdsa = $null
try {
    if ($WindowsKeyName) {
        # Current user only. Never export private material or fall back to another signer.
        $key = [Security.Cryptography.CngKey]::Open($WindowsKeyName)
        if ($key.Algorithm.Algorithm -ne 'ECDSA_P256' -or $key.ExportPolicy -ne [Security.Cryptography.CngExportPolicies]::None) {
            throw 'Expected a non-exportable Windows P-256 signing key.'
        }
    } else {
        $private = Unprotect-ReleaseKey ([IO.File]::ReadAllBytes($KeyFile)) $Password
        $key = [Security.Cryptography.CngKey]::Import($private, [Security.Cryptography.CngKeyBlobFormat]::EccPrivateBlob)
    }
    $publicText = Get-PublicKeyText $key
    $header = [IO.File]::ReadAllText((Join-Path $root 'src\update_public_key.h'))
    if ($header -cnotmatch [regex]::Escape('"' + $publicText + '"')) {
        throw 'The signing key does not match the trusted public key in src\update_public_key.h.'
    }
    $ecdsa = New-Object Security.Cryptography.ECDsaCng($key)
    $ecdsa.HashAlgorithm = [Security.Cryptography.CngAlgorithm]::Sha256
    $signature = $ecdsa.SignData($data)
    if ($signature.Length -ne 64 -or -not (Test-ReleaseSignature $data $signature $publicText)) {
        throw 'The new signature did not verify; nothing was written.'
    }
    [IO.File]::WriteAllText($OutFile, [Convert]::ToBase64String($signature) + [char]10, [Text.UTF8Encoding]::new($false))
} finally {
    if ($ecdsa) { $ecdsa.Dispose() }
    if ($key) { $key.Dispose() }
    if ($private) { [Array]::Clear($private, 0, $private.Length) }
}
Write-Host "Signature written to $OutFile"
Write-Host "Upload only $sigName to https://github.com/$repo/releases/edit/monsgeek-v$Version"
if (-not $Yes) { Start-Process "https://github.com/$repo/releases/edit/monsgeek-v$Version" }
