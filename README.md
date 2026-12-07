# BatteryHub — MonsGeek M2 V5 VIA Custom Edition

Русский по умолчанию · English available below / Английская версия — в раскрывающемся блоке.

<details>
<summary><b>🇬🇧 English — expand / collapse</b></summary>

An unofficial, open-source fork of [BatteryHub (Wireless Device Battery Monitor) by krisgfx9](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor). This edition adds battery monitoring for the **MonsGeek M2 V5 VIA US ANSI** wireless mechanical keyboard through its original **2.4 GHz USB receiver**, with a small custom QMK firmware modification.

**Hardware verified on December 7, 2026:** the owner of the tested MonsGeek M2 V5 VIA Black Piano successfully compiled and flashed the modified firmware, checked normal keyboard operation, read the battery through Python and BatteryHub, installed the modified BatteryHub in Windows, and subsequently confirmed that the displayed battery percentage decreased from 100% to 98% during ordinary use. This is one tested device, not a certification of all hardware revisions or the entire battery range.

> [!WARNING]
> This is NOT an official MonsGeek or BatteryHub release. The keyboard feature requires experimental firmware; installing the application alone will NOT add battery monitoring on the original firmware. Flash at your own risk. A wrong firmware, hardware revision, power interruption or tool failure can make your keyboard unusable and may affect warranty or support. Recovery cannot be guaranteed. Do not flash a different keyboard, an ISO/UK version, or the older M2 QMK. Do not flash the USB receiver or radio-module firmware.

## Quick navigation

