// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import basiclayouts // AppBackend

ApplicationWindow {
    id: window

    // QMainWindow layout margin / QVBoxLayout contents margins
    readonly property real sideMargin: 10

    width: 640
    height: 620
    minimumWidth: 400
    minimumHeight: 200
    visible: true
    title: qsTr("Basic Layouts")

    AppBackend {
        id: backend
    }

    menuBar: MenuBar {
        Menu {
            title: qsTr("&File")
            Action {
                text: qsTr("&New...")
                onTriggered: smallEditor.clear()
            }
            MenuSeparator { }
            Action {
                text: qsTr("E&xit")
                onTriggered: backend.exitApplication()
            }
        }
    }

    // QScrollArea with setWidgetResizable(true): content fills the viewport
    // when it fits, scrolls vertically when it does not. contentHeight is left
    // to ScrollView (the child's implicitHeight); binding it to content.height
    // makes a binding loop with the height binding below.
    ScrollView {
        id: scrollArea
        anchors.fill: parent
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            id: content
            x: window.sideMargin
            width: scrollArea.availableWidth - 2 * window.sideMargin
            height: Math.max(implicitHeight, scrollArea.availableHeight)

            GroupBox {
                Layout.fillWidth: true
                title: qsTr("Horizontal layout")

                RowLayout {
                    anchors.fill: parent
                    Repeater {
                        model: 4
                        Button {
                            required property int index
                            Layout.fillWidth: true
                            text: qsTr("Button %1").arg(index + 1)
                        }
                    }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                title: qsTr("Grid layout")

                GridLayout {
                    anchors.fill: parent
                    columns: 3

                    Label { text: qsTr("Line 1:"); Layout.row: 1; Layout.column: 0 }
                    TextField {
                        Layout.fillWidth: true
                        Layout.horizontalStretchFactor: 10
                        Layout.row: 1
                        Layout.column: 1
                    }
                    Label { text: qsTr("Line 2:"); Layout.row: 2; Layout.column: 0 }
                    TextField {
                        Layout.fillWidth: true
                        Layout.horizontalStretchFactor: 10
                        Layout.row: 2
                        Layout.column: 1
                    }
                    Label { text: qsTr("Line 3:"); Layout.row: 3; Layout.column: 0 }
                    TextField {
                        Layout.fillWidth: true
                        Layout.horizontalStretchFactor: 10
                        Layout.row: 3
                        Layout.column: 1
                    }

                    // QTextEdit -> ScrollView + TextArea (the style draws the frame)
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.horizontalStretchFactor: 20
                        Layout.preferredHeight: 200
                        Layout.row: 0
                        Layout.column: 2
                        Layout.rowSpan: 4
                        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                        TextArea {
                            id: smallEditor
                            wrapMode: TextEdit.Wrap
                            text: qsTr("This widget takes up about two thirds of the grid layout.")
                        }
                    }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                title: qsTr("Form layout")

                // No QFormLayout in Qt Quick: a two-column GridLayout.
                GridLayout {
                    anchors.fill: parent
                    columns: 2

                    Label { text: qsTr("Line 1:") }
                    TextField { Layout.fillWidth: true }
                    Label { text: qsTr("Line 2, long text:") }
                    ComboBox { Layout.fillWidth: true }
                    Label { text: qsTr("Line 3:") }
                    SpinBox { Layout.fillWidth: true }
                }
            }

            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 40
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                TextArea {
                    id: bigEditor
                    wrapMode: TextEdit.Wrap
                    text: qsTr("This widget takes up all the remaining space in the top-level layout.")
                }
            }
        }
    }
}
