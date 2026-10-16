// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

import QtQuick
import analogclock

Window {
    width: 320
    height: 320
    visible: true
    title: qsTr("Analog Clock")
    color: palette.window

    AnalogClock {
        anchors.fill: parent
        fillColor: palette.window
    }
}
