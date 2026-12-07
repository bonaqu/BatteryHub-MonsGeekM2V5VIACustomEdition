# BatteryHub — MonsGeek M2 V5 VIA Custom Edition

[English](README.en.md) · [Русский](README.md) · [Original BatteryHub documentation](README.upstream.md)

An unofficial, open-source fork of [BatteryHub (Wireless Device Battery Monitor) by krisgfx9](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor). This edition adds battery monitoring for the **MonsGeek M2 V5 VIA US ANSI** wireless mechanical keyboard through its original **2.4 GHz USB receiver**, with a small custom QMK firmware modification.

**Hardware verified on December 7, 2026:** the owner of the tested MonsGeek M2 V5 VIA Black Piano successfully compiled and flashed the modified firmware, checked normal keyboard operation, read the battery through Python and BatteryHub, installed the modified BatteryHub in Windows, and subsequently confirmed that the displayed battery percentage decreased from 100% to 98% during ordinary use. This is one tested device, not a certification of all hardware revisions or the entire battery range.

> [!WARNING]
> This is NOT an official MonsGeek or BatteryHub release. The keyboard feature requires experimental firmware; installing the application alone will NOT add battery monitoring on the original firmware. Flash at your own risk. A wrong firmware, hardware revision, power interruption or tool failure can make your keyboard unusable and may affect warranty or support. Recovery cannot be guaranteed. Do not flash a different keyboard, an ISO/UK version, or the older M2 QMK. Do not flash the USB receiver or radio-module firmware.

## Quick navigation