- [Compatibility and what was tested](#en-compatibility)
- [How the custom protocol works](#en-protocol)
- [Build the custom keyboard firmware](#en-firmware)
- [Flash and verify the keyboard](#en-flash)
- [Install or build BatteryHub](#en-app)
- [Troubleshooting and recovery](#en-recovery)
- [Updates, source and licensing](#en-maintenance)

<a id="en-compatibility"></a>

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

<a id="en-protocol"></a>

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

<a id="en-firmware"></a>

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

<a id="en-flash"></a>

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

<a id="en-app"></a>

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

<a id="en-recovery"></a>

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

<a id="en-maintenance"></a>

## Updates, source and licensing

Manual and periodic update checks query this fork. The in-app installer is offered only with a trusted public key and signed checksum manifest, and runs only after the user confirms. Otherwise use the release page. See [owner signing instructions](docs/MONSGEEK-MAINTENANCE.md#release-signing). There is no unattended installation.

The custom app is an independent fork, not a MonsGeek product and not a release by the original BatteryHub maintainer. Upstream changes should be merged on a temporary branch and reviewed, especially driver dispatch, the firmware signature check and updater behavior. See [maintenance guide](docs/MONSGEEK-MAINTENANCE.md). The firmware source is pinned separately and is never automatically updated or flashed.

Modified by bonaqu, December 7, 2026. BatteryHub remains under [GPL-3.0](LICENSE); original notices and credits are retained. The firmware patch modifies [MonsGeek's QMK fork](https://github.com/MonsGeek/qmk_firmware/tree/1cdb8864a8d5155c529102fb2b1f3acd35ec844a), under its applicable GPL-2.0-or-later source terms. The original source and full revision are linked; the patch is separate from the desktop app. No proprietary vendor recovery binary or bundled vendor flasher is distributed here.

Huge thanks to **krisgfx9**, the BatteryHub contributors and the QMK/MonsGeek firmware contributors. Original features, supported-device list and attribution: [README.upstream.md](README.upstream.md). Report issues specific to this modification in [this fork](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./issues); do not assume upstream supports custom firmware.

</details>

<details open>
<summary><b>🇷🇺 Русский — развернуть / свернуть</b></summary>

Неофициальный открытый форк [BatteryHub (Wireless Device Battery Monitor) автора krisgfx9](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor). В этой редакции добавлено отображение уровня заряда механической клавиатуры **MonsGeek M2 V5 VIA US ANSI через штатный USB-ресивер 2,4 ГГц**. Для этого необходима небольшая модификация прошивки QMK самой клавиатуры.

**Проверено на реальном устройстве 7 декабря 2026 года:** владелец MonsGeek M2 V5 VIA Black Piano собрал и установил модифицированную прошивку, проверил работу клавиатуры, получил значение заряда через Python и BatteryHub, установил кастомное приложение в Windows и затем подтвердил снижение отображаемого процента со 100% до 98% при обычном использовании. Проверена одна клавиатура, а не все аппаратные ревизии и не весь диапазон заряда.

> [!WARNING]
> Это НЕ официальное ПО MonsGeek и НЕ официальный релиз BatteryHub. Для работы функции нужна экспериментальная прошивка клавиатуры. Установка одного приложения на заводскую прошивку не решает задачу. Прошивка выполняется **на свой страх и риск**: ошибка выбора модели или ревизии, отключение питания либо сбой инструмента могут вывести клавиатуру из строя и повлиять на гарантию. Восстановление не гарантируется. Не прошивайте другую модель, ISO/UK-версию или старую M2 QMK. Не прошивайте USB-ресивер и радиомодуль.

## Содержание

- [Совместимость и реальные проверки](#compatibility)
- [Как работает протокол](#protocol)
- [Сборка кастомной прошивки](#firmware)
- [Прошивка и проверка](#flash)
- [Установка и сборка BatteryHub](#app)
- [Устранение ошибок и восстановление](#recovery)
- [Обновления, исходники и лицензии](#maintenance)

<a id="compatibility"></a>

## Совместимость и результаты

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

## Как мы решили проблему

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

## Шаг 1. Сборка прошивки клавиатуры (Windows)

Прежде всего прочитайте предупреждение. Убедитесь по маркировке и документации, что у вас именно M2 V5 VIA US ANSI, а не другая модель/ревизия.

1. Скачайте официальную прошивку восстановления **M2 V5 VIA US ANSI** и Toolbox по [инструкции MonsGeek](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/). Сохраните архив и официальный HEX отдельно от сборок. В проверенном архиве M2 V5 VIA1209.zip содержался файл m2_v5_m2_v5_us_via_v4_202512090952.hex. У производителя в будущем файл может измениться; не используйте неподходящий вариант.
2. Если меняли назначения клавиш, экспортируйте раскладку VIA (Save + Load → Save Current Layout). Подготовьте вторую клавиатуру.
3. Установите [QMK MSYS](https://github.com/qmk/qmk_distro_msys/releases/latest). Запустите именно терминал **QMK MSYS**, не PowerShell. Проверенная среда: GNU Make 4.4.1, arm-none-eabi-gcc 15.2.0, QMK 0.26.0.
4. Скачайте наш форк и официальный репозиторий прошивки. Для воспроизводимости используем конкретный коммит, на котором собирали проверенную прошивку:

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

При неожиданных изменениях основного дерева или несовпадении коммитов сабмодулей остановитесь. Windows может отмечать изменения окончаний строк CRLF; сначала выясните причину, а не сбрасывайте изменения вслепую.

5. Сначала соберите нетронутые исходники и сохраните файлы:

~~~bash
make monsgeek/m2_v5/m2_v5_us:via
mkdir -p ../M2-V5-original
cp -n .build/monsgeek_m2_v5_m2_v5_us_via.{bin,elf,hex,map} ../M2-V5-original/
ls -lh ../M2-V5-original/
~~~

В проверенной сборке BIN весил 64 224 байта. Предупреждения RGBLED_NUM, смещение LAYOUT на 0.25 и устаревший атрибут Python CLI присутствовали и до патча. Это резервная копия самостоятельно собранной оригинальной версии, **не дамп установленной заводской прошивки**.

6. Проверьте и примените патч, затем соберите изменённую версию:

~~~bash
PATCH="../BatteryHub-MonsGeek/firmware/MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch"
git apply --check "$PATCH" && git apply "$PATCH"
git diff --stat --ignore-submodules=all
git diff --check --ignore-submodules=all
make monsgeek/m2_v5/m2_v5_us:via
sha256sum .build/monsgeek_m2_v5_m2_v5_us_via.bin
~~~

Ожидаются 22 добавленные строки в четырёх файлах. Наша экспериментальная сборка — 64 328 байт (+104 байта). Сверьте результат с [контрольными хешами](firmware/VALIDATION.md). Другой компилятор или метаданные могут менять результат; при неожиданных отличиях, новых предупреждениях или ошибках не прошивайте устройство без анализа.

<a id="flash"></a>

## Шаг 2. Прошивка и проверка (на свой риск)

- Убедитесь в наличии правильного официального HEX для восстановления и ознакомьтесь с [инструкцией MonsGeek именно для M2 V5 VIA](https://www.monsgeek.com/faq/how-to-fix-double-click-issue-on-m2-v5-via-keyboard/) и [документацией QMK WB32 DFU](https://docs.qmk.fm/flashing.html).
- Закройте BatteryHub и VIA. Подключите клавиатуру напрямую исправным USB-кабелем передачи данных, отключите ресивер. Переключатель под Caps Lock установите в среднее положение, выберите проводной режим. Запустите Toolbox из заводского архива. Отключите Auto-Flash.
- Нажмите Fn + правый Shift + Esc. В нашем тесте Toolbox обнаружил WB32 DFU (WinUSB), VID:PID 342D:DFA0. Если режим загрузчика/модель не совпадают, остановитесь.
- Выберите файл .build/monsgeek_m2_v5_m2_v5_us_via.bin из кастомной сборки **только после проверки модели и результата сборки**. Нажмите Flash вручную. Не отключайте питание и кабель. После подтверждения успешной записи при необходимости Exit DFU. При ошибке сохраните лог и не повторяйте прошивку вслепую.
- Проверьте клавиши и подсветку сначала по кабелю, затем отключите кабель, подключите ресивер и выберите 2,4 ГГц. Проверьте Fn+Space и возможность настройки VIA.
- Если VIA сообщает Fetching v3 definition failed, используйте [официальный V3 JSON и инструкцию производителя](https://www.monsgeek.com/faq/how-to-connect-m2-v5-via-version-to-via/). В Settings включите Show Design tab, во вкладке Design отключите Use V2 definitions и загрузите точный JSON ANSI. Повторная загрузка иногда необходима.
- При закрытых BatteryHub и VIA запустите в PowerShell из папки форка:

~~~powershell
py -3 -m pip install hidapi
py -3 .\tools\MonsGeek-custom-battery-check.py
~~~

Скрипт должен вернуть валидный ответ с M2, процент либо сообщение об отсутствии показаний. Отчёт сохраняется во временный каталог. Используйте клавиатуру нормально, наблюдая изменение процентов; не разряжайте аккумулятор специально до полного отключения.

<a id="app"></a>

## Шаг 3. Установка BatteryHub Custom Edition

Готовые сборки ищите во вкладках [Actions](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./actions) и [Releases](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./releases). Используйте только сборки этого форка, а не оригинальный BatteryHub в расчёте на поддержку кастомного протокола. Установщик приложения не прошивает клавиатуру.

Форк сохраняет возможности оригинального приложения и все прежние драйверы. Проверка обновлений в сборке CHANNEL=custom обращается **только к релизам этого форка** (теги monsgeek-v…). Обновление оригинального BatteryHub не будет предложено. Установка из приложения доступна лишь при наличии публичного ключа владельца и валидной подписи SHA256SUMS.txt.sig; неподписанные сборки можно скачать вручную. Прошивка клавиатуры не обновляется автоматически.

Сборка вручную: установите MinGW-w64 и Make (в нашей среде QMK MSYS они уже были), откройте QMK MSYS в корне этого репозитория.

~~~bash
g++ -dumpmachine
windres --version
make -j4 VERSION=0.1.0 CHANNEL=custom
make test VERSION=0.1.0 CHANNEL=custom
./BatteryHub.exe --list
~~~

При закрытых старых экземплярах BatteryHub и VIA, без USB-кабеля клавиатуры и с активным ресивером мы получили:

~~~text
WLMouse Beast MAX  [2.4 GHz receiver]  96%   (wlmouse:A880)
MonsGeek M2 V5 VIA  [2.4 GHz receiver]  100%   (monsgeek:342D:E4D3)
~~~

Запустите новый BatteryHub.exe. Можно использовать установщик Custom Edition после успешной публикации сборки. Он сохраняет идентификатор оригинального приложения (AppId), прежний режим установки и папку, если зарегистрированная установка обнаружена. Закрывает старый экземпляр перед заменой. Не предназначен для параллельной установки двух редакций. Проверьте прежний путь установки; при портативной или нестандартной установке используйте ручную замену EXE ниже. Новая версия приложения не прошивает клавиатуру.

Если BatteryHub уже установлен, можно заменить только EXE, как в нашем тесте. Сначала закройте программу, сохраните копию старого файла и используйте реальные пути на своём ПК. PowerShell от администратора нужен только при отсутствии прав записи в папку установки:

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

При замене EXE ярлык «Пуск», автозапуск, настройки и история остаются на прежних местах. Не удаляйте оригинальное приложение через деинсталлятор заранее, если важно сохранить настройки: он может удалить общие настройки. Не запускайте две версии одновременно. Деинсталлятор нашей редакции сохраняет общие настройки и историю.

<a id="recovery"></a>

## Диагностика, ошибки и восстановление

| Проблема | Что делать |
|---|---|
| Видна только мышь | Закройте VIA и старый BatteryHub, отключите USB-кабель, включите 2,4 ГГц, подключите ресивер и пробудите клавиатуру |
| В --list клавиатура есть, а на панели задач нет | Закройте старый экземпляр через --quit, проверьте путь процесса и запустите кастомный EXE |
| Интерфейс HID 1 вместо 2 | Это проводное подключение. Для мониторинга используйте ресивер |
| FF или нет сигнатуры M2 | Штатная/неподдерживаемая прошивка или отсутствие ответа. Не подставляйте вымышленный процент |
| Ошибка Fetching v3 definition failed | Ручная загрузка официального V3 ANSI JSON |
| Заряд кажется неизменным | Наблюдайте обычный разряд и сравните с LED-индикацией. Показание может быть устаревшим |
| Сон или отключение | BatteryHub может сохранять последнее значение до 1800 секунд. Длительное влияние опроса на сон не проверено |

Для включения диагностического журнала из QMK MSYS:

~~~bash
MONSGEEK_BATTERY_TRACE=1 ./BatteryHub.exe --list
~~~

Журнал: %TEMP%\MonsGeek-BatteryHub-trace.txt. Также можно запустить BatteryHub.exe --dump. Удалите персональные данные и сведения о посторонних устройствах перед публикацией. Для проверки парсера без клавиатуры доступен параметр --self-test Python-скрипта.

**Возврат к оригинальному BatteryHub:** закройте приложение и восстановите резервный EXE или переустановите официальный релиз. Это не меняет прошивку клавиатуры.

**Возврат к заводской прошивке:** используйте только правильный официальный HEX и инструкцию производителя по WB32 DFU. Самостоятельная сборка исходников не заменяет проверенный заводской файл. Если DFU недоступен либо восстановление не удаётся, обратитесь в MonsGeek. Мы проверили вход в DFU и подготовили заводской файл, но полный сценарий аппаратного восстановления не выполняли.

<a id="maintenance"></a>

## Обновления, лицензии и авторство

В меню доступны ручная проверка и автоматическая проверка обновлений этого форка. Скачать и установить обновление из приложения можно после подтверждения пользователем и проверки собственной цифровой подписи. Без настроенного публичного ключа/подписанного манифеста доступна только страница релиза. Для сопровождения ключа см. [инструкцию владельцу](docs/MONSGEEK-MAINTENANCE.md#release-signing). Установка обновлений без согласия не предусмотрена.

Это независимая редакция, не связанная с производителем и не выдаваемая за официальный релиз автора BatteryHub. Обновления оригинального проекта переносим через отдельную ветку с проверкой конфликтов и тестами; подробности в [руководстве по сопровождению](docs/MONSGEEK-MAINTENANCE.md). Исходники прошивки привязаны к конкретному коммиту и никогда не обновляются и не прошиваются автоматически.

Модификация bonaqu от 7 декабря 2026 года. BatteryHub распространяется по [GPL-3.0](LICENSE); исходные лицензии, авторство и уведомления сохранены. Патч прошивки относится к [исходникам QMK MonsGeek](https://github.com/MonsGeek/qmk_firmware/tree/1cdb8864a8d5155c529102fb2b1f3acd35ec844a), для изменённых файлов применяются условия GPL-2.0-or-later. Заводской бинарник и фирменный флешер здесь не распространяются.

Спасибо **krisgfx9**, всем участникам BatteryHub и разработчикам QMK/MonsGeek. Все возможности и список устройств исходного приложения — в [оригинальном README](README.upstream.md). О проблемах кастомной редакции сообщайте в [Issues этого форка](https://github.com/bonaqu/BatteryHub-MonsGeekM2V5VIACutomEd./issues).

</details>

---

[Документация оригинального проекта / Original BatteryHub documentation](README.upstream.md)
