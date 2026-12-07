# Firmware and hardware validation / Проверка прошивки

Date / Дата: 2026-12-07. One owner-tested MonsGeek M2 V5 VIA Black Piano, US ANSI, Windows 11 x64, original 2.4 GHz receiver. This is a technical record, not a certification. / Проверено на одном устройстве, не на всех ревизиях.

## Exact source

- QMK manufacturer source: https://github.com/MonsGeek/qmk_firmware
- Branch: wireless
- Commit: 1cdb8864a8d5155c529102fb2b1f3acd35ec844a
- Build: make monsgeek/m2_v5/m2_v5_us:via
- QMK 0.26.0; GNU Make 4.4.1; arm-none-eabi-gcc 15.2.0
- Patch: [MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch](MonsGeek-M2-V5-QMK-battery-EXPERIMENTAL.patch)
- Patch Git blob: 02097a9031fc0977ffc30c45d21a6f2527ce8552
- Driver Git blob: da3967a3313e9535fc4620be9567b5a2e709f190
- Diagnostic Git blob: 80b5c9f16626398971d1d7f9ede565102760c990

## SHA-256 reference values from the actual local build archives

| File / Файл | Size, bytes | SHA-256 |
|---|---:|---|
| Unmodified QMK BIN | 64224 | 14c159b0017956506482f26bf92df76c8248a9a62cf736afa969c39e6d2a2e79 |
| Unmodified QMK HEX | 180694 | 1549b69ba6bc418ee805a7f404ae14d07db762397a06c5f2a3958eb8f3bf9422 |
| Modified QMK BIN | 64328 | 677b897fcaccd1c930a387586fc8d4491845141ee743bda9bb7a008ca8437728 |
| Modified QMK HEX | 180993 | 33ecf22ac69333eb412044c5d4d010329839a27ffc0ea951bfd63e46c3351a5c |
| Official vendor recovery HEX, m2_v5_m2_v5_us_via_v4_202512090952.hex | 193811 | e1cd465c90ed26a4b7253ec5a64e30585601d9a0ec08962ef99f87e54d2dbf4b |
| QMK patch | 2783 | abd5db15d5477e048893276bf932b191d4939dd27331c960887a1441b3e78430 |
| Python diagnostic | 4000 | bed4dfeef51f3a0a025b95896a8ee0ffb66bbdb4198a0cd1d5b4c567c4b4266a |

The hashes identify the inspected local files; they are not vendor signatures. Different toolchains and build timestamps can change a generated binary. No binary firmware is distributed in this repository. Do not use a hash alone to establish compatibility.

## Hardware observations

~~~text
Stock receiver: 342D:E4D3  IF=2  FF60:0061  In=33 Out=33 Feat=0
Stock SONiX request 20 01 … 21 -> FF 01 … 21 (twice)
Stock VIA version 01 -> 01 00 0C
Stock alternative getter 08 00 07 -> FF 00 07
Modified getter 08 00 07 -> 08 00 07 64 4D 32 01 …
WLMouse Beast MAX  [2.4 GHz receiver]  96%   (wlmouse:A880)
MonsGeek M2 V5 VIA  [2.4 GHz receiver]  100%   (monsgeek:342D:E4D3)
~~~

- Both original and modified QMK builds completed without compilation errors; the existing warnings remained.
- The owner entered WB32 DFU, flashed the modified BIN, checked normal operation and verified the custom getter with a Python probe and the native Windows BatteryHub driver.
- Taskbar display worked after replacing the installed BatteryHub EXE. The owner subsequently confirmed discharge dynamics: the taskbar reading decreased from 100% to 98% during ordinary use.
- Wired Raw HID was identified as interface 1, receiver Raw HID as interface 2. The driver deliberately limits polling to the latter.
- VIA automatic definition lookup reported an error; use the official manual V3 JSON instructions.
- Not yet verified: precise absolute accuracy/full 0–100% calibration, charging state, long-term polling impact on sleep and battery life, a full hardware rollback, other layouts/revisions, Linux, wired battery reporting and Bluetooth. Freshness of a returned sample is not guaranteed.

Only the original owner-tested driver and firmware patch are hardware-verified. A new CI-generated desktop binary still needs the ordinary smoke test on actual hardware.
