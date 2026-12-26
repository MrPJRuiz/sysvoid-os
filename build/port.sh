#!/bin/bash
set -eu
cd /build/upstream/packages
# Qt 6.11 reserves print in QML. Keep calls to the underlying C++ methods.
sed -i -E 's/function print\(/function printPage(/g; s/(editor|readingPane|pane|window)\.print\(/\1.printPage(/g' wildos-{mail,notes,pdf}/qml/*.qml
sed -i -E 's/id: print$/id: fingerprintMark/;s/\bprint\./fingerprintMark./g' wildos-settings/qml/components/FingerprintSetup.qml
find wildos-{ui,files,mail,settings,archive,notes,music,videos,pdf,taskmanager,terminal,capture,store}/qml -name '*.qml' -exec sed -i '/qsTr(/s/Wild OS/sysVoid OS/g' {} +
sed -i 's/QLatin1String("wildos")/QLatin1String("sysvoid-os")/;s/QStringLiteral("Wild OS")/QStringLiteral("sysVoid OS")/g' wildos-settings/src/system.cpp
