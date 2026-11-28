import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 横向日期时间线：点击跳转到对应日期分组
Item {
    id: chips
    property var groups: []
    property int currentIndex: -1
    signal jumpTo(int index)

    height: 44

    ListView {
        anchors.fill: parent
        orientation: ListView.Horizontal
        model: groups
        spacing: 6
        clip: true
        leftMargin: 8
        rightMargin: 8

        delegate: Rectangle {
            width: label.implicitWidth + 24
            height: 32
            anchors.verticalCenter: parent.verticalCenter
            radius: 16
            color: index === chips.currentIndex ? Theme.accent : Theme.surfaceVariant
            Label {
                id: label
                anchors.centerIn: parent
                text: modelData.title
                font.pixelSize: 12
                color: index === chips.currentIndex ? Theme.onPrimary : Theme.onSurface
            }
            MouseArea {
                anchors.fill: parent
                onClicked: chips.jumpTo(index)
            }
        }
    }
}
