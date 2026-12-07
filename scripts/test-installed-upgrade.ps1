# Windows CI only: verify a previously signed, published Custom Edition release,
# then exercise installation and migration on a disposable hosted runner.
# No private key, firmware flashing, GUI automation, or user files are involved.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$PreviousVersion,
    [Parameter(Mandatory = $true)][string]$Version
)
$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted' -or
    $env:GITHUB_REPOSITORY -cne 'bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition') {
    throw 'This smoke test is restricted to the disposable GitHub-hosted runner of this repository.'
}
foreach ($v in @($PreviousVersion,$Version)) {
    if ($v -notmatch '^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$') { throw 'Invalid version.' }
}
if ([version]$Version -le [version]$PreviousVersion) { throw 'Upgrade requires a newer version.' }
$root = Split-Path $PSScriptRoot -Parent
Import-Module (Join-Path $PSScriptRoot 'release-key.psm1') -Force
$repo = 'bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition'
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{7E0B5C2A-3F4D-4C8E-9B61-2D5A8F1C4E93}_is1'
$alternateKey = 'HKCU:\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\{7E0B5C2A-3F4D-4C8E-9B61-2D5A8F1C4E93}_is1'
$allUsersKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{7E0B5C2A-3F4D-4C8E-9B61-2D5A8F1C4E93}_is1'
$allUsersAlt = 'HKLM:\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\{7E0B5C2A-3F4D-4C8E-9B61-2D5A8F1C4E93}_is1'
$settings = 'HKCU:\Software\WirelessBattery'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$historyDir = Join-Path $env:LOCALAPPDATA 'WirelessBattery'
$history = Join-Path $historyDir 'battery_history.tsv'
foreach ($path in @($uninstallKey,$alternateKey,$allUsersKey,$allUsersAlt,$settings,$history)) {
    if (Test-Path -LiteralPath $path) { throw "Non-clean smoke-test runner: $path" }
}
if ((Get-ItemProperty -LiteralPath $runKey -Name WirelessBattery -ErrorAction SilentlyContinue) -or
    (Get-Process BatteryHub -ErrorAction SilentlyContinue)) {
    throw 'Non-clean smoke-test runner: existing startup or process.'
}
$temp = Join-Path $env:RUNNER_TEMP ('batteryhub-upgrade-' + [guid]::NewGuid().ToString('N'))
$download = Join-Path $temp 'download'
$install = Join-Path $temp 'Installed BatteryHub'
$oldName = "BatteryHub-MonsGeek-Setup-$PreviousVersion.exe"
$newSetup = Join-Path $root "dist\BatteryHub-MonsGeek-Setup-$Version.exe"
if (-not (Test-Path -LiteralPath $newSetup -PathType Leaf)) { throw 'New setup missing.' }
$exe = Join-Path $install 'BatteryHub.exe'
$expectedRun = '"' + $exe + '"'
$base = "https://github.com/$repo/releases/download/monsgeek-v$PreviousVersion"

function Run-Setup([string]$Setup, [string]$Arguments, [string]$Label) {
    $log = Join-Path $temp "$Label.log"
    $process = Start-Process -FilePath $Setup -ArgumentList ($Arguments + " /LOG=""$log""") -PassThru
    try {
        if (-not $process.WaitForExit(120000)) {
            $process.Kill()
            throw "$Label timed out."
        }
        if ($process.ExitCode -ne 0) { throw "$Label failed: exit $($process.ExitCode)." }
    } catch {
        if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Tail 100 | Write-Host }
        throw
    } finally { $process.Dispose() }
}

