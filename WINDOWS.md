# Ro-ASD MediaWriter on Windows

## Running

Ro-ASD MediaWriter runs on Windows 10 and 11 (64-bit). Download the installer (`RoASD-MediaWriter-win64-<version>.exe`) or the portable zip and open it.

Ro-ASD downloads are verified with `gpgv`, which comes with the app (from [GnuPG](https://gnupg.org/), GPL-3.0-or-later); nothing else needs to be installed.

Known issue: the whole app runs as administrator; it does not ask for permission right before writing.

## Building

Dependencies: Qt 6 (`qtbase`, `qtdeclarative`, `qtsvg`), `xz` (liblzma), MSVC 2022, CMake, NSIS for the installer. The installer installs the Microsoft Visual C++ Redistributable when it is missing.

The [`windows.yml`](.github/workflows/windows.yml) workflow shows every step: it builds the app, copies `gpgv.exe` and its DLLs from GnuPG (and checks that this copy verifies the archived Ro-ASD signature), collects the Qt libraries with `windeployqt` and creates the installer from [`dist/win/ro-mediawriter.nsi`](dist/win/ro-mediawriter.nsi) and the portable zip.
