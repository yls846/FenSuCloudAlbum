import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 通用确认对话框
Dialog {
    id: dlg
    property string message: ""
    property string confirmText: "确定"
    property string cancelText: "取消"
    property bool destructive: false
    signal confirmed()
    signal canceled()

    modal: true
    anchors.centerIn: parent
    title: ""

    Label {
        text: dlg.message
        wrapMode: Text.WordWrap
        width: parent.width
    }

    footer: RowLayout {
        Layout.alignment: Qt.AlignRight
        Button {
            text: dlg.cancelText
            flat: true
            onClicked: {
                dlg.canceled()
                dlg.close()
            }
        }
        Button {
            text: dlg.confirmText
            highlighted: !dlg.destructive
            onClicked: {
                dlg.confirmed()
                dlg.close()
            }
        }
    }
}
