#!/bin/bash
set -euo pipefail
cd /build/root
# This is a logical swap ceiling. ZRAM allocates physical memory on demand.
sed -i 's|^zram-size = .*|zram-size = min(8192, max(ram / 2, min(4096, ram * 0.75)))|' etc/systemd/zram-generator.conf.d/sysvoid.conf
units=etc/systemd/user
mkdir -p "$units/sysvoid-idle.target.wants" "$units/kde-baloo.service.d"
cat >"$units/sysvoid-idle.target" <<'UNIT'
[Unit]
Description=sysVoid deferred desktop services
PartOf=graphical-session.target
After=graphical-session.target
UNIT
# Keep D-Bus activation and the user's existing Baloo enable/disable condition.
if test -L "$units/graphical-session.target.wants/kde-baloo.service"; then
    unlink "$units/graphical-session.target.wants/kde-baloo.service"
fi
ln -sfn /usr/lib/systemd/user/kde-baloo.service "$units/sysvoid-idle.target.wants/kde-baloo.service"
cat >"$units/kde-baloo.service.d/idle.conf" <<'UNIT'
[Service]
Slice=background-sysvoidindex.slice
Nice=15
IOSchedulingClass=idle
UNIT
cat >"$units/background-sysvoidindex.slice" <<'UNIT'
[Unit]
Description=sysVoid file indexing budget
[Slice]
CPUWeight=1
IOWeight=1
CPUQuota=15%
UNIT
# Keep the desktop's autostart opt-out and manual update checks intact.
cat >usr/libexec/sysvoid-notifier-start <<'SCRIPT'
#!/bin/sh
notifier=/usr/local/libexec/DiscoverNotifier
systemd-run --user --quiet --collect --on-active=45s --timer-property=AccuracySec=3s \
    --timer-property=PartOf=graphical-session.target --property=PartOf=graphical-session.target \
    --slice=background.slice "$notifier" "$@" || exec "$notifier" "$@"
SCRIPT
chmod 755 usr/libexec/sysvoid-notifier-start
sed -i 's|^Exec=/usr/local/libexec/DiscoverNotifier |Exec=/usr/libexec/sysvoid-notifier-start |' etc/xdg/autostart/org.kde.discover.notifier.desktop
