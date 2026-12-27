# Custom Edition changelog / История изменений

## 0.1.4 · 2026-12-27

- Add a recovery public key alongside the existing owner keys. The 0.1.3 signer signs this transition release. Use **Update available → Download and install** in 0.1.3. No user keys, passwords or firmware changes are required.

**RU** · Добавлен резервный открытый ключ для проверки будущих обновлений. Выпуск подписан действующим ключом 0.1.3. В трее выберите «Доступно обновление» → «Скачать и установить». Пользователям не нужны ключи, пароли или новая прошивка.

## 0.1.3 · 2026-12-27

- Add a second trusted owner key. Windows signs the release manifest locally using a non-exportable user key. The installer and the update helper still require the original signature and SHA-256 checks.
- Prepare releases as drafts until the owner adds the manifest signature. The new signature asset is `SHA256SUMS.v2.sig`. Versions 0.1.0–0.1.2 need one manual upgrade to trust this signer.
- Keep real MonsGeek M2 percentage changes in history between regular samples, at most once per minute. Polling frequency and firmware are unchanged.

**RU** · Для перехода с 0.1.0–0.1.2 один раз запустите установщик 0.1.3 вручную поверх установленной версии. После этого трей сможет проверять обновления с новой подписью. История сохраняет изменения заряда M2 между обычными точками графика, максимум раз в минуту. Частота опроса и прошивка не менялись.

## 0.1.2

- Use consistent Russian battery wording, including Battery tracking and Default battery alert.
- Back off idle discovery and repeated receiver requests for isolated MonsGeek and WLMouse receivers; force manual/device-event refreshes. Cached values are not new observations.
- Show the receiver-response time separately from the unknown sample age of the MonsGeek protocol.
- Correct seven-day graph range and use true time coordinates and visible gaps in history/hover/dashboard charts.

- Complete all 20 bundled language catalogs (414 required keys each), preserve automatic language selection and enforce full coverage in CI.
- Add a native settings center with seven sections, synchronized with the original context menu, including local copyable diagnostics, live refresh, monitor/vertical taskbar controls and RTL mirroring.
- Improve update status and display the source, installation location and download size; keep mandatory signature and hash verification.
- Add responsive dashboard cards, scrollable content, persistent 80–150% scaling, two more widget styles, per-device color presets and wrapped hover text.

**RU:** центр настроек, диагностика, оформление устройств, масштабирование панели, единая терминология, адаптивный опрос, достоверность показаний, реальная временная шкала и разрывы графиков.

## 0.1.1

- Complete the built-in Russian UI catalog, including taskbar menu, freshness, forecast labels, dashboard and notifications; keep source English, Windows automatic selection and user language overrides.
- Refresh open dashboard/history/report windows on language change and localize known driver details only for presentation.
- Add localization coverage and language-selection regression tests.

- Identify the Custom Edition in the Windows context menu and executable metadata.
- Repair inherited Linux CMake linking, input-report control method and package file paths; run Linux assertions even in Release configuration.
- Align Linux package version with CUSTOM_VERSION.
- Add a hosted Windows installer migration regression: check the real 0.1.0 release manifest signature against the owner's public key, then verify the installed path, startup entry, settings, history and updater-mode installer flags.
- No changes to the tested keyboard firmware patch or MonsGeek battery protocol.

**RU:** явное обозначение кастомной редакции в меню Windows и свойствах EXE; восстановление Linux-сборки и упаковки; дополнительная проверка подлинности релиза 0.1.0 и миграции установленного приложения в CI. Прошивка и драйвер MonsGeek не менялись. Полная проверка обновления из GUI на реальном ПК выполняется отдельно.

## 0.1.0 — 2026-12-07

- Add support for MonsGeek M2 V5 VIA US ANSI on the stock 2.4 GHz receiver with the separate custom QMK firmware.
- Add independent signed update channel, installer/portable build and bilingual documentation.
- Windows release CI succeeded; the owner-tested prototype reported 100% and later 98%.
- Owner uploaded the signature asset after release publication. The 0.1.1 CI independently verifies it.
