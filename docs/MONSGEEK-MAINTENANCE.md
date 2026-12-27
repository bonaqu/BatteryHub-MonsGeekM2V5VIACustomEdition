# Custom Edition maintenance / Сопровождение

This fork preserves upstream BatteryHub's GPL-3.0 license, existing drivers, settings identity and history. The upstream README snapshot is retained in README.upstream.md. The custom desktop application uses CHANNEL=custom. It checks only this fork's releases, not upstream, and offers in-app installation only when a trusted public key and signed release manifest are configured. Dev/test builds have no update checks.

## Build and release

- Version for this edition: CUSTOM_VERSION, independent of upstream release numbering.
- Build Windows x64 with the existing MinGW-w64 Makefile, using CHANNEL=custom.
- The automated build must run the full upstream test suite, the MonsGeek C++ fake-HID regression, the Python diagnostic self-test, and the Windows release-signing regression with a throwaway key before packaging. Artifacts are unsigned and intended as experimental releases; verify SHA256SUMS.txt.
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
make -j4 VERSION=0.1.0 CHANNEL=custom
make test VERSION=0.1.0 CHANNEL=custom
python tools/MonsGeek-custom-battery-check.py --self-test
git diff --check
git push -u origin sync/upstream-review
~~~

Open a PR against this fork's main. Inspect CI and test the actual receiver with --list and the GUI before merging. Increment CUSTOM_VERSION only when preparing the next release. Recheck the upstream version and installer migration.

## По-русски

Обновления оригинала переносим только в отдельную ветку, проверяем конфликты, тесты и поведение на реальном устройстве. После проверки — PR в main. Не перезаписываем main принудительно. Не обновляем исходники или прошивку клавиатуры автоматически. Сохраняем драйвер, тесты, инструкции RU/EN, условия лицензии и отдельный канал сборки. Апдейтер проверяет только релизы форка. Установка из приложения требует собственного ключа и подписи манифеста; без них используйте ручную установку. Прошивка никогда не обновляется автоматически.

## CI release policy

On main, the custom Windows workflow builds and runs tests, creates a portable ZIP, installer, corresponding-source ZIP and SHA-256 manifest. Ordinary pushes and PRs build/test and upload artifacts only. An explicit main-branch commit message containing [publish-release], or a manual Actions > Custom Edition build and release > Run workflow on main with publish enabled, requests an experimental prerelease once per CUSTOM_VERSION as monsgeek-v<VERSION>. Publication still requires all tests to succeed. Existing releases are never replaced automatically. PR builds cannot publish. This is separate from upstream's tags and release notifications. Never enable the stable channel here.


<a id="release-signing"></a>

## Independent signing / Собственная подпись релизов

### Windows owner key from 0.1.3

The release job prepares a **draft**. Keep it private until verification is complete. Match the draft target to the reviewed commit and successful CI run. Download the manifest and all listed assets into a fresh directory, verify the GitHub digests, corresponding source and installer. In a trusted checkout on the signing PC run Windows PowerShell with the current user's existing CNG key.

~~~powershell
$version = (Get-Content .\CUSTOM_VERSION -Raw).Trim()
.\scripts\sign-release.ps1 -Version $version -WindowsKeyName BatteryHub.MonsGeek.Release.v2 -SumsFile .\dist\SHA256SUMS.txt
~~~

Upload only `SHA256SUMS.v2.sig` to the matching draft. Verify it against the published public key and compare the remote bytes before publishing the prerelease. Verify the public feed and download after publication. Do not upload both signature variants. Old clients recognize only `SHA256SUMS.txt.sig`, so they offer manual migration instead of attempting an incompatible signature. Clients from 0.1.3 accept either filename with exactly one signature, enforce its exact URL and check against the embedded owner keys. The local helper still reads the verified signature from its existing sidecar filename.

The Windows private key stays in the signing profile and cannot be exported. Access to that account permits signing. Before moving PCs or reinstalling Windows, provision the successor and ship a transition release signed on the old PC. Losing the profile may require another manual migration. Never put signing keys on CI.

Для 0.1.3 и следующих версий подпишите проверенные файлы черновика локально командой выше. Загрузите только `SHA256SUMS.v2.sig`, сверьте подпись и опубликуйте выпуск. Закрытый ключ привязан к профилю Windows. До переустановки системы выпустите переходную версию с новым открытым ключом.

