import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 文本输入对话框
Dialog {
    id: dlg
    property string titleText: ""
    property string placeholder: ""
    property string initialText: ""
    signal submitted(string text)

    modal: true
    anchors.centerIn: parent
    title: titleText

    ColumnLayout {
        width: parent.width
        spacing: 12
        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: dlg.placeholder
            text: dlg.initialText
            onAccepted: submit()
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Button {
                text: "取消"
                flat: true
                onClicked: dlg.close()
            }
            Button {
                text: "确定"
                highlighted: true
                onClicked: submit()
            }
        }
    }

    function submit() {
        dlg.submitted(field.text)
        dlg.close()
    }
}
