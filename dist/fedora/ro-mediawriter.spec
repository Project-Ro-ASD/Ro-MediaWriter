# Ro-ASD MediaWriter: writes signed Ro-ASD ISO images to USB drives.
# Fork of Fedora Media Writer. Tag vX.Y.Z = VERSION = RPM Version.
#
# Package name: Fedora ships its own "mediawriter" (5.3.x). This package is named
# ro-mediawriter so Fedora updates of mediawriter never replace it, and it neither
# Provides nor Obsoletes mediawriter. Both install the same paths
# (/usr/bin/mediawriter, org.fedoraproject.MediaWriter.*), so they conflict.

Name:           ro-mediawriter
Version:        1.0.0
Release:        1%{?dist}
Summary:        Write Ro-ASD images to USB drives

License:        GPL-2.0-or-later AND LGPL-2.0-or-later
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
# signed SHA256SUMS of Ro-ASD images are checked with gpgv
Requires:       /usr/bin/gpgv

Conflicts:      mediawriter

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
desktop-file-validate %{buildroot}%{_datadir}/applications/org.fedoraproject.MediaWriter.desktop
appstream-util validate-relax --nonet %{buildroot}%{_datadir}/metainfo/org.fedoraproject.MediaWriter.metainfo.xml

%files
%license LICENSE.GPL-2 LICENSE.LGPL-2
%doc README.md PRIVACY.md CRYPTOGRAPHY.md
%{_bindir}/mediawriter
%{_libexecdir}/mediawriter/
%{_datadir}/metainfo/org.fedoraproject.MediaWriter.metainfo.xml
%{_datadir}/applications/org.fedoraproject.MediaWriter.desktop
%{_datadir}/icons/hicolor/*/apps/org.fedoraproject.MediaWriter.png

%changelog
* Tue Dec 15 2026 Ro-ASD <ro-asd@users.noreply.github.com> - 1.0.0-1
- First Ro-ASD release: Ro-ASD ISO catalog, signed checksum verification
- Package renamed to ro-mediawriter; conflicts with Fedora's mediawriter
