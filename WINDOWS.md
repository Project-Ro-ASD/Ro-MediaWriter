# Ro-ASD MediaWriter on Windows

## Running

Ro-ASD MediaWriter runs on Windows 10 and 11 (64-bit). Download [the installer](https://github.com/Project-Ro-ASD/Ro-MediaWriter/releases/latest/download/RoASD-MediaWriter-win64.exe) or [the portable zip](https://github.com/Project-Ro-ASD/Ro-MediaWriter/releases/latest/download/RoASD-MediaWriter-win64-portable.zip) and open it.

The files are not signed with a Windows certificate yet, so SmartScreen may warn about an unknown publisher. `SHA256SUMS-windows` in the release holds their checksums.

Ro-ASD downloads are verified with `gpgv`, which comes with the app (from [GnuPG](https://gnupg.org/), GPL-3.0-or-later); nothing else needs to be installed.

When **Controlled folder access** is turned on in Windows Security, Windows only lets programs it knows write to drives. The app notices this before it erases anything and opens the page where you allow `helper.exe`, the part of it that writes to the USB drive: Add an allowed app → Browse all apps, then paste the address that the app copied. This is needed once per computer, and the protection stays on.

The log of the last write is `RoASDMediaWriter-helper.log` in your Documents folder, or in `%TEMP%` when Windows does not let the app write to Documents.

Known issue: the whole app runs as administrator; it does not ask for permission right before writing.

## Building

Dependencies: Qt 6 (`qtbase`, `qtdeclarative`, `qtsvg`), `xz` (liblzma), MSVC 2022, CMake, NSIS for the installer. The installer installs the Microsoft Visual C++ Redistributable when it is missing.

The [`windows.yml`](.github/workflows/windows.yml) workflow shows every step: it builds the app, copies `gpgv.exe` and its DLLs from GnuPG (and checks that this copy verifies the archived Ro-ASD signature), collects the Qt libraries with `windeployqt` and creates the installer from [`dist/win/ro-mediawriter.nsi`](dist/win/ro-mediawriter.nsi) and the portable zip.

## Signing

`windows.yml` signs `ro-mediawriter.exe`, `helper.exe` and the installer through [SignPath](https://signpath.org/) for version tags and for runs started by hand. It does nothing until the repository has:

- the variables `SIGNPATH_ORGANIZATION_ID`, `SIGNPATH_PROJECT_SLUG` and `SIGNPATH_SIGNING_POLICY_SLUG`,
- the secret `SIGNPATH_API_TOKEN`,
- two artifact configurations in the SignPath project: `programs` (a zip with `ro-mediawriter.exe` and `helper.exe`) and `installer` (a zip with `RoASD-MediaWriter-win64.exe`). Both should require the product name `Ro-ASD MediaWriter`.

A team member approves each signing request in SignPath; the workflow waits up to an hour for it. The uninstaller, `gpgv.exe` and the libraries are other projects' files or made by the installer tool, and are not signed by us.
