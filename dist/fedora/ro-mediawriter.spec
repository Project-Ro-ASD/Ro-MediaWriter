# Ro-ASD MediaWriter: writes signed Ro-ASD ISO images to USB drives.
# Fork of Fedora Media Writer. Tag vX.Y.Z = VERSION = RPM Version.
#
# Package name: Fedora ships its own "mediawriter" (5.3.x). This package is named
# ro-mediawriter and installs only Ro-ASD paths (/usr/bin/ro-mediawriter,
# /usr/libexec/ro-mediawriter, org.roasd.MediaWriter.*), so Fedora updates never
# replace it and both can be installed side by side. Never Provides/Obsoletes mediawriter.

Name:           ro-mediawriter
Version:        1.2.1
Release:        1%{?dist}
Summary:        Write Ro-ASD images to USB drives

# The app icon, the in-app logo and the picture behind the window come from Ro-Theme (CC-BY-SA-4.0).
License:        GPL-2.0-or-later AND LGPL-2.0-or-later AND CC-BY-SA-4.0
URL:            https://github.com/Project-Ro-ASD/Ro-MediaWriter
# git archive --prefix=ro-mediawriter-%%{version}/ v%%{version}
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  gcc-c++
BuildRequires:  cmake
BuildRequires:  ninja-build
BuildRequires:  cmake(Qt6Core)
BuildRequires:  cmake(Qt6DBus)
BuildRequires:  cmake(Qt6Gui)
BuildRequires:  cmake(Qt6Network)
BuildRequires:  cmake(Qt6Svg)
BuildRequires:  cmake(Qt6Qml)
BuildRequires:  cmake(Qt6Quick)
BuildRequires:  cmake(Qt6QuickControls2)
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  xz-devel
BuildRequires:  desktop-file-utils
BuildRequires:  libappstream-glib
# %%check runs the signed-manifest verification test, which calls gpgv
BuildRequires:  /usr/bin/gpgv

# QML modules and the SVG plugin are loaded at runtime, not linked
Requires:       qt6-qtdeclarative%{?_isa}
Requires:       qt6-qtsvg%{?_isa}
Requires:       polkit
Requires:       udisks2
Requires:       hicolor-icon-theme
# The fonts of the design; without them the system font is used
Recommends:     google-noto-sans-vf-fonts
Recommends:     rsms-inter-fonts
# signed SHA256SUMS of Ro-ASD images are checked with gpgv
Requires:       /usr/bin/gpgv

%description
Ro-ASD MediaWriter downloads approved Ro-ASD ISO releases from the Ro-ASD
image catalog, checks the signed SHA-256 list of each image and writes it to
a USB drive in one step. It can also write a local disk image or restore a
USB drive to normal storage.

%prep
%autosetup -p1

%build
%cmake -G Ninja -DBUILD_TESTING=ON
%cmake_build

%install
%cmake_install

%check
%ctest
desktop-file-validate %{buildroot}%{_datadir}/applications/org.roasd.MediaWriter.desktop
appstream-util validate-relax --nonet %{buildroot}%{_metainfodir}/org.roasd.MediaWriter.metainfo.xml

%files
%license LICENSE.GPL-2 LICENSE.LGPL-2
%doc README.md PRIVACY.md CRYPTOGRAPHY.md
%{_bindir}/ro-mediawriter
%{_libexecdir}/ro-mediawriter/
%{_metainfodir}/org.roasd.MediaWriter.metainfo.xml
%{_datadir}/applications/org.roasd.MediaWriter.desktop
%{_datadir}/icons/hicolor/*/apps/org.roasd.MediaWriter.png

%changelog
* Tue Dec 22 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.2.1-1
- Publish the Windows installer and portable build with every release

* Tue Dec 22 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.2.0-1
- Draw the window, its boxes, buttons and menu as in the approved design
- Neutral texts for images of other distributions
- Stop before erasing the drive when a file cannot start from USB, such as Windows
- Show the right name after another file is chosen

* Tue Dec 22 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.1.0-1
- New single-screen design: version, USB drive and one button
- Resume an interrupted download on its own; show the time left
- A partly downloaded file is no longer taken as complete

* Tue Dec 22 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.0.2-1
- Keep the page buttons visible with a long USB drive name
- Tell a missing release list or server from a missing internet connection
- Embedded Ro palette synced with Ro-Theme 2.3.1

* Thu Dec 17 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.0.1-1
- Display name follows the system language: Media Writer / Medya Yazıcı
- Embedded Ro palette synced with Ro-Theme 2.2.0

* Tue Dec 15 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.0.0-1
- First Ro-ASD release: Ro-ASD ISO catalog, signed checksum verification
- Ro-ASD identity: ro-mediawriter, org.roasd.MediaWriter; installs next to
  Fedora's mediawriter
