#!/bin/bash
set -euo pipefail
cd /build/root
# Keep local client, pending-job and printer activation. Dropping only this
# boot dependency avoids disabling the socket and path along with the service.
wants=etc/systemd/system
test -L "$wants/sockets.target.wants/cups.socket"
test -L "$wants/multi-user.target.wants/cups.path"
test -L "$wants/printer.target.wants/cups.service"
if test -L "$wants/multi-user.target.wants/cups.service"; then
    unlink "$wants/multi-user.target.wants/cups.service"
fi
# New profiles only. Respect existing user choices.
chroot . env LANG=C.UTF-8 kwriteconfig6 --file /etc/skel/.config/kdeglobals --group KDE --key AnimationDurationFactor 0.5
