# Custom Edition maintenance / Сопровождение

This fork preserves upstream BatteryHub's GPL-3.0 license, existing drivers, settings identity and history. The upstream README snapshot is retained in README.upstream.md. The custom desktop application uses the test update channel: upstream automatic updates must not overwrite the added driver. It does not have a signed automatic updater of its own.

## Build and release

- Version for this edition: CUSTOM_VERSION, independent of upstream release numbering.
- Build Windows x64 with the existing MinGW-w64 Makefile, using CHANNEL=test.
- The automated build must run the full upstream test suite, the MonsGeek C++ fake-HID regression and the Python diagnostic self-test before packaging. Artifacts are unsigned and intended as experimental releases; verify SHA256SUMS.txt.
- A release must include the desktop corresponding source (the exact tagged commit and build scripts), LICENSE and third-party notices, plus the bundled HeadsetControl corresponding source if included. The separate QMK patch and pinned source are documented in firmware/VALIDATION.md. No automated flashing.
- Review installer behavior: shared AppId/settings are retained deliberately to allow replacing the installed edition. Do not run original and custom GUI instances in parallel. Do not remove shared settings unintentionally.
- Never mark an upstream build channel stable in this fork. Never reuse the upstream update signing key or its release webhooks.

## Sync upstream (manual, reviewable)

Run from a clean local clone of the fork. Do not force-push main or merge unrelated updates straight into production.

~~~bash
git switch main
git pull --ff-only origin main
git remote -v
git remote add upstream https://github.com/krisgfx9/Wireless-Device-Battery-Monitor.git
git fetch upstream main
git switch -c sync/upstream-review
git merge --no-ff upstream/main
~~~

If upstream already exists, skip remote add. Choose a new branch name if it exists. Resolve conflicts manually, preserving:

- src/drivers/monsgeek_m2.cpp and its declared poller and call in the Windows driver dispatch;
- exact receiver match (342D:E4D3, interface 2, FF60:0061, 33/33/0), M2/version signature and invalid/no-reading checks;
- C++ and Python regression tests, firmware patch and bilingual documentation;
- non-official update channel, distinct custom releases and original attribution.

Do not silently replace the pinned keyboard source; a firmware change is a separate review and hardware-test project.

~~~bash
make -j4 VERSION=0.1.0 CHANNEL=test
make test VERSION=0.1.0 CHANNEL=test
python tools/MonsGeek-custom-battery-check.py --self-test
git diff --check
git push -u origin sync/upstream-review
~~~

Open a PR against this fork's main. Inspect CI and test the actual receiver with --list and the GUI before merging. Increment CUSTOM_VERSION only when preparing the next release. Recheck the upstream version and installer migration.

## По-русски

Обновления оригинала переносим только в отдельную ветку, проверяем конфликты, тесты и поведение на реальном устройстве. После проверки — PR в main. Не перезаписываем main принудительно. Не обновляем исходники или прошивку клавиатуры автоматически. Сохраняем драйвер, тесты, инструкции RU/EN, условия лицензии и отдельный канал сборки. Автоматический официальный апдейтер отключён; устанавливайте проверенные обновления этого форка вручную.

## CI release policy

On main, the custom Windows workflow builds and runs tests, creates a portable ZIP, installer, corresponding-source ZIP and SHA-256 manifest. It publishes an experimental prerelease once per CUSTOM_VERSION as monsgeek-v<VERSION>. Subsequent pushes with the same version build artifacts without replacing the existing release. PR builds cannot publish. Use Actions > Custom Edition build and release > Run workflow if a manual build is needed. This is separate from upstream's tags and release notifications. Never enable the stable channel here.
