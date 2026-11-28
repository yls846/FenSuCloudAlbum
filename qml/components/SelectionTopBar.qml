import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 多选模式顶部工具栏：[X] 数量  分享 + 删除 ⋮
Rectangle {
    id: bar
    property int selectedCount: 0
    signal exitSelection()
    signal shareRequested()
    signal addToAlbumRequested()
    signal deleteRequested()
    signal moreRequested()
    signal selectAllRequested()

    height: 56
    color: Theme.surface

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 4

        ToolButton {
            icon.source: Icons.close()
            onClicked: bar.exitSelection()
        }
        Label {
            text: selectedCount
            font.pixelSize: 18
            font.bold: true
            color: Theme.onSurface
        }
        Item { Layout.fillWidth: true }
        ToolButton {
            icon.source: Icons.share()
            onClicked: bar.shareRequested()
        }
        ToolButton {
            icon.source: Icons.addAlbum()
            onClicked: bar.addToAlbumRequested()
        }
        ToolButton {
            icon.source: Icons.trash()
            onClicked: bar.deleteRequested()
        }
        ToolButton {
            icon.source: Icons.more()
            onClicked: bar.moreRequested()
        }
    }
}
