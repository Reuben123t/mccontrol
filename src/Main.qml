import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 780
    height: 720
    minimumWidth: 620
    minimumHeight: 580
    visible: true
    title: "MC Server"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    function localizedStatus(raw) {
        if (raw === "Running") return qsTr("Running")
        if (raw === "Stopped") return qsTr("Stopped")
        if (raw === "Starting…") return qsTr("Starting…")
        if (raw === "Stopping…") return qsTr("Stopping…")
        if (raw === "Restarting…") return qsTr("Restarting…")
        if (raw === "Applying limits…") return qsTr("Applying limits…")
        if (raw === "Failed") return qsTr("Failed")
        return qsTr("Unknown")
    }

    function fmtGb(value) {
        void translator.language
        return value.toLocaleString(Qt.locale(), 'f', 2)
    }

    onActiveChanged: backend.windowActive = active

    Shortcut { sequence: "?"; enabled: !commandField.activeFocus; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; enabled: !commandField.activeFocus; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; enabled: !commandField.activeFocus; onActivated: backend.toggleServer() }
    Shortcut { sequence: "R"; enabled: !commandField.activeFocus; onActivated: backend.restartServer() }
    Shortcut { sequence: "L"; enabled: !commandField.activeFocus; onActivated: backend.applyMemoryLimit() }
    Shortcut { sequence: "F5"; onActivated: backend.refresh() }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 28
            spacing: 20

            // Header row: title, LAN address, and live status badge.
            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        text: qsTr("Minecraft Bedrock Server")
                        font.pixelSize: 26
                        font.bold: true
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Label {
                        text: qsTr("LAN: %1").arg(backend.serverAddress)
                        opacity: 0.72
                        font.pixelSize: 13
                    }
                }

                Rectangle {
                    Layout.alignment: Qt.AlignVCenter
                    color: backend.running ? theme.colors.green : (backend.busy ? theme.accent : theme.colors.selection)
                    radius: Math.min(4, theme.radius)
                    implicitWidth: statusRow.implicitWidth + 24
                    implicitHeight: 34

                    RowLayout {
                        id: statusRow
                        anchors.centerIn: parent
                        spacing: 8

                        Rectangle {
                            implicitWidth: 8
                            implicitHeight: 8
                            radius: 4
                            color: backend.running ? theme.background : (backend.busy ? theme.accentForeground : theme.foreground)
                        }

                        Label {
                            objectName: "statusLabel"
                            text: win.localizedStatus(backend.statusText)
                            font.bold: true
                            font.pixelSize: 13
                            color: backend.running ? theme.background : (backend.busy ? theme.accentForeground : theme.foreground)
                        }
                    }
                }
            }

            // Primary action buttons.
            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Button {
                    id: toggleButton
                    objectName: "toggleButton"
                    text: backend.running ? qsTr("Stop Server") : qsTr("Start Server")
                    font.bold: true
                    highlighted: true
                    enabled: !backend.busy
                    Material.roundedScale: theme.radius
                    focusPolicy: Qt.NoFocus
                    onClicked: backend.toggleServer()
                    contentItem: Label {
                        text: toggleButton.text
                        font: toggleButton.font
                        color: theme.accentForeground
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                Button {
                    id: restartButton
                    objectName: "restartButton"
                    text: qsTr("Restart")
                    enabled: !backend.busy && backend.running
                    Material.roundedScale: theme.radius
                    focusPolicy: Qt.NoFocus
                    onClicked: backend.restartServer()
                }

                Button {
                    id: limitsButton
                    objectName: "limitsButton"
                    text: qsTr("Apply 12 GB Limit")
                    enabled: !backend.busy
                    Material.roundedScale: theme.radius
                    focusPolicy: Qt.NoFocus
                    onClicked: backend.applyMemoryLimit()
                }

                Item { Layout.fillWidth: true }

                Button {
                    id: helpButton
                    text: "?"
                    Material.roundedScale: theme.radius
                    focusPolicy: Qt.NoFocus
                    leftPadding: 14
                    rightPadding: 14
                    onClicked: help.opened ? help.close() : help.open()
                }
            }

            // Error banner (hidden when empty).
            Rectangle {
                Layout.fillWidth: true
                visible: backend.errorText.length > 0
                color: theme.colors.red
                opacity: 0.9
                radius: Math.min(4, theme.radius)
                implicitHeight: errorLabel.implicitHeight + 16

                Label {
                    id: errorLabel
                    anchors.fill: parent
                    anchors.margins: 8
                    text: backend.errorText
                    color: theme.background
                    wrapMode: Text.Wrap
                    font.pixelSize: 13
                }
            }

            // Resource cards.
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 14

                // RAM card
                Rectangle {
                    Layout.fillWidth: true
                    color: Qt.rgba(theme.colors.selection.r, theme.colors.selection.g, theme.colors.selection.b, theme.light ? 0.35 : 0.45)
                    border.color: theme.colors.selection
                    border.width: 1
                    radius: theme.radius
                    implicitHeight: ramCol.implicitHeight + 28

                    ColumnLayout {
                        id: ramCol
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("Memory (RAM)")
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            Label {
                                objectName: "ramLabel"
                                text: qsTr("%1 / %2 GB").arg(win.fmtGb(backend.memoryUsedGb)).arg(win.fmtGb(backend.memoryLimitGb))
                                font.pixelSize: 13
                            }
                        }

                        ProgressBar {
                            Layout.fillWidth: true
                            from: 0
                            to: backend.memoryLimitGb
                            value: Math.min(backend.memoryUsedGb, backend.memoryLimitGb)
                        }

                        Label {
                            text: qsTr("Hard limit: 12 GB (soft throttle at 10 GB via systemd)")
                            opacity: 0.68
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                    }
                }

                // Disk card
                Rectangle {
                    Layout.fillWidth: true
                    color: Qt.rgba(theme.colors.selection.r, theme.colors.selection.g, theme.colors.selection.b, theme.light ? 0.35 : 0.45)
                    border.color: theme.colors.selection
                    border.width: 1
                    radius: theme.radius
                    implicitHeight: diskCol.implicitHeight + 28

                    ColumnLayout {
                        id: diskCol
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("Storage Space")
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            Label {
                                objectName: "diskLabel"
                                text: backend.diskAvailable
                                      ? qsTr("%1 / %2 GB").arg(win.fmtGb(backend.diskUsedGb)).arg(win.fmtGb(backend.diskLimitGb))
                                      : qsTr("Protected (max %1 GB)").arg(win.fmtGb(backend.diskLimitGb))
                                font.pixelSize: 13
                            }
                        }

                        ProgressBar {
                            Layout.fillWidth: true
                            from: 0
                            to: backend.diskLimitGb
                            value: backend.diskAvailable ? Math.min(backend.diskUsedGb, backend.diskLimitGb) : 0
                        }

                        Label {
                            text: qsTr("Monitored budget: 10 GB for /srv/minecraft")
                            opacity: 0.68
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                    }
                }

                // GPU card
                Rectangle {
                    Layout.fillWidth: true
                    color: Qt.rgba(theme.colors.selection.r, theme.colors.selection.g, theme.colors.selection.b, theme.light ? 0.35 : 0.45)
                    border.color: theme.colors.selection
                    border.width: 1
                    radius: theme.radius
                    implicitHeight: gpuCol.implicitHeight + 28

                    ColumnLayout {
                        id: gpuCol
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("GPU Monitor")
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            Label {
                                objectName: "gpuLabel"
                                text: backend.gpuAvailable
                                      ? qsTr("%1% · %2 / %3 MB").arg(backend.gpuUtilPercent).arg(backend.gpuVramUsedMb).arg(backend.gpuVramTotalMb)
                                      : qsTr("Unavailable")
                                font.pixelSize: 13
                            }
                        }

                        Label {
                            text: backend.gpuAvailable ? backend.gpuName : qsTr("No NVIDIA GPU detected")
                            opacity: 0.85
                            font.pixelSize: 13
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Label {
                            text: qsTr("Note: Bedrock Dedicated Server is CPU-only; Mojang's server binary cannot offload simulation to the GPU.")
                            opacity: 0.68
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                    }
                }

                // Server Console card
                Rectangle {
                    Layout.fillWidth: true
                    color: Qt.rgba(theme.colors.selection.r, theme.colors.selection.g, theme.colors.selection.b, theme.light ? 0.35 : 0.45)
                    border.color: theme.colors.selection
                    border.width: 1
                    radius: theme.radius
                    implicitHeight: consoleCol.implicitHeight + 28

                    ColumnLayout {
                        id: consoleCol
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("Server Console")
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            Label {
                                objectName: "consoleStatus"
                                text: backend.consoleStatus.length > 0
                                      ? backend.consoleStatus
                                      : (backend.consoleReady ? qsTr("Ready") : qsTr("Run enable-console.sh once"))
                                opacity: 0.72
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.maximumWidth: 380
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            TextField {
                                id: commandField
                                objectName: "commandField"
                                Layout.fillWidth: true
                                placeholderText: qsTr("Command (e.g. scriptevent manhunt:start)")
                                enabled: backend.running
                                selectByMouse: true
                                Material.roundedScale: theme.radius
                                Keys.onEscapePressed: commandField.focus = false
                                onAccepted: {
                                    if (text.trim().length > 0) {
                                        backend.sendCommand(text)
                                        text = ""
                                    }
                                }
                            }

                            Button {
                                id: sendButton
                                objectName: "sendButton"
                                text: qsTr("Send")
                                highlighted: true
                                enabled: backend.running && commandField.text.trim().length > 0
                                Material.roundedScale: theme.radius
                                focusPolicy: Qt.NoFocus
                                onClicked: {
                                    backend.sendCommand(commandField.text)
                                    commandField.text = ""
                                }
                                contentItem: Label {
                                    text: sendButton.text
                                    font: sendButton.font
                                    color: theme.accentForeground
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            visible: backend.consoleLog.length > 0
                            text: backend.consoleLog
                            font.family: "monospace"
                            font.pixelSize: 11
                            opacity: 0.75
                            wrapMode: Text.WrapAnywhere
                            maximumLineCount: 4
                            elide: Text.ElideLeft
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: "Space", action: qsTr("Start or stop the server") },
                    { keys: "R", action: qsTr("Restart the server") },
                    { keys: "L", action: qsTr("Apply 12 GB RAM limit") },
                    { keys: "F5", action: qsTr("Refresh status") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 64
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