### Recovery signer from 0.1.4

0.1.4 adds a recovery public key. Sign the transition with the existing Windows signer so 0.1.3 can verify it. Use the Windows signer routinely. For recovery, use a verified offline backup on a trusted PC. After auditing the matching draft, pass the encrypted file to the existing script and explicitly name the v2 asset. Never commit the backup, its unlock code or a private key. Clients on 0.1.3 need the transition release before a recovery-only signature can work.

~~~powershell
$version = (Get-Content .\CUSTOM_VERSION -Raw).Trim()
$backup = Read-Host 'Path to the encrypted recovery key'
.\scripts\sign-release.ps1 -Version $version -KeyFile $backup -SumsFile .\dist\SHA256SUMS.txt -OutFile .\dist\SHA256SUMS.v2.sig
~~~

Для восстановления после переустановки Windows используйте проверенную зашифрованную копию. Код введите в защищённом запросе скрипта. Загрузите в черновик только подпись SHA256SUMS.v2.sig. Установите 0.1.4 до перехода на резервный ключ.

### Legacy password-protected key

The original upstream public key is deliberately removed. The owner's independent public key was committed on 2026-12-07; new clones already contain it. Do not generate another key unless intentionally rotating it. No unsigned installer can be executed by the update mechanism. A custom build never queries the original release feed. Both the downloader and the elevated-install helper verify the independent signature, matching the version-specific installer hash and byte count.

**Key bootstrap (already completed for this fork; repository owner only, on a trusted Windows PC, for initial setup or intentional key rotation):**

1. Before producing the first public release, create a fresh clone of this fork.
2. Run the following in PowerShell in that clone:

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\new-release-key.ps1
~~~

3. Set a strong password locally. The private key is encrypted outside the repository at %USERPROFILE%\.batteryhub-monsgeek\release-key.wbk. Back it up securely. **Never send the private key or password to chat, GitHub or CI.**
4. Commit/push only src/update_public_key.h (public key). The first installed build must include it. If a keyless build was installed, upgrade it manually once to a build carrying the key.
5. Request a draft through the Custom Edition workflow on main (publish enabled) or an explicit [publish-release] main commit. Download the draft's manifest and all files listed in it to an ordinary folder. Audit the source/build and asset checksums before signing. From the trusted clone:

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\sign-release.ps1 -Version 0.1.0 -SumsFile "D:\release\SHA256SUMS.txt"
~~~

The script verifies the local assets and requests explicit confirmation and the key password. Upload only SHA256SUMS.txt.sig to the matching release. Never reuse an upstream key, sign unknown binaries, or trust an altered manifest. For every new version repeat only the release audit/sign/upload step. The workflow prepares a draft prerelease; the release checker selects the highest newer valid monsgeek-v tag from the most recent 20 release records, including prereleases. Draft and unrelated tags are ignored; exact repository URLs and installer names are validated. Unsigned releases are announced but installable only by manual download. No unattended execution.

**По-русски:** первый публичный ключ владельца уже добавлен. Не создавайте другой ключ без запланированной ротации. При начальной настройке нового форка один раз создают собственный ключ локально и передают только открытый ключ (src/update_public_key.h). Закрытый ключ и пароль оставьте у себя. Для каждого нового релиза скачайте и проверьте перечисленные в SHA256SUMS.txt файлы, подпишите манифест скриптом sign-release.ps1 и добавьте к релизу только SHA256SUMS.txt.sig. Встроенный механизм выполнит проверку подписи и контрольной суммы и предложит установку с подтверждением. Пока ключ не настроен, работают проверка обновлений и переход на релиз, но автоматическое выполнение установщика заблокировано.

## Installed upgrade smoke test (0.1.1)

Windows CI verifies the published 0.1.0 manifest with the trusted public key, hashes its setup, installs it on a disposable runner and upgrades to 0.1.1 with both the ordinary installer and updater-mode flags. The check verifies the registered non-default directory, auto-start, preferences and unchanged history. This does not substitute for the real hardware GUI or the end-to-end updater download and user confirmation. No private signing key is needed by CI.
