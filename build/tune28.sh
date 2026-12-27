#!/bin/bash
set -euo pipefail
cd /build/root
mkdir -p etc/systemd/zram-generator.conf.d etc/udev/rules.d usr/share/dbus-1/services usr/lib/systemd/user etc/environment.d
cat >etc/systemd/zram-generator.conf.d/sysvoid.conf <<'END'
[zram0]
zram-size = min(ram / 2, 8192)
compression-algorithm = lz4
swap-priority = 100
END
# Only non-rotating devices that advertise the requested scheduler.
cat >etc/udev/rules.d/80-sysvoid-storage.rules <<'END'
ACTION=="add|change", SUBSYSTEM=="block", ENV{DEVTYPE}=="disk", KERNEL=="nvme*n*", ATTR{queue/rotational}=="0", ATTR{queue/scheduler}=="*none*", ATTR{queue/scheduler}="none"
ACTION=="add|change", SUBSYSTEM=="block", ENV{DEVTYPE}=="disk", KERNEL=="sd*", ATTR{queue/rotational}=="0", ATTR{queue/scheduler}=="*mq-deadline*", ATTR{queue/scheduler}="mq-deadline"
END
# Keep guest management socket-activated. Retain network-online for remote mounts.
systemctl --root="$PWD" disable libvirtd.service virtlogd.service
systemctl --root="$PWD" enable libvirtd.socket virtlogd.socket fstrim.timer power-profiles-daemon.service switcheroo-control.service
echo 'MESA_SHADER_CACHE_MAX_SIZE=2G' >etc/environment.d/60-sysvoid-mesa.conf
cat >etc/gamemode.ini <<'END'
[general]
renice=4
ioprio=2
softrealtime=off
inhibit_screensaver=1
disable_splitlock=0
END
# Use the installed GameMode limits exclusively for local interactive accounts.
sed -i '/^defaultGroups:/ { /gamemode/!s/\]/, gamemode]/; }' etc/calamares/modules/users.conf
chroot . getent group gamemode >/dev/null || chroot . groupadd --system gamemode
sed -i "s/-G video,audio,kvm live/-G video,audio,kvm,gamemode live/" usr/local/sbin/sysvoid-live
cat >usr/share/dbus-1/services/org.sysvoid.GameBoost.service <<'END'
[D-BUS Service]
Name=org.sysvoid.GameBoost
SystemdService=sysvoid-boost.service
Exec=/usr/bin/sysvoid-boost --service
END
cat >usr/lib/systemd/user/sysvoid-boost.service <<'END'
[Unit]
Description=sysVoid GameBoost session
PartOf=graphical-session.target
[Service]
Type=dbus
BusName=org.sysvoid.GameBoost
ExecStart=/usr/bin/sysvoid-boost --service
ExecStopPost=/usr/bin/sysvoid-boost --cleanup
END
cat >usr/share/applications/sysvoid-tasks.desktop <<'END'
[Desktop Entry]
Type=Application
Name=Task Manager
Icon=sysvoid-app-monitor
Exec=sysvoid-tasks
Categories=System;Monitor;
Keywords=Processes;CPU;Memory;RAM;
END
cat >usr/share/applications/sysvoid-gaming.desktop <<'END'
[Desktop Entry]
Type=Application
Name=GameBoost
Exec=sysvoid-settings --gaming
Icon=input-gaming
Categories=Game;Settings;
Keywords=Graphics;Devices;Gaming;Performance;
END
install -Dm755 /work/build/restore-graphics usr/local/sbin/sysvoid-restore-graphics
cat >usr/libexec/sysvoid-wheel <<'END'
#!/bin/bash
shopt -s nullglob
devices=(/dev/input/js[0-9]*)
if (( ! ${#devices[@]} )); then echo "Connect a wheel or controller first. Press Enter to close."; read -r; exit 0; fi
echo "Select an input device. Use Ctrl+C to finish the test."
for js in "${devices[@]}";do echo "$js   $(cat /sys/class/input/${js##*/}/device/name)";done
select device in "${devices[@]}"; do
    [[ -n "$device" ]] || continue
    read -rp "Enter c for interactive axis calibration or press Enter to test: " action
    if [[ $action == c ]];then jscal -c "$device" || exit 1;fi
    exec jstest "$device"
done
END
cat >usr/libexec/sysvoid-sensors <<'END'
#!/bin/bash
exec watch -n 3 sensors
END
chmod 755 usr/libexec/sysvoid-{sensors,wheel}
# Custom provisioning reuses the signed kernel and its installed headers.
test -x usr/sbin/mokutil || test -x usr/bin/mokutil
test -e usr/lib/modules/7.4-amd64/build
# Only allow firmware-defined thermal presets. Never override PWM or safety limits.
cat >usr/local/sbin/sysvoid-cooling <<'END'
#!/bin/bash
set -eu
export PATH=/usr/bin:/bin
cd /sys/firmware/acpi
[[ $EUID == 0 && $# == 1 && $1 =~ ^[a-z-]+$ ]]
grep -Fxq "$1" < <(tr ' ' '\n' <platform_profile_choices)
printf '%s\n' "$1" >platform_profile
END
chmod 755 usr/local/sbin/sysvoid-cooling
