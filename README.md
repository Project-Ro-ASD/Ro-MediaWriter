# Ro-ASD MediaWriter

Ro-ASD MediaWriter downloads approved Ro-ASD ISO releases and writes them to USB drives in one step. It can also write a disk image from your computer or restore a USB drive to normal storage.

The app runs on Linux and Windows. Ro-ASD ships it as the `ro-mediawriter` package; Windows users get an installer and a portable build.

This project is based on [Fedora Media Writer](https://github.com/FedoraQt/MediaWriter).

## Building

Requirements: Qt 6.10.2 or newer (Core, DBus, Gui, Network, Svg, Qml, Quick, QuickControls2, Widgets), `xz` (liblzma). On Linux the app talks to `udisks2` and checks signatures with `gpgv`.

```
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
ctest --test-dir build
```

On Linux the main program is installed as `$PREFIX/bin/ro-mediawriter` and its helper as `$PREFIX/libexec/ro-mediawriter/helper`. The Fedora 44 RPM is built from [`dist/fedora/ro-mediawriter.spec`](dist/fedora/ro-mediawriter.spec); see [WINDOWS.md](WINDOWS.md) for Windows.

## Appearance

The app draws all of its controls itself and looks the same on every system; colours and sizes are in [`src/app/qml/Look.qml`](src/app/qml/Look.qml). Only light or dark follows the desktop; `RO_MEDIAWRITER_THEME=light` or `=dark` sets one for testing.

The app icon and logo are the Ro-ASD logo from Ro-Theme, and the picture behind the window is its wallpaper Ro Kumul 2 (`src/app/data/backdrop`), both CC-BY-SA-4.0. The waving edge that colours the picture while a drive is written is a shader; after changing `src/app/shaders/wave.frag` run `tools/build-shaders.sh`, which writes the compiled `.qsb` file next to it.

## Releases

`VERSION` holds the version. A `vX.Y.Z` tag on `main` runs [`release.yml`](.github/workflows/release.yml), which publishes the Fedora 44 RPM, its SRPM, `SHA256SUMS`, the component manifest and attestations for the Ro-ASD package repository. The same release carries the Windows installer and portable zip, built and tried out by [`windows.yml`](.github/workflows/windows.yml), with their own `SHA256SUMS-windows`. The latest installer is always at `https://github.com/Project-Ro-ASD/Ro-MediaWriter/releases/latest/download/RoASD-MediaWriter-win64.exe`.

## Code signing policy

The Windows files are not signed yet. We are applying to [SignPath Foundation](https://signpath.org/), which signs open source projects free of charge. From the first signed release on: free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

- **What is signed:** only the app, its drive helper and the installer, built from this repository by [`windows.yml`](.github/workflows/windows.yml).
- **Committers and reviewers:** [members of Project-Ro-ASD](https://github.com/orgs/Project-Ro-ASD/people). A member reviews every change that comes from somebody else before it is merged.
- **Approvers:** the `release-engineering` team of Project-Ro-ASD. One of its members approves each signing request by hand.
- **Privacy:** the app contacts other systems only to look up, download and verify images. [PRIVACY.md](PRIVACY.md) says what it sends.

## Troubleshooting

If something goes wrong, please open an issue and attach the log: start the app with `ro-mediawriter --logging` (Linux) or `ro-mediawriter.exe --logging` (Windows), then take `RoASDMediaWriter.log` from your Documents folder. It contains no personal data, only information about your system and the events of the session.

### My USB drive stopped working after writing

The app writes the image to the drive in order and then reads it all back to verify it, much like copying one large file. It cannot damage the flash memory itself.

- **The write was interrupted.** The drive's partition table may be left in a state the system does not recognize. Use the app's **Restore** option, or reformat the drive with Disk Management (Windows) or KDE Partition Manager (Linux).
- **The drive is low quality or worn out.** Cheap drives may not handle a long full-speed write followed by a full read. A drive that shows up as read-only or empty has usually reached the end of its life.

## Security and privacy

See [CRYPTOGRAPHY.md](CRYPTOGRAPHY.md) and [PRIVACY.md](PRIVACY.md).
