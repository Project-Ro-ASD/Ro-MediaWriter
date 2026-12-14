# Ro-ASD MediaWriter on Windows

## Running

Ro-ASD MediaWriter runs on Windows 10 and 11 (64-bit). Download the installer (`RoASD-MediaWriter-win64-<version>.exe`) or the portable zip and open it.

To verify Ro-ASD downloads, install GnuPG to its default location with [Gpg4win](https://gnupg.org/download/).

Known issue: the whole app runs as administrator; it does not ask for permission right before writing.

## Building

Dependencies: Qt 6 (`qtbase`, `qtdeclarative`, `qtsvg`), `xz` (liblzma), MSVC 2022, CMake, NSIS for the installer. The installer installs the Microsoft Visual C++ Redistributable when it is missing.

The [`windows.yml`](.github/workflows/windows.yml) workflow shows every step: it builds the app, collects the Qt libraries with `windeployqt` and creates the installer from [`dist/win/ro-mediawriter.nsi`](dist/win/ro-mediawriter.nsi) and the portable zip.
