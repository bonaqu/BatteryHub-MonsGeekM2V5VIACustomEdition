#!/usr/bin/env python3
"""Check all statically discoverable Windows UI keys and audited dynamic labels.

English is the source. Never translate stable device names, protocol identifiers,
JSON/CLI diagnostics, or user-generated text. Dynamic driver values have their
own explicit coverage list; use --all-languages to require full coverage in every bundled catalog.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
PLACEHOLDER = re.compile(r"\{[A-Za-z_][A-Za-z_0-9]*\}")
LIT = r'L"((?:\\.|[^"\\])*)"'
LITS = r'(?:L"(?:\\.|[^"\\])*"\s*)+'
# C++ comment removal must preserve // inside quoted URLs and other strings.
TOKEN = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|(?:L|u8|u|U)?"(?:\\.|[^"\\])*"|(?:L|u|U)?\'(?:\\.|[^\'\\])*\'')
CALLS = [
    re.compile(r'\b(?:T|TF|SetStatusKey|Error)\s*\(\s*(' + LITS + r')'),
    re.compile(r'\bShowMessage\s*\(\s*owner,\s*(' + LITS + r')'),
    re.compile(r'\bAddLabel\(\s*(?:L"STATIC"|WC_BUTTONW),\s*(' + LITS + r')'),
]
# These are source-language keys passed by variables, not by direct literal calls.
DYNAMIC = """
Battery almost empty
Battery critically low
{name} is at {percent}%. Charge it now.
Latest
Lowest
Highest
Change
Readings
left
right
above
below
mouse
keyboard
headset
controller
other
L
R
case
Left
Right
Case
Full
Good
Medium
Low
Critical
Empty
Charging
2.4 GHz dongle
2.4 GHz dongle or USB
2.4 GHz receiver
2.4 GHz receiver / USB
2.4 GHz receiver or USB
2.4 GHz receiver (battery over Bluetooth LE)
2.4 GHz transmitter
Base station
BT600 adapter
Corsair receiver
Jabra Link dongle
Logitech receiver
Razer receiver
USB / Bluetooth
USB base station
USB cable
USB dongle
USB
UWB base station
Wireless adapter
Bluetooth
Bluetooth LE
HID
HeadsetControl
LIGHTSPEED
Phone Link
PlayStation Link adapter
ROG Omni Receiver
Switch mode
Xbox Wireless
Xbox Wireless / Bluetooth
unplug the dongle and plug it back in
Connect the headset over Bluetooth once to calibrate the estimate
Last Bluetooth reading
docked
docked, Astro Command Center
Unknown device
Current version: {version}
On
Off
Blue
Green
Purple
Orange
Pink
Teal
Red
Silver
""".strip().splitlines()
# Exact unchanged labels are intentional: standards, product/protocol names,
# not untranslated English UI text.
NEUTRAL = {
    "USB", "USB / Bluetooth", "Bluetooth", "Bluetooth LE", "HID", "HeadsetControl",
    "LIGHTSPEED", "Xbox Wireless", "Xbox Wireless / Bluetooth",
}
def decode(value):
    # The language reader accepts \n and escaped backslashes.
    return re.sub(r'\\(.)', lambda m: '\n' if m[1] == 'n' else m[1], value)

def catalog(path, allow_empty):
    result = {}
    for lineno, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        line = line.strip()
        if not line or line.startswith(("#", "@")):
            continue
        match = re.fullmatch(r'(.*?)\s+=\s*(.*)', line)
        if not match:
            raise ValueError(f"{path.name}:{lineno}: malformed entry")
        key, value = map(lambda s: decode(s.strip()), match.groups())
        if key in result:
            raise ValueError(f"{path.name}:{lineno}: duplicate key {key!r}")
        if not key or (not value and not allow_empty):
            raise ValueError(f"{path.name}:{lineno}: missing key or translation")
        result[key] = value
    return result

def source_keys():
    result = set(DYNAMIC)
    for path in sorted((ROOT / "src").glob("*")):
        if path.suffix not in (".cpp", ".h"):
            continue
        source = path.read_text(encoding="utf-8-sig")
        source = TOKEN.sub(lambda m: "\n" * m[0].count("\n") if m[0].startswith(("//", "/*")) else m[0], source)
        for pattern in CALLS:
            for match in pattern.finditer(source):
                key = decode("".join(re.findall(LIT, match[1])))
                if key:
                    if key != key.strip():
                        raise ValueError(f"{path.name}: leading/trailing whitespace cannot be a translation key: {key!r}")
                    result.add(key)
    return result

def main():
    ru = catalog(ROOT / "lang" / "ru.txt", False)
    template = catalog(ROOT / "lang" / "_template.txt", True)
    required = source_keys() | set(template)
    missing = sorted(required - ru.keys())
    absent_template = sorted(required - template.keys())
    wrong = [key for key, value in ru.items() if sorted(PLACEHOLDER.findall(key)) != sorted(PLACEHOLDER.findall(value))]
    unchanged = [key for key, value in ru.items() if key == value and key not in NEUTRAL]
    # The dashboard paints all app-owned captions via T()/TF(), not English literals.
    dashboard = (ROOT / "src" / "dashboard.cpp").read_text(encoding="utf-8")
    direct = [s for s in re.findall(r'\bText\(\s*(?:dc|memDC),\s*L"([^"]+)"', dashboard) if any(c.isalpha() for c in s)]
    if missing or absent_template or wrong or unchanged or direct:
        for label, entries in [("Missing Russian", missing), ("Missing template", absent_template),
                               ("Placeholder mismatch", wrong), ("Untranslated key", unchanged),
                               ("Hardcoded dashboard caption", direct)]:
            for entry in entries:
                print(f"{label}: {entry}", file=sys.stderr)
        return 1
    print(f"PASS: {len(ru)} Russian catalog keys; {len(required)} required keys, exact placeholders, no direct English dashboard captions.")
    incomplete = False
    for path in sorted((ROOT / "lang").glob("*.txt")):
        if path.name.startswith("_") or path.name == "ru.txt":
            continue
        try:
            values = catalog(path, True)
        except ValueError as exc:
            print(f"{path.stem}: {exc}", file=sys.stderr)
            return 1
        absent = sorted(key for key in required if not values.get(key))
        mismatched = [key for key, value in values.items() if value and sorted(PLACEHOLDER.findall(key)) != sorted(PLACEHOLDER.findall(value))]
        if mismatched:
            print(f"{path.stem}: placeholder mismatch: {mismatched}", file=sys.stderr)
            return 1
        print(f"{path.stem}: {len(required)-len(absent)}/{len(required)} keys; {len(absent)} missing")
        if absent:
            incomplete = True
            if "--all-languages" in sys.argv:
                for key in absent:
                    print(f"{path.stem}: missing: {key}", file=sys.stderr)
    return 1 if incomplete and "--all-languages" in sys.argv else 0

if __name__ == "__main__":
    sys.exit(main())
