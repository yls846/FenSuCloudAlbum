import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 相册选择对话框（移动到/复制到目标相册）
Dialog {
    id: dlg
    property var mediaIds: []
    property string mode: "move"     // "move" | "copy"
    signal picked(string albumId)

    modal: true
    anchors.centerIn: parent
    width: parent.width - 48
    title: mode === "move" ? "移动到相册" : "复制到相册"

    ColumnLayout {
        width: parent.width
        spacing: 4
        ListView {
            Layout.preferredHeight: Math.min(400, App.albums.length * 48)
            Layout.fillWidth: true
            model: App.albums
            delegate: ItemDelegate {
                width: parent.width
                text: modelData.name
                onClicked: {
                    dlg.picked(modelData.id)
                    dlg.close()
                }
            }
        }
        Button {
            Layout.fillWidth: true
            text: "取消"
            flat: true
            onClicked: dlg.close()
        }
    }
}
