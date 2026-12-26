#!/bin/bash
set -eu
cd /build/root
# Preserve Discover's ID, actions and MIME capabilities.
mkdir -p usr/local/share/applications
for desktop in usr/share/applications/org.kde.discover*.desktop; do
    sed -E 's/^Name(\[en_GB\])?=Discover$/Name\1=Software Store/;s|^Exec=plasma-discover|Exec=/usr/local/bin/plasma-discover|;s|^Exec=.*/DiscoverNotifier |Exec=/usr/local/libexec/DiscoverNotifier |' "$desktop" >"usr/local/share/applications/${desktop##*/}"
done
cp usr/local/share/applications/org.kde.discover.notifier.desktop etc/xdg/autostart/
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
