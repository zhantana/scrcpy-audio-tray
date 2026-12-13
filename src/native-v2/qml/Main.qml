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
    title: "手机音频托盘"

    color: "#0D1117"
    property string selectedSection: "overview"
    property string selectedDeviceSerial: ""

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
                    text: "手机音频托盘"
                    color: "#F0F4F8"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    text: "原生桌面版"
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
                    text: "工作区"
                    color: "#718196"
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    Layout.bottomMargin: 8
                }

                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    text: "◈  总览"
                    checkable: true
                    checked: window.selectedSection === "overview"
                    onClicked: {
                        window.selectedSection = "overview"
                        overviewFlick.contentY = 0
                    }
                    background: Rectangle {
                        radius: 9
                        color: parent.checked ? "#17313A" : "transparent"
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.checked ? "#E5F7FA" : "#A8B5C5"
                        font.pixelSize: 13
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                    }
                }
                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    text: "设备"
                    checkable: true
                    checked: window.selectedSection === "devices"
                    onClicked: {
                        window.selectedSection = "devices"
                        overviewFlick.contentY = devicePanel.mapToItem(overviewColumn, 0, 0).y
                    }
                    background: Rectangle {
                        radius: 9
                        color: parent.checked ? "#17313A" : "transparent"
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.checked ? "#E5F7FA" : "#A8B5C5"
                        font.pixelSize: 13
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                    }
                }
                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    text: "音频"
                    checkable: true
                    checked: window.selectedSection === "audio"
                    onClicked: {
                        window.selectedSection = "audio"
                        overviewFlick.contentY = sessionPanel.mapToItem(overviewColumn, 0, 0).y
                    }
                    background: Rectangle {
                        radius: 9
                        color: parent.checked ? "#17313A" : "transparent"
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.checked ? "#E5F7FA" : "#A8B5C5"
                        font.pixelSize: 13
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                    }
                }
                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    text: "设置"
                    checkable: true
                    checked: window.selectedSection === "settings"
                    onClicked: {
                        window.selectedSection = "settings"
                        overviewFlick.contentY = settingsNotice.y
                    }
                    background: Rectangle {
                        radius: 9
                        color: parent.checked ? "#17313A" : "transparent"
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.checked ? "#E5F7FA" : "#A8B5C5"
                        font.pixelSize: 13
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                    }
                }

                Item { Layout.fillHeight: true }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: "#263241"
                }

                Text {
                    text: "运行引擎"
                    color: "#718196"
                    font.pixelSize: 10
                    font.weight: Font.Bold
                }
                Text {
                    text: "尚未启动"
                    color: "#D4A85D"
                    font.pixelSize: 12
                }
            }
        }

        Flickable {
            id: overviewFlick
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: overviewColumn.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            flickableDirection: Flickable.VerticalFlick
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: overviewColumn
                width: overviewFlick.width
                spacing: 18

            ColumnLayout {
                spacing: 5
                Text {
                    text: "总览"
                    color: "#F0F4F8"
                    font.pixelSize: 27
                    font.weight: Font.DemiBold
                }
                Text {
                    text: "管理设备连接与音频会话。"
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
                    id: devicePanel
                    Layout.fillWidth: true
                    Layout.preferredHeight: 560
                    radius: 13
                    color: "#111821"
                    border.color: "#263241"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "设备连接"; color: "#8292A6"; font.pixelSize: 10; font.weight: Font.Bold }
                            Item { Layout.fillWidth: true }
                            Button {
                                text: appController.discovering ? "取消发现" : "刷新设备"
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
                            text: "ADB 设备列表"
                            color: "#718196"
                            font.pixelSize: 9
                            font.weight: Font.Bold
                        }
                        ListView {
                            id: deviceList
                            Layout.fillWidth: true
                            Layout.preferredHeight: 90
                            clip: true
                            spacing: 2
                            model: appController.discoveredDevices
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                            delegate: ItemDelegate {
                                width: ListView.view.width
                                height: 36
                                highlighted: window.selectedDeviceSerial === modelData.serial
                                onClicked: window.selectedDeviceSerial = modelData.serial
                                background: Rectangle {
                                    radius: 6
                                    color: parent.highlighted ? "#17313A" : "transparent"
                                }
                                contentItem: RowLayout {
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
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: "#263241"
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "无线调试服务（mDNS）"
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
                            Layout.preferredHeight: 92
                            clip: true
                            spacing: 4
                            model: appController.discoveredServices
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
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
                                    text: "连接"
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
                            text: "配对新无线设备"
                            color: "#718196"
                            font.pixelSize: 9
                            font.weight: Font.Bold
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                id: pairingEndpoint
                                Layout.fillWidth: true
                                placeholderText: "手机配对地址（主机:端口）"
                                selectByMouse: true
                            }
                            TextField {
                                id: pairingCode
                                Layout.preferredWidth: 118
                                placeholderText: "六位配对码"
                                echoMode: TextInput.Password
                                maximumLength: 6
                                inputMethodHints: Qt.ImhDigitsOnly
                            }
                            Button {
                                text: "配对"
                                enabled: !appController.wirelessOperationActive && !appController.discovering
                                onClicked: {
                                    appController.pairWirelessDevice(pairingEndpoint.text, pairingCode.text)
                                    pairingCode.clear()
                                }
                            }
                        }
                        Text {
                            text: "安全提示：配对码会作为进程参数传递给 ADB；配对期间，具有足够权限的本机进程检查工具可能读取到该参数。"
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
                                text: "取消操作"
                                onClicked: appController.cancelWirelessOperation()
                            }
                        }
                    }
                }

                Rectangle {
                    id: sessionPanel
                    Layout.fillWidth: true
                    Layout.preferredHeight: 150
                    radius: 13
                    color: "#111821"
                    border.color: "#263241"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 9
                        Text { text: "会话状态"; color: "#8292A6"; font.pixelSize: 10; font.weight: Font.Bold }
                        Text { text: appController.sessionStatus; color: "#F0F4F8"; font.pixelSize: 19; font.weight: Font.DemiBold }
                        Text { text: "当前没有正在运行的音频或视频会话。"; color: "#8493A5"; font.pixelSize: 11 }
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
                        Text { text: "性能监测"; color: "#8292A6"; font.pixelSize: 10; font.weight: Font.Bold }
                        Text { text: "暂无性能数据"; color: "#F0F4F8"; font.pixelSize: 18; font.weight: Font.DemiBold }
                        Text {
                            text: "建立真实会话后，将在此显示延迟、抖动、帧率和音频缓冲区指标。当前不会显示虚构的性能数值。"
                            color: "#8493A5"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            Rectangle {
                id: settingsNotice
                Layout.fillWidth: true
                Layout.preferredHeight: 74
                radius: 13
                color: "#111821"
                border.color: "#263241"
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    Text {
                        text: "设置"
                        color: "#F0F4F8"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    Text {
                        text: "设置页面尚未实现；当前版本可进行设备发现、无线配对和显式连接。"
                        color: "#8493A5"
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Item { Layout.preferredHeight: 8 }
            }
        }
    }
}
