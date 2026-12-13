import QtQuick
import QtQuick.Controls

ApplicationWindow {
    visible: true
    width: 800
    height: 480
    title: "Qt 6 UCRT64 smoke test"

    Text {
        anchors.centerIn: parent
        text: "Qt Quick / C++20 toolchain OK"
        font.pixelSize: 24
    }
}
