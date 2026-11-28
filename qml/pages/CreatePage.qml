import QtQuick
import QtQuick.Controls
import FenSuCloudAlbum

// 创作页面（D版：占位，回忆/拼贴后续版本实现）
Page {
    id: page
    background: Rectangle { color: Theme.background }

    header: Rectangle {
        height: 56
        color: Theme.surface
        Label {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: "创作"
            font.pixelSize: 22
            font.bold: true
            color: Theme.onSurface
        }
    }

    EmptyState {
        anchors.fill: parent
        iconSource: Icons.autoFix()
        text: "创作功能即将到来"
        hint: "回忆、拼贴画、动画等将在后续版本推出"
    }
}
