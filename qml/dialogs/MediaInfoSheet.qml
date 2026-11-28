import QtQuick
import QtQuick.Controls
import FenSuCloudAlbum

// 媒体详细信息底部弹层
Popup {
    id: sheet
    property string mediaId: ""
    property var mediaData: ({})

    function show(id) {
        mediaId = id
        // 从当前上下文找数据（由调用方填充 mediaData）
        open()
    }

    modal: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    x: 0
    y: parent.height - implicitHeight
    width: parent.width
    padding: 16

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusL
    }

    Column {
        width: parent.width
        spacing: 6
        Label {
            text: "详细信息"
            font.pixelSize: 13
            color: Theme.onSurfaceVariant
        }
        Label {
            text: App.mediaInfo(mediaId)
            wrapMode: Text.WordWrap
            color: Theme.onSurface
        }
    }
}