- [Compatibility and what was tested](#compatibility)
- [How the custom protocol works](#protocol)
- [Build the custom keyboard firmware](#firmware)
- [Flash and verify the keyboard](#flash)
- [Install or build BatteryHub](#app)
- [Troubleshooting and recovery](#recovery)
- [Updates, source and licensing](#maintenance)

<a id="compatibility"></a>

## Compatibility and validation

| Item | Result |
|---|---|
| Keyboard | MonsGeek M2 V5 VIA Black Piano, US ANSI |
| OS | Windows 11 x64 |
| Connection used for monitoring | Original 2.4 GHz receiver |
| USB VID:PID | 342D:E4D3 |
| Receiver Raw HID | Interface 2, FF60:0061, 33-byte input/output reports, 0-byte feature report |
| Wired Raw HID | Interface 1 with the same VID:PID; intentionally excluded |
| Original firmware | Tested SONiX and alternative VIA battery requests returned unhandled |
| Modified firmware | Compiled, flashed, booted; USB, 2.4 GHz, keys and lighting reported working |
| Custom battery getter | Received 100% in repeated real hardware queries |
| BatteryHub | Both keyboard and existing WLMouse Beast MAX shown in the taskbar |
| Discharge | Hardware display observed at 100%, then 98% during ordinary use |
| Not established | Full-range accuracy, charging flag, long-term sleep/power impact, other revisions, Linux integration, Bluetooth and battery level over cable |

The desktop driver is deliberately restricted to the verified receiver collection. The last radio-module sample is not necessarily fresh; the protocol does not report its age or charging state. Do not interpret an unavailable reading as 0%. The absence of a charging indicator is intentional. The application cannot measure the battery independently.

<a id="protocol"></a>

## How it works

The stock firmware knows the battery level internally, but did not expose it through either battery query tested here:

- SONiX request 20 01 (additive checksum) → FF 01 …, twice.
- VIA request 08 00 07 → FF 00 07 ….
- VIA protocol version request 01 → 01 00 0C (VIA v12).
- VIA sleep timeout getter 08 00 01 → 08 00 01 07.
- A passive listening test yielded no reports during Fn+Space on the two inspected vendor collections.

In the public MonsGeek QMK source, the radio module supplies MD_REV_CMD_BATVOL, which is stored in md_info.bat and accessed through md_getp_bat(). The original value defaults to 100 before telemetry is received, so the patch introduces a separate validity flag and a getter that returns FF until an in-range sample has been received.

The firmware adds a read-only VIA custom-get value 7 on channel 0, without changing the existing mapping or USB IDs.

| Field | Bytes (hex) |
|---|---|
| Request (32-byte payload) | 08 00 07 followed by zeroes |
| Windows output report | Report ID 00 + payload (33 bytes) |
| Reply | 08 00 07 [level] 4D 32 01 followed by padding |
| Level | 00–64 hex = 0–100%; FF = unavailable |
| Signature | 4D 32 = ASCII M2 |
| Protocol version | 01 |

Real response: 08 00 07 64 4D 32 01 … (100%). The BatteryHub driver accepts the signature and protocol version, rejects unknown firmware responses and invalid values, retries silent requests once, and backs off after an unsupported response. It uses a stable device key and the existing BatteryHub last-known-value behavior.

See [driver](src/drivers/monsgeek_m2.cpp), [firmware patch](firmware/MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch), [diagnostic tool](tools/MonsGeek-custom-battery-check.py), [tests](tests/monsgeek_m2_driver_test.cpp), and [verification record](firmware/VALIDATION.md).

<a id="firmware"></a>

## Step 1 — Build the custom keyboard firmware (Windows)

Read the warning above first. Confirm the exact model and ANSI layout using the product label and manufacturer documentation. Do not proceed if uncertain.

1. Download the original **M2 V5 VIA US ANSI** recovery firmware and the accompanying Toolbox from [MonsGeek's firmware instructions](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/). Keep the archive and extracted official HEX outside the build folder. The archive used in our test is M2 V5 VIA1209.zip; its firmware file is m2_v5_m2_v5_us_via_v4_202512090952.hex. Verify that your model and archive match; do not assume future vendor downloads are identical.
2. Export your VIA keymap (Save + Load → Save Current Layout), if applicable. Keep a second keyboard available.
3. Install [QMK MSYS](https://github.com/qmk/qmk_distro_msys/releases/latest). Open **QMK MSYS**, not PowerShell. Use an ordinary writable working directory. We tested GNU Make 4.4.1 and arm-none-eabi-gcc 15.2.0 with QMK 0.26.0.
4. Clone this fork and the manufacturer's pinned firmware source. The build was based on the exact commit below, not an arbitrary current QMK version:

~~~bash
git clone https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd..git BatteryHub-MonsGeek
git clone --branch wireless --recurse-submodules https://github.com/MonsGeek/qmk_firmware.git
cd qmk_firmware
git checkout 1cdb8864a8d5155c529102fb2b1f3acd35ec844a
git submodule update --init --recursive
git rev-parse HEAD
git status --short --ignore-submodules=all
git submodule status
make --version
arm-none-eabi-gcc --version
~~~

Stop if the main source has unexpected edits or submodules are missing or at the wrong commit. Windows line-ending differences can mark submodules dirty; review rather than blindly resetting them.

5. Build the unmodified source first, then save the local build (this is NOT a backup of the firmware actually installed on the keyboard).

~~~bash
make monsgeek/m2_v5/m2_v5_us:via
mkdir -p ../M2-V5-original
cp -n .build/monsgeek_m2_v5_m2_v5_us_via.{bin,elf,hex,map} ../M2-V5-original/
ls -lh ../M2-V5-original/
~~~

Our original BIN was 64,224 bytes. Warnings about RGBLED_NUM, layout Y offset, and the deprecated Python CLI attribute were present in the manufacturer's unmodified build. A successful build alone does not establish flash compatibility.

6. Apply the patch only after the clean build succeeds.

~~~bash
PATCH="../BatteryHub-MonsGeek/firmware/MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch"
git apply --check "$PATCH" && git apply "$PATCH"
git diff --stat --ignore-submodules=all
git diff --check --ignore-submodules=all
make monsgeek/m2_v5/m2_v5_us:via
sha256sum .build/monsgeek_m2_v5_m2_v5_us_via.bin
~~~

The patch adds 22 lines across four source files. Our modified BIN was 64,328 bytes, 104 bytes larger than the unmodified build. Compare the output with [the reference hashes and validation](firmware/VALIDATION.md). Different compilers or build metadata can produce different bytes; a hash mismatch is not a reason to flash blindly. If there are new warnings, unexpected changes, or an unexplained difference, stop and investigate.

<a id="flash"></a>

## Step 2 — Flash and verify (optional, at your own risk)

- The factory firmware and manufacturer recovery instructions must be available before attempting this step.
- Follow the [official instructions for this exact keyboard](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/) and [QMK WB32 DFU documentation](https://docs.qmk.fm/flashing.html). These instructions do not make a third-party build official or guaranteed safe.
- Close BatteryHub and VIA. Connect the keyboard directly using a reliable data USB cable, unplug the receiver, set the switch under Caps Lock to the middle position and select wired mode. Open the vendor-supplied Toolbox with Auto-Flash off. Enter DFU using Fn + right Shift + Esc. The tested board reported WB32 DFU (WinUSB), 342D:DFA0. If the device does not match, stop.
- Select the custom .build/monsgeek_m2_v5_m2_v5_us_via.bin **only after checking the exact board and build**. Flash manually and do not disconnect power. Follow the tool's success/error messages; Exit DFU after a successful flash if needed. If flashing fails, retain the log and avoid repeated blind attempts.
- Confirm all normal keyboard functions over USB first, then over 2.4 GHz (unplug the cable and reconnect the receiver). Check Fn+Space battery LED indication and VIA configuration. A VIA definition-fetch error can be resolved using the manufacturer's own [V3 ANSI JSON and instructions](https://www.monsgeek.com/faq/how-to-connect-m2-v5-via-version-to-via/).
- With BatteryHub and VIA closed, on Windows PowerShell run the following from the fork directory:

~~~powershell
py -3 -m pip install hidapi
py -3 .\tools\MonsGeek-custom-battery-check.py
~~~

Expect a signature-valid response and a reported percentage or an explicit unavailable result. The diagnostic writes a report to the temporary directory. Do not treat 100% as proof of accurate dynamic readings by itself. Use the keyboard normally and verify the level changes without deliberately deep-discharging the battery.

<a id="app"></a>

## Step 3 — Install the desktop application

Check the [Actions page](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./actions) for the latest successful custom build, and the [Releases page](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./releases) for published custom packages. Do not download the upstream release expecting support for this keyboard. The app package contains no auto-flasher; the firmware is a separate manual operation.

The desktop project retains the original BatteryHub functionality, settings and device drivers. CHANNEL=custom checks **only this fork's releases** (monsgeek-v… tags). Upstream updates are never offered. In-app installation requires a trusted owner public key and a valid SHA256SUMS.txt.sig; unsigned releases remain manual downloads. Keyboard firmware is never updated automatically.

To reproduce the tested Windows build manually, install MinGW-w64/Make (our QMK MSYS installation already supplied x86_64-w64-mingw32 and windres). In QMK MSYS, from the fork root:

~~~bash
g++ -dumpmachine
windres --version
make -j4 VERSION=0.1.0 CHANNEL=custom
make test VERSION=0.1.0 CHANNEL=custom
./BatteryHub.exe --list
~~~

Close other running BatteryHub instances and disconnect the keyboard cable; the receiver must be connected and the keyboard awake in 2.4 GHz mode. The verified application output included:
~~~text
WLMouse Beast MAX  [2.4 GHz receiver]  96%   (wlmouse:A880)
MonsGeek M2 V5 VIA  [2.4 GHz receiver]  100%   (monsgeek:342D:E4D3)
~~~

Run the new BatteryHub.exe. It can also be installed using the custom installer when a successful package is available. The installer retains the upstream AppId, previous install scope and directory when the registered installation is found, and closes the old instance before replacement. Verify the destination matches your current installation; for portable or nonstandard installs use the manual EXE replacement below. Stock and custom instances are not designed to run simultaneously. No firmware is flashed by setup. If you already have BatteryHub installed, you can instead replace only its executable after closing it. Preserve a copy of the old EXE until the new one works. Example (adjust paths, run PowerShell as administrator only when required):

~~~powershell
$old = 'D:\Program Files\Wireless Battery\BatteryHub.exe'
$new = 'D:\QMK_MSYS\BatteryHub-MonsGeek\BatteryHub.exe'
Start-Process $old -ArgumentList '--quit' -Wait
if (Get-Process BatteryHub -ErrorAction SilentlyContinue) { throw 'BatteryHub still running' }
if (-not (Test-Path "$old.backup")) { Copy-Item $old "$old.backup" -ErrorAction Stop }
Copy-Item $new $old -Force -ErrorAction Stop
Start-Process $old
Get-Process BatteryHub | Select-Object Id,Path
~~~

The Start menu shortcut and existing settings stay at their original location when only the executable is replaced. Do not uninstall the upstream app first if preserving settings is important: the upstream uninstaller can clear shared settings. The Custom Edition uninstaller preserves shared preferences and history. Custom release builds use the independent fork update channel; development/test builds do not check for releases.

<a id="recovery"></a>

## Troubleshooting and rollback

| Symptom | Action |
|---|---|
| Only the mouse appears | Close the old app and VIA, disconnect the cable, select 2.4 GHz, reconnect/wake the receiver, run --list |
| --list works but the GUI does not | Close the old instance via --quit and verify the process path; GUI uses a shared single-instance mutex |
| HID interface 1 appears | Wired connection, intentionally excluded. Monitor using the receiver's interface 2 |
| Query returns FF or a missing M2 signature | Original/unsupported firmware or no valid sample; do not report a fabricated percentage |
| VIA Fetching v3 definition failed | Load the exact official V3 JSON in Design (V2 off); follow vendor instructions |
| Percentage seems stuck | Observe normal discharge and compare with LED indication; the firmware returns its last radio sample, not a timestamped measurement |
| Device sleeps/disconnects | The app may retain the last reading (grace period 1800 seconds). Sleep behavior and power impact still need extended testing |

For diagnostics run in QMK MSYS:

~~~bash
MONSGEEK_BATTERY_TRACE=1 ./BatteryHub.exe --list
~~~

Review %TEMP%\MonsGeek-BatteryHub-trace.txt and run BatteryHub.exe --dump if needed. Remove unrelated device or personal information before posting logs. The Python tool also supports --self-test without hardware.

**Application recovery:** exit the custom app and restore the saved original EXE or reinstall the official BatteryHub release. This does not revert the keyboard firmware.

**Firmware recovery:** use only the correct original vendor firmware and the manufacturer's documented WB32 DFU procedure. Do not substitute our clean-source build for the actual manufacturer recovery file. If DFU is inaccessible or recovery fails, stop and contact MonsGeek. Recovery was prepared and DFU entry was verified, but a full hardware recovery test was not performed.

<a id="maintenance"></a>

## Updates, source and licensing

Manual and periodic update checks query this fork. The in-app installer is offered only with a trusted public key and signed checksum manifest, and runs only after the user confirms. Otherwise use the release page. See [owner signing instructions](docs/MONSGEEK-MAINTENANCE.md#release-signing). There is no unattended installation.

The custom app is an independent fork, not a MonsGeek product and not a release by the original BatteryHub maintainer. Upstream changes should be merged on a temporary branch and reviewed, especially driver dispatch, the firmware signature check and updater behavior. See [maintenance guide](docs/MONSGEEK-MAINTENANCE.md). The firmware source is pinned separately and is never automatically updated or flashed.

Modified by bonaqu, December 7, 2026. BatteryHub remains under [GPL-3.0](LICENSE); original notices and credits are retained. The firmware patch modifies [MonsGeek's QMK fork](https://github.com/MonsGeek/qmk_firmware/tree/1cdb8864a8d5155c529102fb2b1f3acd35ec844a), under its applicable GPL-2.0-or-later source terms. The original source and full revision are linked; the patch is separate from the desktop app. No proprietary vendor recovery binary or bundled vendor flasher is distributed here.

Huge thanks to **krisgfx9**, the BatteryHub contributors and the QMK/MonsGeek firmware contributors. Original features, supported-device list and attribution: [README.upstream.md](README.upstream.md). Report issues specific to this modification in [this fork](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./issues); do not assume upstream supports custom firmware.
