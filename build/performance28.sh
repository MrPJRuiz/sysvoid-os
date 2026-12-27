#!/bin/bash
set -euo pipefail
cd /build
export DEBIAN_FRONTEND=noninteractive
chroot root apt-get install -y --no-install-recommends --no-remove systemd-zram-generator power-profiles-daemon plymouth plymouth-themes steam-devices libspa-0.2-bluetooth pipewire-audio alsa-utils pavucontrol easyeffects lm-sensors fancontrol piper ratbagd openrgb joystick switcheroo-control libnotify-bin sound-theme-freedesktop liquidctl libpipewire-0.3-modules linux-cpupower/experimental libcpupower1/experimental libcfitsio11/experimental mesa-utils vulkan-tools lsp-plugins-lv2
bash /work/build/drivers28.sh
