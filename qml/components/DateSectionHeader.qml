import QtQuick
import QtQuick.Controls
import FenSuCloudAlbum

// 日期分组标题
Item {
    property string title: ""
    height: 36
    Label {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: title
        font.pixelSize: 14
        font.bold: true
        color: Theme.onBackground
    }
}
