# BatteryHub — MonsGeek M2 V5 VIA Custom Edition

[English](README.en.md) · [Русский](README.md) · [Original BatteryHub documentation](README.upstream.md)

An unofficial, open-source fork of [BatteryHub (Wireless Device Battery Monitor) by krisgfx9](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor). This edition adds battery monitoring for the **MonsGeek M2 V5 VIA US ANSI** wireless mechanical keyboard through its original **2.4 GHz USB receiver**, with a small custom QMK firmware modification.

**Hardware verified on December 7, 2026:** the owner of the tested MonsGeek M2 V5 VIA Black Piano successfully compiled and flashed the modified firmware, checked normal keyboard operation, read the battery through Python and BatteryHub, installed the modified BatteryHub in Windows, and subsequently confirmed that the displayed battery percentage decreased from 100% to 98% during ordinary use. This is one tested device, not a certification of all hardware revisions or the entire battery range.

> [!WARNING]
> This is NOT an official MonsGeek or BatteryHub release. The keyboard feature requires experimental firmware; installing the application alone will NOT add battery monitoring on the original firmware. Flash at your own risk. A wrong firmware, hardware revision, power interruption or tool failure can make your keyboard unusable and may affect warranty or support. Recovery cannot be guaranteed. Do not flash a different keyboard, an ISO/UK version, or the older M2 QMK. Do not flash the USB receiver or radio-module firmware.

## 🧭 Start here

| Your situation | Go to |
|---|---|
| Keyboard still has stock firmware | [01 · Build](#firmware) → [02 · Flash](#flash) → [03 · Install](#app) |
| Custom firmware already installed | [03 · Install BatteryHub](#app) |
| Missing battery readings or VIA issues | [Troubleshooting and recovery](#recovery) |
| Curious how it works | [Protocol and development](#protocol) |

## Quick navigation

- [Compatibility and what was tested](#compatibility)
- [How the custom protocol works](#protocol)
- [Build the custom keyboard firmware](#firmware)
- [Flash and verify the keyboard](#flash)
- [Install or build BatteryHub](#app)
- [Troubleshooting and recovery](#recovery)
- [Updates, source and licensing](#maintenance)

<a id="compatibility"></a>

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

<a id="protocol"></a>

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

<a id="firmware"></a>

## 01 · Prepare and build the keyboard firmware

> [!IMPORTANT]
> Build and flash the firmware **once**. If the tested modification is already installed and BatteryHub displays the keyboard's battery, skip to [desktop installation](#app). Updating BatteryHub does not require reflashing the keyboard.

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

<a id="flash"></a>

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

<a id="app"></a>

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

<a id="recovery"></a>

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

<a id="maintenance"></a>

## 📦 Updates, source and licensing

Manual and periodic update checks query this fork. The in-app installer is offered only with a trusted public key and signed checksum manifest, and runs only after the user confirms. Otherwise use the release page. See [owner signing instructions](docs/MONSGEEK-MAINTENANCE.md#release-signing). There is no unattended installation.

The custom app is an independent fork, not a MonsGeek product and not a release by the original BatteryHub maintainer. Upstream changes should be merged on a temporary branch and reviewed, especially driver dispatch, the firmware signature check and updater behavior. See [maintenance guide](docs/MONSGEEK-MAINTENANCE.md). The firmware source is pinned separately and is never automatically updated or flashed.

Modified by bonaqu, December 7, 2026. BatteryHub remains under [GPL-3.0](LICENSE); original notices and credits are retained. The firmware patch modifies [MonsGeek's QMK fork](https://github.com/MonsGeek/qmk_firmware/tree/1cdb8864a8d5155c529102fb2b1f3acd35ec844a), under its applicable GPL-2.0-or-later source terms. The original source and full revision are linked; the patch is separate from the desktop app. No proprietary vendor recovery binary or bundled vendor flasher is distributed here.

Huge thanks to **krisgfx9**, the BatteryHub contributors and the QMK/MonsGeek firmware contributors. Original features, supported-device list and attribution: [README.upstream.md](README.upstream.md). Report issues specific to this modification in [this fork](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACustomEdition/issues); do not assume upstream supports custom firmware.
