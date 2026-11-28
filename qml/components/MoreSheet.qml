import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 更多菜单（底部弹出），根据媒体类型动态显示条目
Popup {
    id: sheet
    property var mediaItems: []       // 选中媒体 QVariantMap 列表
    property bool singleItem: mediaItems.length === 1
    property bool allPhotos: mediaItems.length > 0 &&
                             mediaItems.every(function(m) { return !m.isVideo })

    signal actionPicked(string action)

    modal: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    x: 0
    y: parent.height - implicitHeight
    width: parent.width
    padding: 8

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusL
    }

    ColumnLayout {
        width: parent.width

        Label {
            text: "更多操作"
            font.pixelSize: 12
            color: Theme.onSurfaceVariant
            padding: 8
        }

        Repeater {
            model: menuActions
            delegate: ItemDelegate {
                Layout.fillWidth: true
                text: modelData.label
                icon.source: modelData.icon
                onClicked: {
                    sheet.actionPicked(modelData.action)
                    sheet.close()
                }
            }
        }
    }

    function buildActions() {
        const acts = [
            { action: "editDateTime", label: "修改日期和时间", icon: Icons.calendar() },
            { action: "moveToAlbum", label: "移动到文件夹", icon: Icons.emptyAlbum() },
            { action: "copyToAlbum", label: "复制到文件夹", icon: Icons.addAlbum() },
            { action: "downloadOriginal", label: "下载原图", icon: Icons.download() },
            { action: "deleteDevice", label: "从设备中删除", icon: Icons.trash() },
            { action: "deleteCloud", label: "从云端删除", icon: Icons.cloudOff() },
            { action: "resync", label: "重新同步", icon: Icons.refresh() },
            { action: "details", label: "查看详细信息", icon: Icons.info() },
        ]
        return acts
    }

    property var menuActions: buildActions()
}
