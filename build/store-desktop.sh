#!/bin/bash
set -eu
cd /build/root
# Preserve Discover's ID, actions and MIME capabilities.
mkdir -p usr/local/share/applications
sed '0,/^Name=Discover$/s//Name=sysVoid Software Store/' usr/share/applications/org.kde.discover.desktop >usr/local/share/applications/org.kde.discover.desktop
cat >usr/share/applications/sysvoid-appimage.desktop <<'EOF'
[Desktop Entry]
Type=Application
Name=sysVoid AppImage Installer
Exec=sysvoid-appimage %f
Icon=sysvoid-app-archive
NoDisplay=true
MimeType=application/vnd.appimage;application/x-iso9660-appimage;
EOF
chroot . update-desktop-database /usr/share/applications
chroot . update-desktop-database /usr/local/share/applications