function Assert-Installation([string]$ExpectedVersion) {
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing installed EXE: $exe" }
    $info = [Diagnostics.FileVersionInfo]::GetVersionInfo($exe)
    if ($info.FileVersion -cne $ExpectedVersion -or $info.ProductVersion -cne $ExpectedVersion) {
        throw "Installed version mismatch: $($info.FileVersion) / $($info.ProductVersion), expected $ExpectedVersion"
    }
    $entry = @($uninstallKey,$alternateKey) | ForEach-Object {
        if (Test-Path -LiteralPath $_) { Get-ItemProperty -LiteralPath $_ }
    }
    $entry = @($entry)
    if ($entry.Count -ne 1 -or -not $entry[0].InstallLocation -or
        [IO.Path]::GetFullPath($entry[0].InstallLocation).TrimEnd('\') -ine [IO.Path]::GetFullPath($install).TrimEnd('\')) {
        throw 'Installation registration or original path was lost.'
    }
    if ($entry[0].DisplayVersion -cne $ExpectedVersion) { throw 'Uninstall registration version mismatch.' }
    if ((Get-ItemProperty -LiteralPath $runKey -Name WirelessBattery).WirelessBattery -cne $expectedRun) {
        throw 'Autostart path was not retained.'
    }
    foreach ($name in @('headsetcontrol.exe','LICENSE.txt','THIRD_PARTY_NOTICES.txt','CUSTOM_EDITION.txt')) {
        if (-not (Test-Path -LiteralPath (Join-Path $install $name) -PathType Leaf)) {
            throw "Missing installed file: $name"
        }
    }
    Write-Host "PASS: registered BatteryHub $ExpectedVersion, install directory, companion files and autostart."
}

try {
    New-Item -ItemType Directory -Force $download | Out-Null
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    foreach ($name in @('SHA256SUMS.txt','SHA256SUMS.txt.sig',$oldName)) {
        Invoke-WebRequest "$base/$name" -OutFile (Join-Path $download $name) -UseBasicParsing -TimeoutSec 90
    }
    $manifestPath = Join-Path $download 'SHA256SUMS.txt'
    $signaturePath = Join-Path $download 'SHA256SUMS.txt.sig'
    $oldSetup = Join-Path $download $oldName
    $data = [IO.File]::ReadAllBytes($manifestPath)
    if ($data.Length -eq 0 -or $data.Length -gt 65536 -or (Get-Item -LiteralPath $signaturePath).Length -gt 1024) { throw 'Invalid signature or manifest length.' }
    $signature = [Convert]::FromBase64String([IO.File]::ReadAllText($signaturePath).Trim())
    if ($signature.Length -ne 64) { throw 'Invalid ECDSA P-256 signature length.' }
    $header = [IO.File]::ReadAllText((Join-Path $root 'src\update_public_key.h'))
    $keys = [regex]::Matches($header,'(?m)^\s*"([A-Za-z0-9+/=]+)",\s*$')
    $valid = $false
    foreach ($key in $keys) {
        if (Test-ReleaseSignature $data $signature $key.Groups[1].Value) { $valid = $true; break }
    }
    if (-not $valid) { throw 'Published previous release signature does not match the trusted public key.' }
    $text = [Text.Encoding]::ASCII.GetString($data)
    $seen = @{}
    foreach ($raw in ($text -split '\n')) {
        $line = $raw.TrimEnd([char]13)
        if ($line.Length -eq 0) { continue }
        if ($line -cnotmatch '^([0-9a-fA-F]{64}) [ *]([A-Za-z0-9][A-Za-z0-9._-]*)$') { throw 'Malformed signed manifest.' }
        $name = $Matches[2]
        if ($seen.ContainsKey($name)) { throw 'Duplicate signed manifest asset.' }
        $seen[$name] = $Matches[1].ToUpperInvariant()
    }
    if (-not $seen.ContainsKey($oldName) -or
        (Get-FileHash -LiteralPath $oldSetup -Algorithm SHA256).Hash -cne $seen[$oldName]) {
        throw 'Previously published setup does not match the signed manifest.'
    }
    # The previously released executable is not started until both its signature and hash verify.
    Write-Host "PASS: public release $PreviousVersion ECDSA signature and installer SHA-256."
    $common = '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /CURRENTUSER /LANG=english'
    Run-Setup $oldSetup ($common + " /DIR=""$install"" /TASKS=autostart") 'initial'
    Assert-Installation $PreviousVersion
    New-Item -Path $settings -Force | Out-Null
    New-ItemProperty -LiteralPath $settings -Name AutoCheckMonsGeekUpdates -PropertyType DWord -Value 0 -Force | Out-Null
    New-ItemProperty -LiteralPath $settings -Name CustomEditionCiSentinel -PropertyType String -Value 'preserve-me' -Force | Out-Null
    # Update-controller tests may already have created the empty download root.
    New-Item -ItemType Directory -Force $historyDir | Out-Null
    [IO.File]::WriteAllText($history, "CI sentinel - do not load in GUI")
    $historyHash = (Get-FileHash -LiteralPath $history -Algorithm SHA256).Hash

    # Manual installer migration must find the registered non-default path without /DIR.
    Run-Setup $newSetup $common 'manual-upgrade'
    Assert-Installation $Version

    # Exercise the same installer flags as the in-app helper (without the GUI / network flow).
    Run-Setup $newSetup ($common + " /WBUPDATE=1 /DIR=""$install""") 'updater-mode'
    Assert-Installation $Version
    $prefs = Get-ItemProperty -LiteralPath $settings
    if ($prefs.AutoCheckMonsGeekUpdates -ne 0 -or $prefs.CustomEditionCiSentinel -cne 'preserve-me' -or
        (Get-FileHash -LiteralPath $history -Algorithm SHA256).Hash -cne $historyHash) {
        throw 'Settings or history changed during installer upgrade.'
    }
    Write-Host "PASS: installer $PreviousVersion -> $Version, updater-mode flags, existing path, registry settings, history."
} finally {
    # All modified state is scoped to the disposable runner. Do not remove any user's settings.
    if (Test-Path -LiteralPath $install) {
        $uninstaller = Get-ChildItem -LiteralPath $install -Filter 'unins*.exe' -File | Select-Object -First 1
        if ($uninstaller) {
            $p = Start-Process $uninstaller.FullName -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -PassThru
            if (-not $p.WaitForExit(60000)) { $p.Kill() }
            $p.Dispose()
        }
    }
    Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
}
