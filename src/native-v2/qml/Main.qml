import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    visible: true
    width: 1180
    height: 760
    minimumWidth: 900
    minimumHeight: 620
    title: "Phone Audio Tray"

    color: "#0D1117"

    header: Rectangle {
        height: 68
        color: "#111821"
        border.color: "#263241"
        border.width: 1

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 28
            anchors.rightMargin: 28
            spacing: 14

            Rectangle {
                width: 34
                height: 34
                radius: 10
                color: "#1D5B69"

                Text {
                    anchors.centerIn: parent
                    text: "P"
                    color: "#E8FAFC"
                    font.pixelSize: 19
                    font.bold: true
                }
            }

            ColumnLayout {
                spacing: 1
                Text {
                    text: "Phone Audio Tray"
                    color: "#F0F4F8"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    text: "Native desktop"
                    color: "#8493A5"
                    font.pixelSize: 11
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "v" + appController.applicationVersion
                color: "#8B9AAF"
                font.pixelSize: 12
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 22
        spacing: 20

        Rectangle {
            Layout.preferredWidth: 210
            Layout.fillHeight: true
            radius: 14
            color: "#111821"
            border.color: "#263241"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                Text {
                    text: "WORKSPACE"
                    color: "#718196"
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    Layout.bottomMargin: 8
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 42
                    radius: 9
                    color: "#17313A"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        spacing: 10
                        Text { text: "◈"; color: "#7DD3E0"; font.pixelSize: 17 }
                        Text { text: "Overview"; color: "#E5F7FA"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                }

                Text {
                    text: "Devices"
                    color: "#A8B5C5"
                    font.pixelSize: 13
                    leftPadding: 12
                }
                Text {
                    text: "Audio"
                    color: "#A8B5C5"
                    font.pixelSize: 13
                    leftPadding: 12
                }
                Text {
                    text: "Settings"
                    color: "#A8B5C5"
                    font.pixelSize: 13
                    leftPadding: 12
                }

                Item { Layout.fillHeight: true }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: "#263241"
                }

                Text {
                    text: "ENGINE"
                    color: "#718196"
                    font.pixelSize: 10
                    font.weight: Font.Bold
                }
                Text {
                    text: "Not started"
                    color: "#D4A85D"
                    font.pixelSize: 12
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18

            ColumnLayout {
                spacing: 5
                Text {
                    text: "Overview"
                    color: "#F0F4F8"
                    font.pixelSize: 27
                    font.weight: Font.DemiBold
                }
                Text {
                    text: "Manage device connections and audio sessions."
                    color: "#8B9AAF"
                    font.pixelSize: 13
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 16
                rowSpacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 430
                    radius: 13
                    color: "#111821"
                    border.color: "#263241"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "DEVICE"; color: "#8292A6"; font.pixelSize: 10; font.weight: Font.Bold }
                            Item { Layout.fillWidth: true }
                            Button {
                                text: appController.discovering ? "Cancel" : "Refresh"
                                enabled: !appController.wirelessOperationActive || appController.discovering
                                onClicked: appController.discovering
                                    ? appController.cancelDiscovery()
                                    : appController.refreshDevices()
                            }
                        }
                        Text {
                            text: appController.connectionStatus
                            color: "#F0F4F8"
                            font.pixelSize: 19
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: appController.discoveryMessage
                            color: "#8493A5"
                            font.pixelSize: 11
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        Text {
                            text: "ADB DEVICES"
                            color: "#718196"
                            font.pixelSize: 9
                            font.weight: Font.Bold
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 90
                            clip: true
                            spacing: 4
                            model: appController.discoveredDevices
                            delegate: RowLayout {
                                width: ListView.view.width
                                spacing: 8
                                Text {
                                    text: modelData.model
                                    color: "#DCE6F1"
                                    font.pixelSize: 12
                                    Layout.preferredWidth: 130
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: modelData.state + " · " + modelData.transport
                                    color: "#8B9AAF"
                                    font.pixelSize: 11
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: "#263241"
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "WIRELESS DEBUGGING SERVICES"
                                color: "#718196"
                                font.pixelSize: 9
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: appController.mdnsStatus
                                color: "#8B9AAF"
                                font.pixelSize: 10
                                elide: Text.ElideRight
                            }
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 4
                            model: appController.discoveredServices
                            delegate: RowLayout {
                                width: ListView.view.width
                                spacing: 8
                                Text {
                                    text: modelData.serviceInstance + " · " + modelData.serviceType
                                    color: "#DCE6F1"
                                    font.pixelSize: 11
                                    Layout.preferredWidth: 190
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: modelData.endpoint
                                    color: "#8B9AAF"
                                    font.pixelSize: 11
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                Button {
                                    visible: modelData.serviceType === "_adb-tls-connect._tcp."
                                    enabled: !appController.wirelessOperationActive && !appController.discovering
                                    text: "Connect"
                                    onClicked: appController.connectWirelessService(modelData.endpoint)
                                }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: "#263241"
                        }
                        Text {
                            text: "PAIR NEW WIRELESS DEVICE"
                            color: "#718196"
                            font.pixelSize: 9
                            font.weight: Font.Bold
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                id: pairingEndpoint
                                Layout.fillWidth: true
                                placeholderText: "Phone pairing address · host:port"
                                selectByMouse: true
                            }
                            TextField {
                                id: pairingCode
                                Layout.preferredWidth: 118
                                placeholderText: "6-digit code"
                                echoMode: TextInput.Password
                                maximumLength: 6
                                inputMethodHints: Qt.ImhDigitsOnly
                            }
                            Button {
                                text: "Pair"
                                enabled: !appController.wirelessOperationActive && !appController.discovering
                                onClicked: {
                                    appController.pairWirelessDevice(pairingEndpoint.text, pairingCode.text)
                                    pairingCode.clear()
                                }
                            }
                        }
                        Text {
                            text: "Security note: ADB receives the pairing code as a process argument; privileged local process-inspection tools may be able to observe it while pairing runs."
                            color: "#D4A85D"
                            font.pixelSize: 9
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: appController.wirelessOperationState + " · " + appController.wirelessOperationMessage
                                color: "#8B9AAF"
                                font.pixelSize: 10
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                            Button {
                                visible: appController.wirelessOperationActive
                                text: "Cancel"
                                onClicked: appController.cancelWirelessOperation()
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 150
                    radius: 13
                    color: "#111821"
                    border.color: "#263241"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 9
                        Text { text: "SESSION"; color: "#8292A6"; font.pixelSize: 10; font.weight: Font.Bold }
                        Text { text: appController.sessionStatus; color: "#F0F4F8"; font.pixelSize: 19; font.weight: Font.DemiBold }
                        Text { text: "No audio or video session is running."; color: "#8493A5"; font.pixelSize: 11 }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.columnSpan: 2
                    Layout.preferredHeight: 188
                    radius: 13
                    color: "#111821"
                    border.color: "#263241"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 10
                        Text { text: "PERFORMANCE"; color: "#8292A6"; font.pixelSize: 10; font.weight: Font.Bold }
                        Text { text: "No measurements yet"; color: "#F0F4F8"; font.pixelSize: 18; font.weight: Font.DemiBold }
                        Text {
                            text: "Latency, jitter, frame rate and audio buffer metrics will appear after a real session is connected. No placeholder performance numbers are shown."
                            color: "#8493A5"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }
        }
    }
}
