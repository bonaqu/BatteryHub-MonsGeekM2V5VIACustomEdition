# Localization / Локализация

The Custom Edition keeps the upstream language model: English is the canonical UI source, Russian and other language packs are bundled, and the empty saved language choice follows the Windows preferred UI language list. The original registry setting `Software\WirelessBattery\Language` and user-language override directories are unchanged.

## 0.1.1

- 373 entries in 0.1.1 in the built-in Russian dictionary, including menu, graph captions, freshness, alerts, dashboard, connection labels, known dynamic driver details and update messages.
- Open dashboard, history and report windows refresh when the active language changes. The report retains existing form data and does not send anything during a language change.
- The displayed duration and drain units follow the selected language. Device names, user aliases, stable keys, diagnostics and the machine-readable output retain their canonical values.
- Native Windows system UI, product names, USB/HID/Bluetooth identifiers, user-supplied strings, and externally returned diagnostic/report text are not translated by this app.
- A user-supplied language file may override the bundled translation, just as in upstream.

## Checks

`python scripts/check-localization.py` checks direct UI source keys, the audited dynamic label list, template parity, duplicate keys and named placeholders. Windows `make test` also tests the actual embedded Russian resource, explicit English, the same automatic Windows-language matching rules using deterministic inputs, translation formatting and user language overrides. It does not assert pixel-perfect layout or physically exercise every device model.

## По-русски

Английский остаётся исходным языком интерфейса. Русский и другие языки берутся из встроенных словарей, автоматический режим — из списка предпочитаемых языков интерфейса Windows. Сохранён прежний параметр реестра, а пользовательские словари по-прежнему могут переопределять встроенные фразы. При смене языка обновляются открытые окна истории, панели устройств и отчёта, без изменения данных устройств.

Системные надписи Windows, имена моделей и пользовательские названия, идентификаторы протоколов, диагностические данные и внешние ответы не переводятся. Автоматические тесты проверяют полноту статических ключей и перечисленных динамических фраз, но не заменяют визуальную проверку всех экранов и устройств.

## 0.1.2 coverage audit

All 20 bundled translation catalogs contain the 414 required UI phrases. English remains the source language. CI now runs `python scripts/check-localization.py --all-languages` to reject missing entries or changed placeholders, and the Windows resource test exercises every built-in language. Existing translations and custom overrides remain intact. Identical protocol/product names and shared terminology are intentional. Full catalog coverage does not replace native-speaker review or real-device visual testing.
