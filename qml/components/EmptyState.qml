import QtQuick
import QtQuick.Controls
import FenSuCloudAlbum

// 空状态占位
Item {
    property string iconSource: ""
    property string text: "暂无内容"
    property string hint: ""

    Column {
        anchors.centerIn: parent
        spacing: 12
        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: iconSource !== "" ? iconSource : Icons.photos()
            width: 64
            height: 64
            opacity: 0.4
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: text
            font.pixelSize: 16
            color: Theme.onSurfaceVariant
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: hint
            font.pixelSize: 12
            color: Theme.onSurfaceVariant
            visible: hint !== ""
        }
    }
}
