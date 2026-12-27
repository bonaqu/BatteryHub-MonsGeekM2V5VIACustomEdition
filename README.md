<div align="center">

# BatteryHub
### MonsGeek M2 V5 VIA · Custom Edition

**Мониторинг аккумулятора клавиатуры через штатный ресивер 2,4 ГГц**

[![Releases](https://img.shields.io/badge/Download-Releases-2563eb?style=flat-square&logo=github)](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases)
[![Windows](https://img.shields.io/badge/Windows-11%20x64-0078D4?style=flat-square)](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases)
[![Hardware](https://img.shields.io/badge/Hardware-tested%201%20device-15803d?style=flat-square)](#compatibility)
[![Firmware](https://img.shields.io/badge/Firmware-custom%20QMK-d97706?style=flat-square)](#firmware)
[![License](https://img.shields.io/badge/License-GPL--3.0-64748b?style=flat-square)](LICENSE)
[![Build status](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/actions/workflows/build.yml/badge.svg)](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/actions/workflows/build.yml)

[Установка](#firmware) · [Приложение](#app) · [Восстановление](#recovery) · [Releases](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases) · [Исходный проект](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor)

</div>

---

| Реальная проверка / Hardware validation | Устройство / Device | Подключение / Connection |
|:---:|:---:|:---:|
| **100% → 98%** · 07.12.2026 | MonsGeek M2 V5 VIA US ANSI | **2.4 GHz** · 342D:E4D3 |

> [!WARNING]
> **Нужна кастомная прошивка клавиатуры.** Установка только приложения недостаточна. Прошивка на свой страх и риск; проверено на одном устройстве, не на всех ревизиях. / **Custom keyboard firmware required. Flash at your own risk.** Verified on one device; other hardware revisions are not established.

<a id="language"></a>

### 🌐 Язык / Language

Откройте нужную строку ниже. Русский раздел раскрыт по умолчанию. / Click the language heading below; Russian is expanded by default. Both full guides are on this page.

<details>
<summary><b>🇬🇧 &nbsp; ENGLISH &nbsp;·&nbsp; Full setup guide, click to expand</b></summary>

An unofficial, open-source fork of [BatteryHub (Wireless Device Battery Monitor) by krisgfx9](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor). This edition adds battery monitoring for the **MonsGeek M2 V5 VIA US ANSI** wireless mechanical keyboard through its original **2.4 GHz USB receiver**, with a small custom QMK firmware modification.

**Hardware verified on December 7, 2026:** the owner of the tested MonsGeek M2 V5 VIA Black Piano successfully compiled and flashed the modified firmware, checked normal keyboard operation, read the battery through Python and BatteryHub, installed the modified BatteryHub in Windows, and subsequently confirmed that the displayed battery percentage decreased from 100% to 98% during ordinary use. This is one tested device, not a certification of all hardware revisions or the entire battery range.

> [!WARNING]
> This is NOT an official MonsGeek or BatteryHub release. The keyboard feature requires experimental firmware; installing the application alone will NOT add battery monitoring on the original firmware. Flash at your own risk. A wrong firmware, hardware revision, power interruption or tool failure can make your keyboard unusable and may affect warranty or support. Recovery cannot be guaranteed. Do not flash a different keyboard, an ISO/UK version, or the older M2 QMK. Do not flash the USB receiver or radio-module firmware.

## 🧭 Start here

| Your situation | Go to |
|---|---|
| Keyboard still has stock firmware | [01 · Build](#en-firmware) → [02 · Flash](#en-flash) → [03 · Install](#en-app) |
| Custom firmware already installed | [03 · Install BatteryHub](#en-app) |
| Missing battery readings or VIA issues | [Troubleshooting and recovery](#en-recovery) |
| Curious how it works | [Protocol and development](#en-protocol) |

## Quick navigation

- [Compatibility and what was tested](#en-compatibility)
- [How the custom protocol works](#en-protocol)
- [Build the custom keyboard firmware](#en-firmware)
- [Flash and verify the keyboard](#en-flash)
- [Install or build BatteryHub](#en-app)
- [Troubleshooting and recovery](#en-recovery)
- [Updates, source and licensing](#en-maintenance)

<a id="en-compatibility"></a>

## ✅ Compatibility and validation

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

<a id="en-protocol"></a>

## 🔬 How it works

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

<a id="en-firmware"></a>

## 01 · Prepare and build the keyboard firmware

> [!IMPORTANT]
> Build and flash the firmware **once**. If the tested modification is already installed and BatteryHub displays the keyboard's battery, skip to [desktop installation](#en-app). Updating BatteryHub does not require reflashing the keyboard.

### 1.1. Confirm the model and prepare recovery

| Check | Where / how |
|---|---|
| Exact **M2 V5 VIA US ANSI** model | Product label and [manufacturer's product page](https://www.monsgeek.com/product/monsgeek-m2-v5-via-mechanical-keyboard/) |
| ANSI, not ISO/UK | Confirm the actual layout and the matching US ANSI source |
| Official recovery firmware | [MonsGeek instructions](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/) → **ANSI (US) Firmware → Download here** |
| Recovery preparation | Reliable USB data cable, spare keyboard, stable power |

1. Download and extract the original vendor archive into a separate directory, e.g. `D:\MonsGeek-recovery`. Our tested archive was `M2 V5 VIA1209.zip` and included `m2_v5_m2_v5_us_via_v4_202512090952.hex` and `qmk_toolbox_beta.exe`. Vendor downloads can change; confirm the exact revision.
2. If you have customized VIA mappings or macros, export the layout via **Save + Load → Save Current Layout** outside the build folder.
3. Do not start flashing yet. First prepare the toolchain and build both the unmodified and patched firmware.

> [!CAUTION]
> M2 QMK and M2 V5 VIA are different products even though both can be based on QMK. Never substitute another model's firmware or flash the receiver/radio module. DFU availability does not guarantee recovery.

### 1.2. Install QMK MSYS

**QMK MSYS** is the Windows build environment. **QMK Toolbox** is a separate application used to write the resulting firmware to a keyboard.

1. Open the [official QMK MSYS releases](https://github.com/qmk/qmk_distro_msys/releases/latest).
2. Expand **Assets** and download the stable Windows installer (`.exe`), not a Source code ZIP.
3. Run the installer and complete its wizard. The default destination is fine. Our installation was at `D:\QMK_MSYS`; yours can differ.
4. Finish and close the installer.

Official guides: [QMK MSYS Getting Started](https://msys.qmk.fm/guide.html) and [QMK environment setup](https://docs.qmk.fm/newbs_getting_started). This procedure does not require Ubuntu or WSL.

### 1.3. Open the QMK MSYS terminal

1. Open Windows **Start**.
2. Search for **QMK MSYS** and launch that shortcut.
3. The shell should display `Welcome to QMK MSYS!` and a prompt ending in `$`.

A prompt beginning with `PS C:\…>` belongs to PowerShell. Do not run these bash commands there. Run each command separately, copying the code only, not the prompt:

~~~bash
make --version
arm-none-eabi-gcc --version
git --version
~~~

You should see GNU Make, ARM GCC and Git version information. Our tested toolchain was GNU Make 4.4.1 and ARM GCC 15.2.0. If `make` is not recognized, check that QMK MSYS is open. If a tool is genuinely missing, resolve the installation using the official guides. For this keyboard we deliberately clone the vendor's exact source instead of building from an arbitrary upstream QMK checkout.

### 1.4. Download the source and pin the tested revision

Create a dedicated working directory. This example uses drive D. If you do not have D, use `mkdir -p ~/MonsGeekBatteryWork` and `cd ~/MonsGeekBatteryWork` instead.

~~~bash
mkdir -p /d/MonsGeekBatteryWork
cd /d/MonsGeekBatteryWork
~~~

> [!TIP]
> In QMK MSYS, `/d/MonsGeekBatteryWork` is `D:\MonsGeekBatteryWork` in Windows. Use `cygpath -w "$PWD"` to display the Windows path of your current folder.

Download the custom app fork (containing the patch) and the manufacturer's firmware source:

~~~bash
git clone https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition.git BatteryHub-MonsGeek
git clone --branch wireless https://github.com/MonsGeek/qmk_firmware.git
~~~

If these folders already exist, do not delete or overwrite a modified checkout blindly. Use a separate clean copy.

~~~bash
cd qmk_firmware
git checkout 1cdb8864a8d5155c529102fb2b1f3acd35ec844a
git submodule update --init --recursive
~~~

Verify the downloaded revision:

~~~bash
git rev-parse HEAD
git status --short --ignore-submodules=all
git submodule status
~~~

| Check | Expected |
|---|---|
| `git rev-parse HEAD` | `1cdb8864a8d5155c529102fb2b1f3acd35ec844a` |
| `git status --short --ignore-submodules=all` | No unexpected tracked-source edits |
| `git submodule status` | No missing, mismatched or conflicted submodule revisions |

This commit is pinned because it was used for our tested firmware. Windows CRLF differences can mark submodules dirty; inspect them with `git submodule foreach 'git diff --ignore-cr-at-eol --stat'` if needed. Do not reset unrelated changes or flash unexplained results.

<details>
<summary><b>Expected directory layout</b></summary>

~~~text
D:\MonsGeekBatteryWork\
  BatteryHub-MonsGeek\
    firmware\
      MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch
    tools\
      MonsGeek-custom-battery-check.py
  qmk_firmware\
    keyboards\
    quantum\
    lib\
~~~

The `.build` directory is generated inside `qmk_firmware` by the build.

</details>

### 1.5. Build the unmodified firmware

Stay in QMK MSYS inside `qmk_firmware`:

~~~bash
make monsgeek/m2_v5/m2_v5_us:via
~~~

The build must finish successfully and generate `.elf`, `.bin` and `.hex` files. The relevant part of our log was:

~~~text
Linking: .build/monsgeek_m2_v5_m2_v5_us_via.elf   [OK]
Creating binary load file for flashing          [OK]
Size after: 64224 bytes
~~~

<details>
<summary><b>What about build warnings?</b></summary>

The original vendor source already produced warnings about `RGBLED_NUM`, the 0.25 Y offset of `LAYOUT` and a deprecated Python `cli._subcommand` attribute. They did not prevent our baseline build.

Do not change them blindly. Compilation/linking errors, new unexplained warnings or missing/incomplete binaries require investigation. A compiled BIN alone does not establish hardware compatibility.

</details>

Save the unmodified build outside the build directory before rebuilding:

~~~bash
mkdir -p ../M2-V5-original && cp -n .build/monsgeek_m2_v5_m2_v5_us_via.{bin,elf,hex,map} ../M2-V5-original/
ls -lh ../M2-V5-original/
sha256sum ../M2-V5-original/monsgeek_m2_v5_m2_v5_us_via.bin
~~~

There should be four files; copy the braces in the `cp` command too. This is a **locally built unmodified source backup**, not a dump of the original firmware installed on the keyboard. Use the vendor recovery file from step 1.1 for rollback.

### 1.6. Apply the patch

Remain inside `qmk_firmware`:

~~~bash
PATCH="../BatteryHub-MonsGeek/firmware/MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch"
git apply --check "$PATCH" && echo "PATCH CHECK OK"
~~~

If you see `PATCH CHECK OK`, apply the patch:

~~~bash
git apply "$PATCH" && echo "PATCH APPLIED OK"
git diff --stat --ignore-submodules=all
git diff --check --ignore-submodules=all
~~~

Expected summary:

~~~text
4 files changed, 22 insertions(+)
~~~

`git diff --check` should be silent. If the preflight fails, stop rather than forcing the patch; it may already be applied or the revision may differ.

### 1.7. Build and verify the custom firmware

~~~bash
make monsgeek/m2_v5/m2_v5_us:via
sha256sum .build/monsgeek_m2_v5_m2_v5_us_via.bin
~~~

| Reference | Unmodified | Custom |
|---|---:|---:|
| Tested BIN size | 64,224 B | 64,328 B |
| Increase | — | +104 B |

See the [full checksums and validation](firmware/VALIDATION.md). Toolchains, metadata and source changes can produce different hashes. Investigate any unexplained difference before flashing. Matching hashes do not establish another hardware revision's compatibility.

Get the exact Windows path:

~~~bash
cygpath -w "$PWD/.build/monsgeek_m2_v5_m2_v5_us_via.bin"
~~~

With the example directory, it is `D:\MonsGeekBatteryWork\qmk_firmware\.build\monsgeek_m2_v5_m2_v5_us_via.bin`. This **new BIN** (not the baseline backup) is the file for Toolbox.

---

<a id="en-flash"></a>

## 02 · Flash and verify the keyboard

> [!WARNING]
> Continue only when the exact model, tested build, original recovery file and layout backup have been checked. Flash experimental firmware at your own risk.

### 2.1. Connect the keyboard and enter DFU

1. Close BatteryHub and VIA. Connect the keyboard directly using a reliable USB data cable. Unplug its wireless receiver.
2. Put the switch under the Caps Lock key in the middle **USB** position (remove the keycap if necessary), as instructed by the vendor. Press <kbd>Fn</kbd> + <kbd>U</kbd> for wired mode.
3. Launch `qmk_toolbox_beta.exe` from the vendor recovery archive. If a driver is needed, follow the vendor/QMK WB32 DFU instructions.
4. Make sure **Auto-Flash is off**. Press <kbd>Fn</kbd> + <kbd>Right Shift</kbd> + <kbd>Esc</kbd> (use the right Shift).
5. Verify the Toolbox log:

~~~text
WB32 DFU device connected (WinUSB): ... WB Device in DFU Mode (342D:DFA0:0100)
~~~

| Toolbox field | Action |
|---|---|
| MCU (AVR only) | Leave it alone; the board uses WB32 |
| Auto-Flash | Off |
| Flash | Do not click until the correct file is selected |

If DFU is not detected, stop rather than flashing an unknown device. Consult [MonsGeek's exact-model instructions](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/) and [QMK WB32 DFU documentation](https://docs.qmk.fm/flashing.html). Before writing, **Exit DFU** can leave the bootloader.

### 2.2. Write the custom BIN

1. In Toolbox, click **Open** and select the new `monsgeek_m2_v5_m2_v5_us_via.bin` from step 1.7. Confirm its path, model and size. Do not select the patch file.
2. Click **Flash** manually. Do not disconnect the cable or interrupt power during writing.
3. Our successful hardware log contained:

~~~text
Download block start address: 0x08000000
Download block size: 64328 Bytes
Writing ...
OK
Download completed!
Flash complete
~~~

4. If the flash succeeded and the board remains in DFU, click **Exit DFU**. Wait for normal Windows detection. If flashing fails, retain the log and avoid repeated blind attempts.

### 2.3. Verify normal keyboard functions before running BatteryHub

- [ ] Keyboard works by USB; normal keys type correctly.
- [ ] Lighting and normal keyboard shortcuts work.
- [ ] Disconnect the keyboard cable and reconnect its receiver.
- [ ] Set the switch under Caps Lock to **Win**, power on, and press <kbd>Fn</kbd> + <kbd>Y</kbd> for 2.4 GHz. Hold only if re-pairing is required.
- [ ] Verify wireless typing and the built-in battery indication using <kbd>Fn</kbd> + <kbd>Space</kbd>.

The shortcuts and switch positions are documented in the [M2 V5 VIA user manual](https://file.monsgeek.com/MonsGeek_M2_V5_VIA_User_Manual.pdf).

<details>
<summary><b>VIA says Fetching v3 definition failed or does not recognize the keyboard?</b></summary>

This can be caused by a missing layout definition in the VIA database; the message alone does not prove a firmware fault.

1. Disconnect the receiver, connect the keyboard by cable, set the switch to USB, and press <kbd>Fn</kbd> + <kbd>U</kbd>.
2. Open the [official MonsGeek VIA instructions](https://www.monsgeek.com/faq/how-to-connect-m2-v5-via-version-to-via/) and download the exact ANSI V3 JSON. Extract it if packaged in an archive.
3. Open [usevia.app](https://usevia.app/) in a WebHID-capable browser.
4. In **Settings**, enable **Show Design tab**. Open **Design**, turn off **Use V2 definitions**.
5. Click **Load** and select the correct `M2_V5_VIA_V3_ANSI.json`. The vendor notes that loading it two or three times may be necessary.
6. Return to **Configure**, authorize the keyboard when prompted, and restore your saved layout if needed.

A JSON-definition lookup error alone does not require reflashing.

</details>

### 2.4. Optional battery protocol diagnostic

This separates keyboard firmware problems from desktop application problems. It does not flash firmware or write settings.

1. Install Python 3 from the [official Windows downloads](https://www.python.org/downloads/windows/) if needed. Open ordinary **Windows PowerShell** from Start, not QMK MSYS.
2. The keyboard must use the **2.4 GHz receiver with the USB cable disconnected**. Close BatteryHub and VIA.
3. Navigate to the fork folder (adjust the path to your actual working directory):

~~~powershell
cd D:\MonsGeekBatteryWork\BatteryHub-MonsGeek
py -3 --version
py -3 -m pip install hidapi
py -3 .\tools\MonsGeek-custom-battery-check.py
~~~

Example of our real response:

~~~text
Matching collections: 1
RX: 08 00 07 64 4D 32 01 ...
RESULT: 100% (last reported sample; freshness is not guaranteed).
~~~

Your reported level can be different. The `M2` signature identifies the custom firmware. A format-valid `FF` battery byte means no sample; an unhandled command or missing signature does not establish support.

Open the diagnostic report:

~~~powershell
notepad "$env:TEMP\MonsGeek-custom-battery-check.txt"
~~~

Observe ordinary battery discharge rather than deliberately discharging to shutdown. On the tested keyboard the displayed level subsequently decreased from 100% to 98%.

---

<a id="en-app"></a>

## 03 · Install and launch BatteryHub Custom Edition

> [!NOTE]
> The application and firmware are **two separate components**. The firmware adds a read-only battery command; BatteryHub displays the result in Windows. The desktop installer never flashes the keyboard.

### 3.1. Install a release package (recommended after flashing)

Open [**this fork's Releases**](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases), choose a published `monsgeek-v…` release, and expand **Assets**. If no release has been published, build from source below; the upstream BatteryHub installer alone does not support this custom protocol.

**Upgrading from 0.1.0–0.1.2** — Run the [0.1.3 installer](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases/tag/monsgeek-v0.1.3) once in the existing installation folder. Older builds cannot verify the second release key. After migration, use the tray for new signed updates. Portable users should extract the portable ZIP instead.

| Release asset | Purpose |
|---|---|
| `BatteryHub-MonsGeek-Setup-<version>.exe` | New installation or replacement of a registered installation |
| `BatteryHub-MonsGeek-<version>-portable.zip` | Portable use without an installer |
| `BatteryHub-MonsGeek-<version>-source.zip` | Exact release source |
| `SHA256SUMS.txt` / `SHA256SUMS.v2.sig` | Integrity and manifest signature verification |

Download only from this fork. Packages may lack Windows Authenticode signing; the custom update manifest signature is a separate security mechanism and does not disable SmartScreen.

**Portable version:** extract the whole ZIP to its own directory (do not launch the EXE from inside the archive). Exit any running BatteryHub instance and launch the extracted `BatteryHub.exe`. Portable use does not require installation, but it shares BatteryHub settings and history. Create a shortcut if desired.

**Fresh installation:**

1. Run the downloaded Setup. Select per-user or all-users installation (the latter may require administrator privileges).
2. Choose the destination, keep your desired startup setting, and finish the wizard.
3. Search for **BatteryHub** in Windows Start and launch it. Make sure the keyboard is connected by 2.4 GHz.

**Replacing an existing upstream BatteryHub:**

1. Do not uninstall the upstream version first if you need to retain its settings; its uninstaller may clear shared preferences.
2. While the old instance is still running, record its path from the shortcut or PowerShell:

~~~powershell
Get-Process BatteryHub -ErrorAction SilentlyContinue | Select-Object Id,Path
~~~

After recording the path, close the old instance via **Exit**.

3. Run our Setup using the **same installation scope** (per user or all users). It retains the upstream AppId, uses the registered installation directory and previous settings when detected, and checks that the running app has closed before replacement.
4. Verify the destination matches the existing installation. For portable or nonstandard installations use the manual EXE replacement below. Launch BatteryHub from Start as usual.

Migration is designed to preserve preferences, battery history and startup behavior. The new CI-built installer and complete update cycle still need a Windows hardware smoke test. Do not run stock and custom instances together.

<details>
<summary><b>Verify the downloaded installer SHA-256</b></summary>

In PowerShell, inside the release download folder (adjust the version):

~~~powershell
Get-FileHash .\BatteryHub-MonsGeek-Setup-0.1.3.exe -Algorithm SHA256
Get-Content .\SHA256SUMS.txt
~~~

Compare the entry for the exact downloaded filename. Stop and verify the source if it differs. The in-app updater additionally verifies the owner's digital manifest signature.

</details>

### 3.2. Build BatteryHub manually

Open QMK MSYS installed in step 1.2 (see step 1.3 for launching it). Go into the custom app repository, **not** `qmk_firmware`:

~~~bash
cd /d/MonsGeekBatteryWork/BatteryHub-MonsGeek
g++ -dumpmachine
windres --version
~~~

The app needs the Windows x64 MinGW-w64 compiler (`x86_64-w64-mingw32`). Our tested setup also had GNU windres 2.45.1. If tools are missing, use [MSYS2](https://www.msys2.org/), its MINGW64 terminal, and the documented `mingw-w64-x86_64-gcc` and `make` packages.

~~~bash
VERSION="$(cat CUSTOM_VERSION)"
make -j4 VERSION="$VERSION" CHANNEL=custom
make test VERSION="$VERSION" CHANNEL=custom
~~~

Wait for successful linking of `BatteryHub.exe`. Do not use partial output if a build or test fails.

### 3.3. First launch and verification

Disconnect the keyboard cable, connect the receiver and select 2.4 GHz (<kbd>Fn</kbd> + <kbd>Y</kbd>). Close VIA and any old BatteryHub instance. In QMK MSYS, from the custom build directory, run:

~~~bash
./BatteryHub.exe --list
~~~

Our tested output:

~~~text
WLMouse Beast MAX  [2.4 GHz receiver]  96%   (wlmouse:A880)
MonsGeek M2 V5 VIA  [2.4 GHz receiver]  100%   (monsgeek:342D:E4D3)
~~~

Then launch the GUI:

~~~bash
./BatteryHub.exe
~~~

The keyboard icon and percentage should appear next to your other devices on the taskbar. Right-click BatteryHub → **Refresh now**. If `--list` reports the keyboard but the GUI does not, verify the running executable path; a stock instance may still be running.

<details>
<summary><b>Manually replace the EXE of an installed version</b></summary>

This is how the first owner-tested local build was installed while retaining the existing shortcut and settings. Open PowerShell; administrator privileges are required only if the destination needs them. Adjust both example paths to your actual installation and build:

~~~powershell
$old = 'D:\Program Files\Wireless Battery\BatteryHub.exe'
$new = 'D:\MonsGeekBatteryWork\BatteryHub-MonsGeek\BatteryHub.exe'
if (!(Test-Path -LiteralPath $old) -or !(Test-Path -LiteralPath $new)) {
    throw 'Check both paths'
}
Start-Process $old -ArgumentList '--quit' -Wait
if (Get-Process BatteryHub -ErrorAction SilentlyContinue) {
    throw 'BatteryHub still running'
}
if (-not (Test-Path "$old.backup")) {
    Copy-Item $old "$old.backup" -ErrorAction Stop
}
Copy-Item $new $old -Force -ErrorAction Stop
Start-Process $old
Get-Process BatteryHub | Select-Object Id,Path
~~~

Check the process path is the installed EXE, not the build directory. Start and auto-start continue to use that installation. Keep the backup until verified. Updating just the application does not reflash the keyboard.

</details>

### 3.4. Application updates

A `CHANNEL=custom` release queries only [this fork's Releases](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases). Automatic checking is controlled by the app menu; an available version is shown in that menu. A new signed release can offer **Download and install** after user confirmation. An unsigned release is not executed by the built-in updater; its release page is offered for manual download.

The owner's public key is now in the source; every future release manifest must be signed with the matching private key. Portable builds use the ZIP for manual upgrades. Keyboard firmware is never updated automatically.

---

<a id="en-recovery"></a>

## 🛠 Troubleshooting and rollback

| Symptom | Action |
|---|---|
| Only the mouse appears | Close the old app and VIA, disconnect the cable, select 2.4 GHz, reconnect/wake the receiver, run --list |
| --list works but the GUI does not | Close the old instance via --quit and verify the process path; GUI uses a shared single-instance mutex |
| HID interface 1 appears | Wired connection, intentionally excluded. Monitor using the receiver's interface 2 |
| FF with an M2 signature / response starts with FF | FF as the level byte means no sample; FF at the start means unhandled command. Missing signature is unsupported. Do not fabricate a percentage |
| VIA Fetching v3 definition failed | Load the exact official V3 JSON in Design (V2 off); follow vendor instructions |
| Percentage seems stuck | Observe normal discharge and compare with LED indication; the firmware returns its last radio sample, not a timestamped measurement |
| Device sleeps/disconnects | The app may retain the last reading (grace period 1800 seconds). Sleep behavior and power impact still need extended testing |

For diagnostics run in QMK MSYS:

~~~bash
MONSGEEK_BATTERY_TRACE=1 ./BatteryHub.exe --list
~~~

Review %TEMP%\MonsGeek-BatteryHub-trace.txt and run BatteryHub.exe --dump if needed. Remove unrelated device or personal information before posting logs. The Python tool also supports --self-test without hardware.

**Application recovery:** exit the custom app and restore the saved original EXE or reinstall the official BatteryHub release. This does not revert the keyboard firmware.

**Firmware recovery:** follow the DFU procedure in step 2.1, but select the exact original vendor HEX from step 1.1 in Open, not our BIN. Follow the manufacturer's documented WB32 DFU procedure. Do not substitute our clean-source build for the actual manufacturer recovery file. If DFU is inaccessible or recovery fails, stop and contact MonsGeek. Recovery was prepared and DFU entry was verified, but a full hardware recovery test was not performed.

<a id="en-maintenance"></a>

## 📦 Updates, source and licensing

Manual and periodic update checks query this fork. The in-app installer is offered only with a trusted public key and signed checksum manifest, and runs only after the user confirms. Otherwise use the release page. See [owner signing instructions](docs/MONSGEEK-MAINTENANCE.md#release-signing). There is no unattended installation.

The custom app is an independent fork, not a MonsGeek product and not a release by the original BatteryHub maintainer. Upstream changes should be merged on a temporary branch and reviewed, especially driver dispatch, the firmware signature check and updater behavior. See [maintenance guide](docs/MONSGEEK-MAINTENANCE.md). The firmware source is pinned separately and is never automatically updated or flashed.

Modified by bonaqu, December 7, 2026. BatteryHub remains under [GPL-3.0](LICENSE); original notices and credits are retained. The firmware patch modifies [MonsGeek's QMK fork](https://github.com/MonsGeek/qmk_firmware/tree/1cdb8864a8d5155c529102fb2b1f3acd35ec844a), under its applicable GPL-2.0-or-later source terms. The original source and full revision are linked; the patch is separate from the desktop app. No proprietary vendor recovery binary or bundled vendor flasher is distributed here.

Huge thanks to **krisgfx9**, the BatteryHub contributors and the QMK/MonsGeek firmware contributors. Original features, supported-device list and attribution: [README.upstream.md](README.upstream.md). Report issues specific to this modification in [this fork](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/issues); do not assume upstream supports custom firmware.

[↑ Language selection](#language)

</details>

<details open>
<summary><b>🇷🇺 &nbsp; РУССКИЙ &nbsp;·&nbsp; Полная инструкция, нажмите для сворачивания</b></summary>

Неофициальный открытый форк [BatteryHub (Wireless Device Battery Monitor) автора krisgfx9](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor). В этой редакции добавлено отображение уровня заряда механической клавиатуры **MonsGeek M2 V5 VIA US ANSI через штатный USB-ресивер 2,4 ГГц**. Для этого необходима небольшая модификация прошивки QMK самой клавиатуры.

**Проверено на реальном устройстве 7 декабря 2026 года:** владелец MonsGeek M2 V5 VIA Black Piano собрал и установил модифицированную прошивку, проверил работу клавиатуры, получил значение заряда через Python и BatteryHub, установил кастомное приложение в Windows и затем подтвердил снижение отображаемого процента со 100% до 98% при обычном использовании. Проверена одна клавиатура, а не все аппаратные ревизии и не весь диапазон заряда.

> [!WARNING]
> Это НЕ официальное ПО MonsGeek и НЕ официальный релиз BatteryHub. Для работы функции нужна экспериментальная прошивка клавиатуры. Установка одного приложения на заводскую прошивку не решает задачу. Прошивка выполняется **на свой страх и риск**: ошибка выбора модели или ревизии, отключение питания либо сбой инструмента могут вывести клавиатуру из строя и повлиять на гарантию. Восстановление не гарантируется. Не прошивайте другую модель, ISO/UK-версию или старую M2 QMK. Не прошивайте USB-ресивер и радиомодуль.

## 🧭 С чего начать?

| Ваша ситуация | Перейти к разделу |
|---|---|
| Клавиатура ещё на заводской прошивке | [01 · Подготовка и сборка](#firmware) → [02 · Прошивка](#flash) → [03 · Установка](#app) |
| Кастомная прошивка уже установлена | [03 · Установка BatteryHub](#app) |
| Не отображается заряд или не работает VIA | [Диагностика и восстановление](#recovery) |
| Хотите узнать, как это устроено | [Протокол и разработка](#protocol) |

## Содержание

- [Совместимость и реальные проверки](#compatibility)
- [Как работает протокол](#protocol)
- [Сборка кастомной прошивки](#firmware)
- [Прошивка и проверка](#flash)
- [Установка и сборка BatteryHub](#app)
- [Устранение ошибок и восстановление](#recovery)
- [Обновления, исходники и лицензии](#maintenance)

<a id="compatibility"></a>

## ✅ Совместимость и результаты

| Параметр | Результат |
|---|---|
| Модель | MonsGeek M2 V5 VIA Black Piano, US ANSI |
| ОС | Windows 11 x64 |
| Подключение для мониторинга | Штатный ресивер 2,4 ГГц |
| VID:PID | 342D:E4D3 |
| Raw HID ресивера | Интерфейс 2, FF60:0061, Input/Output 33 байта, Feature 0 |
| Raw HID кабеля | Интерфейс 1 с тем же VID:PID; намеренно исключён из драйвера |
| Заводская прошивка | Проверенные команды SONiX и VIA для заряда отклонены |
| Кастомная прошивка | Собрана, успешно установлена, USB, 2,4 ГГц, клавиши и подсветка работают по отчёту владельца |
| Чтение заряда | Повторно получен ответ 100% на реальной клавиатуре |
| BatteryHub | Клавиатура и WLMouse Beast MAX появились на панели задач |
| Разряд | На панели задач наблюдалось снижение показания с 100% до 98% при обычном использовании |
| Ещё не подтверждено | Точность по всему диапазону, зарядка, длительное энергосбережение, другие ревизии, Linux, Bluetooth и заряд по кабелю |

Драйвер работает только с проверенным HID-каналом ресивера. Значение представляет собой последний полученный от радиомодуля образец, без отметки времени. Оно может быть устаревшим; состояние зарядки не передаётся. Отсутствие показаний не равно нулевому заряду.

<a id="protocol"></a>

## 🔬 Как мы решили проблему

На штатной прошивке проверили:
- SONiX 20 01 с контрольной суммой → FF 01 … дважды.
- VIA 08 00 07 → FF 00 07 ….
- VIA 01 → 01 00 0C, версия протокола 12.
- Чтение таймера сна 08 00 01 → 08 00 01 07.
- Пассивное прослушивание двух HID-каналов при Fn+Space не показало пакетов.

Следовательно, простое добавление VID/PID в список SONiX не решает задачу. В открытом коде MonsGeek радиомодуль уже передаёт заряд (MD_REV_CMD_BATVOL), который сохраняется в md_info.bat и доступен через md_getp_bat(). Изначальное значение переменной равно 100, даже до получения телеметрии. Поэтому патч добавляет признак наличия реального показания и возвращает FF, пока действительного значения нет.

Мы добавили команду VIA только для чтения, не меняя существующие назначения клавиш и USB-идентификаторы.

| Поле | Байты HEX |
|---|---|
| Запрос (32 байта полезной нагрузки) | 08 00 07 и нули |
| Отчёт Windows | Report ID 00 + 32 байта (всего 33) |
| Ответ | 08 00 07 [заряд] 4D 32 01 и заполнение |
| Заряд | 00–64 HEX = 0–100%; FF = нет показаний |
| Сигнатура | 4D 32 = M2 |
| Версия формата | 01 |

На реальном устройстве получен пакет 08 00 07 64 4D 32 01 … (100%). Драйвер проверяет сигнатуру и версию, игнорирует некорректные ответы, повторяет запрос при тайм-ауте и откладывает дальнейшие запросы к неподдерживаемой прошивке. Стабильный идентификатор устройства используется для истории заряда и настроек.

Файлы: [драйвер](src/drivers/monsgeek_m2.cpp), [патч QMK](firmware/MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch), [диагностический скрипт](tools/MonsGeek-custom-battery-check.py), [тесты](tests/monsgeek_m2_driver_test.cpp), [протокол проверок и хеши](firmware/VALIDATION.md).

<a id="firmware"></a>

## 01 · Подготовка и сборка прошивки клавиатуры

> [!IMPORTANT]
> Прошивку нужно собирать и устанавливать **один раз**. Если на клавиатуре уже стоит наша проверенная модификация и BatteryHub видит заряд, переходите к [установке приложения](#app). При обновлении BatteryHub заново прошивать клавиатуру не надо.

### 1.1. Убедитесь, что у вас нужная модель, и подготовьте восстановление

| Нужно проверить | Где или как |
|---|---|
| Модель **M2 V5 VIA US ANSI** | Маркировка и [официальная страница модели](https://www.monsgeek.com/product/monsgeek-m2-v5-via-mechanical-keyboard/) |
| Раскладка ANSI, а не ISO/UK | Сверьте фактическую клавиатуру с источниками именно US ANSI |
| Официальная прошивка для восстановления | [Инструкция MonsGeek](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/) → **ANSI (US) Firmware → Download here** |
| Подготовка к возможному сбою | Исправный USB-кабель с передачей данных, запасная клавиатура, стабильное питание |

1. Скачайте официальный архив, распакуйте в отдельную папку, например `D:\MonsGeek-recovery`. В нашем тесте архив назывался `M2 V5 VIA1209.zip`, а внутри были `m2_v5_m2_v5_us_via_v4_202512090952.hex` и `qmk_toolbox_beta.exe`. Название и содержимое новой загрузки могут отличаться — проверяйте модель и ревизию.
2. Если в VIA переназначали клавиши или макросы, экспортируйте раскладку: **Save + Load → Save Current Layout**. Сохраните файл вне папки сборки.
3. Пока не запускайте прошивку. Сначала подготовьте рабочую среду и соберите два бинарника — оригинальный и изменённый.

> [!CAUTION]
> Нельзя заменять заводской файл восстановления прошивкой другой модели, даже если у неё есть QMK или VIA. В частности, M2 QMK и M2 V5 VIA — разные продукты. Открытый исходный код нашей модели основан на QMK, однако это не делает их прошивки взаимозаменяемыми. Не прошивайте ресивер. Доступность DFU не является гарантией полного восстановления.

### 1.2. Установите QMK MSYS

**QMK MSYS** — среда разработки для Windows, содержащая инструменты сборки QMK. **QMK Toolbox** — отдельная программа, которая записывает уже собранный файл в клавиатуру. Они нужны для разных задач.

1. Откройте [официальные релизы QMK MSYS](https://github.com/qmk/qmk_distro_msys/releases/latest).
2. Раскройте **Assets** и скачайте Windows-установщик QMK MSYS (файл `.exe`, не Source code ZIP). Выбирайте стабильный выпуск.
3. Запустите установщик, пройдите мастер установки. Можно оставить предложенный путь. В нашем случае использовался `D:\QMK_MSYS`; у вас он может быть другим.
4. Дождитесь окончания установки и закройте мастер.

Официальные инструкции: [QMK MSYS — Getting Started](https://msys.qmk.fm/guide.html) и [QMK — настройка среды](https://docs.qmk.fm/newbs_getting_started). Ubuntu или WSL для этого способа не нужны.

### 1.3. Запустите именно терминал QMK MSYS

1. Откройте меню **«Пуск»** Windows.
2. Введите **QMK MSYS** в строку поиска и запустите найденное приложение.
3. В открывшемся окне должно появиться приветствие `Welcome to QMK MSYS!` и приглашение оболочки с символом `$`.

Если в строке слева написано `PS C:\…>`, это PowerShell, а не QMK MSYS. Не выполняйте в нём bash-команды из этой части инструкции.

В терминале QMK MSYS выполните **по одной команде** (вводите только содержимое блоков кода, не копируйте приглашение терминала):

~~~bash
make --version
arm-none-eabi-gcc --version
git --version
~~~

Ожидается информация о GNU Make, ARM GCC и Git. В нашем тесте работали GNU Make 4.4.1 и ARM GCC 15.2.0. Если `make` не найден, проверьте, что открыли QMK MSYS, а не PowerShell. Если инструмент отсутствует и там, устраните проблему установки по официальному руководству выше. Для этого проекта мы клонируем конкретный репозиторий MonsGeek вручную, а не собираем случайную клавиатуру из стандартного дерева QMK.

### 1.4. Скачайте исходники и зафиксируйте проверенную ревизию

Создайте отдельную рабочую папку. Ниже — пример на диске D; если диска D нет, используйте `mkdir -p ~/MonsGeekBatteryWork` и `cd ~/MonsGeekBatteryWork` вместо первых двух команд.

~~~bash
mkdir -p /d/MonsGeekBatteryWork
cd /d/MonsGeekBatteryWork
~~~

> [!TIP]
> В QMK MSYS путь `/d/MonsGeekBatteryWork` соответствует `D:\MonsGeekBatteryWork` в Windows. Чтобы узнать Windows-путь текущей папки, выполните `cygpath -w "$PWD"`.

Скачайте наш форк (в нём находится патч) и **официальные исходники прошивки MonsGeek**:

~~~bash
git clone https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition.git BatteryHub-MonsGeek
git clone --branch wireless https://github.com/MonsGeek/qmk_firmware.git
~~~

Если папки уже существуют, не удаляйте их наугад и не клонируйте повторно поверх изменённых исходников. Используйте отдельную чистую копию.

~~~bash
cd qmk_firmware
git checkout 1cdb8864a8d5155c529102fb2b1f3acd35ec844a
git submodule update --init --recursive
~~~

Проверяем, что скачана нужная версия:

~~~bash
git rev-parse HEAD
git status --short --ignore-submodules=all
git submodule status
~~~

| Проверка | Что должно быть |
|---|---|
| `git rev-parse HEAD` | `1cdb8864a8d5155c529102fb2b1f3acd35ec844a` |
| `git status --short --ignore-submodules=all` | Нет неожиданных изменений основного дерева |
| `git submodule status` | Нет отсутствующих сабмодулей, неправильных коммитов и конфликтов |

Коммит закреплён намеренно: именно на нём была собрана и проверена рабочая прошивка. Windows может отмечать изменения в сабмодулях из-за CRLF. При необходимости изучите их с помощью `git submodule foreach 'git diff --ignore-cr-at-eol --stat'`. Не сбрасывайте чужие изменения и не прошивайте непроверенную сборку.

<details>
<summary><b>Как должна выглядеть структура папок</b></summary>

~~~text
D:\MonsGeekBatteryWork\
  BatteryHub-MonsGeek\
    firmware\
      MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch
    tools\
      MonsGeek-custom-battery-check.py
  qmk_firmware\
    keyboards\
    quantum\
    lib\
~~~

Папка `.build` появится внутри `qmk_firmware` после компиляции.

</details>

### 1.5. Соберите оригинальную прошивку — без изменений

Оставайтесь в QMK MSYS, в папке `qmk_firmware`. Выполните:

~~~bash
make monsgeek/m2_v5/m2_v5_us:via
~~~

В конце успешной сборки должны быть сформированы файлы `.elf`, `.bin` и `.hex`. В нашем логе:

~~~text
Linking: .build/monsgeek_m2_v5_m2_v5_us_via.elf   [OK]
Creating binary load file for flashing          [OK]
Size after: 64224 bytes
~~~

<details>
<summary><b>Предупреждения WARNINGS — когда можно продолжать?</b></summary>

В нетронутых исходниках производителя уже были предупреждения про `RGBLED_NUM`, смещение раскладки `LAYOUT` по Y на 0.25 и устаревший атрибут Python `cli._subcommand`. Они не помешали нашей сборке.

Не исправляйте их вслепую. Ошибка компиляции, неуспешная компоновка, новые необъяснимые предупреждения или неполный бинарник требуют отдельного анализа. Наличие файла BIN само по себе не подтверждает совместимость с вашим оборудованием.

</details>

Сохраните эту сборку отдельно, чтобы следующий запуск make её не перезаписал:

~~~bash
mkdir -p ../M2-V5-original && cp -n .build/monsgeek_m2_v5_m2_v5_us_via.{bin,elf,hex,map} ../M2-V5-original/
ls -lh ../M2-V5-original/
sha256sum ../M2-V5-original/monsgeek_m2_v5_m2_v5_us_via.bin
~~~

В папке должны быть четыре файла. Фигурные скобки в команде `cp` копируйте целиком. Эта копия — **самостоятельно собранный оригинал**, а не чтение заводской памяти клавиатуры; для восстановления нужен официальный файл из пункта 1.1.

### 1.6. Примените патч

В той же папке `qmk_firmware`:

~~~bash
PATCH="../BatteryHub-MonsGeek/firmware/MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch"
git apply --check "$PATCH" && echo "PATCH CHECK OK"
~~~

Если увидели `PATCH CHECK OK`, примените патч:

~~~bash
git apply "$PATCH" && echo "PATCH APPLIED OK"
git diff --stat --ignore-submodules=all
git diff --check --ignore-submodules=all
~~~

Ожидаемый результат:

~~~text
4 files changed, 22 insertions(+)
~~~

`git diff --check` в норме не выводит ничего. Если `git apply --check` вернул ошибку, не применяйте патч принудительно. Он мог быть уже применён либо исходники не совпадают.

### 1.7. Соберите кастомную прошивку и проверьте результат

~~~bash
make monsgeek/m2_v5/m2_v5_us:via
sha256sum .build/monsgeek_m2_v5_m2_v5_us_via.bin
~~~

| Контрольный параметр | Оригинал | Кастомная |
|---|---:|---:|
| Размер BIN в нашем тесте | 64 224 Б | 64 328 Б |
| Изменение | — | +104 Б |

[Полные контрольные суммы и результаты аудита](firmware/VALIDATION.md). Различия компилятора, метаданных или исходников могут изменить итоговый хеш. Если хеш не совпал с проверенным, выясните причину и не прошивайте неизвестный бинарник. Не считайте совпадение хеша доказательством совместимости другой аппаратной ревизии.

Чтобы получить точный Windows-путь к нашему файлу, выполните:

~~~bash
cygpath -w "$PWD/.build/monsgeek_m2_v5_m2_v5_us_via.bin"
~~~

Для примера из инструкции это `D:\MonsGeekBatteryWork\qmk_firmware\.build\monsgeek_m2_v5_m2_v5_us_via.bin`. **Именно этот новый BIN**, а не старый файл из `M2-V5-original`, понадобится в Toolbox.

---

<a id="flash"></a>

## 02 · Прошивка клавиатуры и проверка

> [!WARNING]
> Прежде чем продолжить: убедитесь в точном соответствии модели, наличии проверенного BIN и официальной заводской прошивки, сохраните настройки VIA. Перепрошивка экспериментальной сборки выполняется на свой страх и риск.

### 2.1. Подключение и вход в DFU

1. Закройте BatteryHub и VIA. Подключите клавиатуру к ПК напрямую через USB-кабель передачи данных. Отключите штатный ресивер от ПК.
2. Снимите колпачок Caps Lock при необходимости и поставьте переключатель под ним в среднее положение **USB**, как указано в инструкции производителя. Нажмите <kbd>Fn</kbd> + <kbd>U</kbd> для проводного режима.
3. Запустите `qmk_toolbox_beta.exe` из официального архива восстановления. Если потребуется драйвер, следуйте инструкции MonsGeek/QMK для WB32 DFU.
4. **Auto-Flash должен быть выключен.** Нажмите <kbd>Fn</kbd> + <kbd>Right Shift</kbd> + <kbd>Esc</kbd> (именно правый Shift).
5. Убедитесь, что в логе Toolbox появилось:

~~~text
WB32 DFU device connected (WinUSB): ... WB Device in DFU Mode (342D:DFA0:0100)
~~~

| Поле Toolbox | Что делать |
|---|---|
| MCU (AVR only) | Не менять: это поле для AVR, а здесь WB32 |
| Auto-Flash | Выключен |
| Flash | Пока не нажимать, сначала выбрать правильный файл |

Если загрузчик не определяется, не пытайтесь прошивать неизвестное устройство. Используйте [официальную инструкцию MonsGeek](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/) и [описание WB32 DFU в QMK](https://docs.qmk.fm/flashing.html). До начала записи из DFU можно выйти кнопкой **Exit DFU**.

### 2.2. Запись собранного BIN

1. Нажмите **Open** в Toolbox и выберите новый `monsgeek_m2_v5_m2_v5_us_via.bin` из шага 1.7. Проверьте путь, модель и размер файла. Не выбирайте `.patch`.
2. Нажмите **Flash** вручную. Не трогайте кабель и не отключайте питание до завершения записи.
3. В успешном логе нашего теста были строки:

~~~text
Download block start address: 0x08000000
Download block size: 64328 Bytes
Writing ...
OK
Download completed!
Flash complete
~~~

4. Если запись успешна и клавиатура осталась в DFU, нажмите **Exit DFU**. Дождитесь обычного определения клавиатуры Windows. При ошибке сохраните лог и не повторяйте прошивку вслепую.

### 2.3. Проверьте клавиатуру до запуска BatteryHub

- [ ] Клавиатура работает по USB, вводятся все нужные клавиши.
- [ ] Подсветка и обычные сочетания клавиш работают.
- [ ] USB-кабель отсоединён, ресивер подключён к ПК.
- [ ] Переключатель под Caps Lock в положении **Win**, клавиатура включена. Нажмите <kbd>Fn</kbd> + <kbd>Y</kbd> для 2,4 ГГц. Длительное нажатие нужно только для сопряжения, если оно потеряно.
- [ ] В беспроводном режиме работает ввод и <kbd>Fn</kbd> + <kbd>Space</kbd> вызывает штатную индикацию заряда.

Сочетания и положение переключателя сверены с [руководством M2 V5 VIA](https://file.monsgeek.com/MonsGeek_M2_V5_VIA_User_Manual.pdf).

<details>
<summary><b>VIA пишет Fetching v3 definition failed или не видит клавиатуру?</b></summary>

Это сообщение может быть вызвано отсутствием JSON-описания раскладки в базе VIA и не означает само по себе неисправность прошивки.

1. На время настройки VIA отключите ресивер, подключите клавиатуру по кабелю, поставьте переключатель в среднее положение USB и нажмите <kbd>Fn</kbd> + <kbd>U</kbd>.
2. Откройте [официальную инструкцию MonsGeek по VIA](https://www.monsgeek.com/faq/how-to-connect-m2-v5-via-version-to-via/) и скачайте ANSI V3 JSON по ссылке производителя. Если он в архиве, распакуйте его.
3. Откройте [usevia.app](https://usevia.app/) в браузере с поддержкой WebHID.
4. В **Settings** включите **Show Design tab**. Откройте **Design**, отключите **Use V2 definitions**.
5. Нажмите **Load** и выберите нужный `M2_V5_VIA_V3_ANSI.json`. Иногда требуется повторная загрузка 2–3 раза.
6. Вернитесь в **Configure**, разрешите доступ к клавиатуре при запросе браузера. При необходимости восстановите сохранённую раскладку.

Перепрошивка только из-за ошибки загрузки JSON не требуется.

</details>

### 2.4. Дополнительная диагностика процента (необязательно)

Этот шаг помогает отделить работу прошивки от работы приложения. Он ничего не прошивает и не изменяет настройки.

1. Убедитесь, что установлен Python 3. Если нет — установите с [официальной страницы Python для Windows](https://www.python.org/downloads/windows/). Для проверки откройте **обычный PowerShell** из меню «Пуск» (не QMK MSYS).
2. Клавиатура должна работать **через 2,4 ГГц, без USB-кабеля**. Закройте BatteryHub и VIA.
3. Перейдите в папку форка (измените путь, если использовали другой диск) и выполните:

~~~powershell
cd D:\MonsGeekBatteryWork\BatteryHub-MonsGeek
py -3 --version
py -3 -m pip install hidapi
py -3 .\tools\MonsGeek-custom-battery-check.py
~~~

Пример реального ответа:

~~~text
Matching collections: 1
RX: 08 00 07 64 4D 32 01 ...
RESULT: 100% (last reported sample; freshness is not guaranteed).
~~~

Значение может быть другим. Сигнатура `M2` означает, что отвечает наша модификация. `FF` с валидной сигнатурой означает отсутствие показания; отклонение команды либо отсутствие сигнатуры — не подтверждённая поддержка.

Отчёт можно открыть так:

~~~powershell
notepad "$env:TEMP\MonsGeek-custom-battery-check.txt"
~~~

Проверьте изменение процентов при обычном использовании, не разряжая клавиатуру специально до отключения. В нашем тесте отображаемое значение впоследствии снизилось со 100% до 98%.

---

<a id="app"></a>

## 03 · Установка и запуск BatteryHub Custom Edition

> [!NOTE]
> Приложение и прошивка — **два независимых компонента**. Прошивка добавляет команду чтения заряда. BatteryHub выводит полученное значение в Windows. Установщик BatteryHub не прошивает клавиатуру.

### 3.1. Установка готового приложения (рекомендуемый способ после прошивки)

Откройте [**Releases нашего форка**](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases), выберите опубликованный выпуск `monsgeek-v…` и раскройте **Assets**. Если релиз ещё не опубликован, переходите к ручной сборке ниже; не скачивайте установщик оригинального BatteryHub в расчёте на поддержку этой прошивки.

**Переход с 0.1.0–0.1.2** — один раз запустите [установщик 0.1.3](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases/tag/monsgeek-v0.1.3) поверх прежней версии. Старые сборки не знают второй ключ подписи. Следующие подписанные версии можно будет установить из трея. Для портативной копии используйте архив portable.

| Файл в релизе | Для чего |
|---|---|
| `BatteryHub-MonsGeek-Setup-<версия>.exe` | Установка или замена зарегистрированной версии |
| `BatteryHub-MonsGeek-<версия>-portable.zip` | Портативное использование без мастера установки |
| `BatteryHub-MonsGeek-<версия>-source.zip` | Исходники именно этого релиза |
| `SHA256SUMS.txt` / `SHA256SUMS.v2.sig` | Проверка целостности и подписи манифеста |

Скачивайте файлы только из этого форка. Сборки могут не иметь подписи Windows Authenticode; цифровая подпись манифеста нашего обновления — отдельная проверка, она не отключает SmartScreen.

**Портативная версия:** распакуйте весь ZIP в отдельную папку (не запускайте EXE прямо из архива). Закройте уже запущенный BatteryHub и откройте извлечённый `BatteryHub.exe`. При необходимости закрепите ярлык самостоятельно. Портативный режим не требует установки, но использует общие настройки и историю BatteryHub.

**Чистая установка:**

1. Запустите скачанный Setup. Выберите установку для своего пользователя или всех пользователей (последняя может потребовать права администратора).
2. Выберите папку, оставьте нужную настройку автозапуска и завершите мастер.
3. Откройте меню «Пуск», найдите **BatteryHub**, запустите. Убедитесь, что клавиатура в режиме 2,4 ГГц.

**Если оригинальный BatteryHub уже установлен:**

1. Не удаляйте его через старый деинсталлятор заранее — он может удалить общие настройки.
2. Пока старый экземпляр работает, запишите его путь через свойства ярлыка или PowerShell:

~~~powershell
Get-Process BatteryHub -ErrorAction SilentlyContinue | Select-Object Id,Path
~~~

После записи пути закройте старый экземпляр через меню **Выход**.

3. Запустите наш Setup **в том же режиме установки** (для пользователя или всех пользователей). Он сохраняет AppId оригинала, использует зарегистрированную папку и предыдущие параметры, если они обнаружены, и проверяет закрытие работающего процесса перед заменой.
4. Проверьте, что путь установки соответствует прежней программе; при нестандартной или портативной установке используйте ручную замену EXE ниже. После установки запускайте BatteryHub через «Пуск» как обычно.

Цель миграции — сохранить настройки, историю и автозапуск. Первый новый облачный установщик и цикл обновления ещё требуют проверки на реальном ПК. Две редакции не рассчитаны на одновременный запуск.

<details>
<summary><b>Проверить SHA-256 скачанного установщика</b></summary>

В PowerShell, в папке с файлами релиза (замените версию на свою):

~~~powershell
Get-FileHash .\BatteryHub-MonsGeek-Setup-0.1.3.exe -Algorithm SHA256
Get-Content .\SHA256SUMS.txt
~~~

Сравните строку для точного имени скачанного файла. Несовпадение — причина прекратить установку и заново проверить источник. Для проверки подлинности релизного обновления программа также требует собственную цифровую подпись манифеста.

</details>

### 3.2. Сборка BatteryHub вручную (если нет релиза или хотите собрать из исходников)

Используйте QMK MSYS, установленный в шаге 1.2; для запуска терминала см. шаг 1.3. Перейдите в папку нашего форка, **не** в `qmk_firmware`:

~~~bash
cd /d/MonsGeekBatteryWork/BatteryHub-MonsGeek
g++ -dumpmachine
windres --version
~~~

Для сборки нужен компилятор MinGW-w64 под Windows x64, ожидаемая архитектура — `x86_64-w64-mingw32`. В нашей среде также работал GNU windres 2.45.1. Если этих инструментов нет, используйте [MSYS2](https://www.msys2.org/) с терминалом MINGW64 и установите `mingw-w64-x86_64-gcc` и `make` по документации проекта.

~~~bash
VERSION="$(cat CUSTOM_VERSION)"
make -j4 VERSION="$VERSION" CHANNEL=custom
make test VERSION="$VERSION" CHANNEL=custom
~~~

Дождитесь успешной компоновки `BatteryHub.exe`. Не используйте частичный результат при ошибках сборки или тестов.

### 3.3. Первый запуск и проверка

Отключите USB-кабель от клавиатуры, подключите ресивер, выберите 2,4 ГГц (<kbd>Fn</kbd> + <kbd>Y</kbd>). Закройте VIA и старый BatteryHub, затем из папки нашей сборки в QMK MSYS выполните:

~~~bash
./BatteryHub.exe --list
~~~

В нашем тесте вывод был таким:

~~~text
WLMouse Beast MAX  [2.4 GHz receiver]  96%   (wlmouse:A880)
MonsGeek M2 V5 VIA  [2.4 GHz receiver]  100%   (monsgeek:342D:E4D3)
~~~

Затем запустите интерфейс:

~~~bash
./BatteryHub.exe
~~~

На панели задач должен появиться значок клавиатуры и её процент, рядом с другими устройствами. Нажмите правой кнопкой мыши на BatteryHub → **Обновить сейчас**. Если `--list` видит клавиатуру, а GUI нет, проверьте запущенный EXE: возможно, работает старый экземпляр.

<details>
<summary><b>Ручная замена EXE в установленной программе</b></summary>

Так мы установили первую проверенную локальную версию, не меняя ярлык и настройки. Откройте PowerShell; если папка Program Files защищена, потребуются права администратора. Укажите реальные пути к установленному и собранному EXE:

~~~powershell
$old = 'D:\Program Files\Wireless Battery\BatteryHub.exe'
$new = 'D:\MonsGeekBatteryWork\BatteryHub-MonsGeek\BatteryHub.exe'
if (!(Test-Path -LiteralPath $old) -or !(Test-Path -LiteralPath $new)) {
    throw 'Check both paths'
}
Start-Process $old -ArgumentList '--quit' -Wait
if (Get-Process BatteryHub -ErrorAction SilentlyContinue) {
    throw 'BatteryHub still running'
}
if (-not (Test-Path "$old.backup")) {
    Copy-Item $old "$old.backup" -ErrorAction Stop
}
Copy-Item $new $old -Force -ErrorAction Stop
Start-Process $old
Get-Process BatteryHub | Select-Object Id,Path
~~~

Проверьте, что запущен EXE из прежнего пути, а не из папки сборки. После этого «Пуск» и автозапуск продолжают использовать прежнюю установку. Сохраните резервный EXE до завершения проверки. При обновлении только приложения клавиатуру прошивать повторно не нужно.

</details>

### 3.4. Обновления программы

Релизная сборка `CHANNEL=custom` проверяет только [Releases этого форка](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/releases). Автоматическая проверка включается в меню приложения; обнаруженная новая версия отображается в меню. При наличии нового подписанного релиза установленная версия предлагает **Скачать и установить** с подтверждением. Неподписанный релиз не запускается встроенным апдейтером: доступна его страница для ручного скачивания.

Публичный ключ владельца добавлен в исходники; выпуск каждого следующего манифеста должен быть подписан этим ключом. Портативную копию обновляйте через ZIP. Прошивка клавиатуры никогда не обновляется автоматически.

---

<a id="recovery"></a>

## 🛠 Диагностика, ошибки и восстановление

| Проблема | Что делать |
|---|---|
| Видна только мышь | Закройте VIA и старый BatteryHub, отключите USB-кабель, включите 2,4 ГГц, подключите ресивер и пробудите клавиатуру |
| В --list клавиатура есть, а на панели задач нет | Закройте старый экземпляр через --quit, проверьте путь процесса и запустите кастомный EXE |
| Интерфейс HID 1 вместо 2 | Это проводное подключение. Для мониторинга используйте ресивер |
| FF с сигнатурой M2 / FF в начале ответа | Сигнатура M2 с байтом заряда FF — пока нет показания; ответ FF в начале пакета — неподдерживаемая команда. Не подставляйте вымышленный процент |
| Ошибка Fetching v3 definition failed | Ручная загрузка официального V3 ANSI JSON |
| Заряд кажется неизменным | Наблюдайте обычный разряд и сравните с LED-индикацией. Показание может быть устаревшим |
| Сон или отключение | BatteryHub может сохранять последнее значение до 1800 секунд. Длительное влияние опроса на сон не проверено |

Для включения диагностического журнала из QMK MSYS:

~~~bash
MONSGEEK_BATTERY_TRACE=1 ./BatteryHub.exe --list
~~~

Журнал: %TEMP%\MonsGeek-BatteryHub-trace.txt. Также можно запустить BatteryHub.exe --dump. Удалите персональные данные и сведения о посторонних устройствах перед публикацией. Для проверки парсера без клавиатуры доступен параметр --self-test Python-скрипта.

**Возврат к оригинальному BatteryHub:** закройте приложение и восстановите резервный EXE или переустановите официальный релиз. Это не меняет прошивку клавиатуры.

**Возврат к заводской прошивке:** повторите процедуру входа в DFU из шага 2.1, но в Open выберите точный официальный HEX из шага 1.1, а не наш BIN. Используйте инструкцию производителя по WB32 DFU. Самостоятельная сборка исходников не заменяет проверенный заводской файл. Если DFU недоступен либо восстановление не удаётся, обратитесь в MonsGeek. Мы проверили вход в DFU и подготовили заводской файл, но полный сценарий аппаратного восстановления не выполняли.

<a id="maintenance"></a>

## 📦 Обновления, лицензии и авторство

В меню доступны ручная проверка и автоматическая проверка обновлений этого форка. Скачать и установить обновление из приложения можно после подтверждения пользователем и проверки собственной цифровой подписи. Без настроенного публичного ключа/подписанного манифеста доступна только страница релиза. Для сопровождения ключа см. [инструкцию владельцу](docs/MONSGEEK-MAINTENANCE.md#release-signing). Установка обновлений без согласия не предусмотрена.

Это независимая редакция, не связанная с производителем и не выдаваемая за официальный релиз автора BatteryHub. Обновления оригинального проекта переносим через отдельную ветку с проверкой конфликтов и тестами; подробности в [руководстве по сопровождению](docs/MONSGEEK-MAINTENANCE.md). Исходники прошивки привязаны к конкретному коммиту и никогда не обновляются и не прошиваются автоматически.

Модификация bonaqu от 7 декабря 2026 года. BatteryHub распространяется по [GPL-3.0](LICENSE); исходные лицензии, авторство и уведомления сохранены. Патч прошивки относится к [исходникам QMK MonsGeek](https://github.com/MonsGeek/qmk_firmware/tree/1cdb8864a8d5155c529102fb2b1f3acd35ec844a), для изменённых файлов применяются условия GPL-2.0-or-later. Заводской бинарник и фирменный флешер здесь не распространяются.

Спасибо **krisgfx9**, всем участникам BatteryHub и разработчикам QMK/MonsGeek. Все возможности и список устройств исходного приложения — в [оригинальном README](README.upstream.md). О проблемах кастомной редакции сообщайте в [Issues этого форка](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/issues).

[↑ Выбор языка](#language)

</details>

---

<div align="center">

**Built on BatteryHub by [krisgfx9](https://github.com/krisgfx9). Custom Edition by [bonaqu](https://github.com/bonaqu).**

[Оригинальная документация / Upstream README](README.upstream.md) · [Проверки / Validation](firmware/VALIDATION.md) · [Лицензия / License](LICENSE)

</div>
