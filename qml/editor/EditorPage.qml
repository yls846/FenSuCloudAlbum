import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 照片编辑器页面（参考 Google Photos 编辑界面）
// 分类：自动 / 剪裁 / 调整 / 滤镜（标记为后续版本扩展）
Rectangle {
    id: editor
    color: "black"

    property string currentPreview: ""

    Connections {
        target: App
        function onEditorPreviewChanged() {
            editor.currentPreview = App.editedPreview()
        }
        function onEditorError(message) {
            errorLabel.text = message
        }
    }

    // 预览
    PinchImage {
        id: previewImage
        anchors.fill: parent
        anchors.bottomMargin: controlPanel.height + 60
        source: editor.currentPreview
        interactive: false
    }
    Label {
        id: errorLabel
        anchors.centerIn: parent
        color: "red"
        visible: text !== ""
    }

    // 顶部栏
    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 56
        color: Qt.rgba(0, 0, 0, 0.5)
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                icon.source: Icons.close()
                icon.color: "white"
                onClicked: App.closeEditor()
            }
            Label {
                text: "编辑"
                color: "white"
                font.pixelSize: 18
                Layout.fillWidth: true
            }
            ToolButton {
                icon.source: Icons.undo()
                icon.color: "white"
                enabled: true
                onClicked: App.undoEdit()
            }
            Button {
                text: "保存副本"
                flat: true
                onClicked: saveDialog.open()
            }
        }
    }

    // 工具分类标签
    TabBar {
        id: categoryBar
        anchors.top: parent.top
        anchors.topMargin: 56
        width: parent.width
        background: Rectangle { color: Qt.rgba(0, 0, 0, 0.4) }
        TabButton { text: "自动" }
        TabButton { text: "剪裁" }
        TabButton { text: "调整" }
        TabButton { text: "滤镜" }
    }

    // 控制面板
    Rectangle {
        id: controlPanel
        anchors.bottom: parent.bottom
        width: parent.width
        height: 200
        color: Qt.rgba(0.1, 0.1, 0.1, 0.9)

        StackLayout {
            anchors.fill: parent
            currentIndex: categoryBar.currentIndex

            // ---- 自动 ----
            ColumnLayout {
                anchors.centerIn: parent
                Label { text: "自动增强"; color: "white" }
                Button {
                    text: "应用自动增强"
                    onClicked: App.autoEnhanceImage()
                }
            }

            // ---- 剪裁 ----
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 8
                RowLayout {
                    spacing: 8
                    Button { text: "1:1"; onClicked: App.cropImage(0, 0, 1, 1) }
                    Button { text: "4:3"; onClicked: App.cropImage(0, 0, 4, 3) }
                    Button { text: "16:9"; onClicked: App.cropImage(0, 0, 16, 9) }
                    Button { text: "9:16"; onClicked: App.cropImage(0, 0, 9, 16) }
                }
                RowLayout {
                    spacing: 8
                    ToolButton {
                        icon.source: Icons.rotate()
                        icon.color: "white"
                        onClicked: App.rotateImage(90)
                    }
                    ToolButton {
                        icon.source: Icons.flip()
                        icon.color: "white"
                        onClicked: App.flipImage(true)
                    }
                    Label {
                        text: "旋转 90° / 水平翻转"
                        color: "white"
                    }
                }
                Label {
                    text: "D版裁剪为比例预置；自由拖动裁剪框在后续版本完善"
                    color: "#aaaaaa"
                    font.pixelSize: 11
                }
            }

            // ---- 调整 ----
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 4
                RowLayout {
                    Label { text: "亮度"; color: "white"; Layout.preferredWidth: 48 }
                    Slider {
                        id: brightness
                        Layout.fillWidth: true
                        from: -100; to: 100; value: 0
                        onValueChanged: updateAdjust()
                    }
                }
                RowLayout {
                    Label { text: "对比度"; color: "white"; Layout.preferredWidth: 48 }
                    Slider {
                        id: contrast
                        Layout.fillWidth: true
                        from: -100; to: 100; value: 0
                        onValueChanged: updateAdjust()
                    }
                }
                RowLayout {
                    Label { text: "饱和度"; color: "white"; Layout.preferredWidth: 48 }
                    Slider {
                        id: saturation
                        Layout.fillWidth: true
                        from: -100; to: 100; value: 0
                        onValueChanged: updateAdjust()
                    }
                }
                RowLayout {
                    Label { text: "色温"; color: "white"; Layout.preferredWidth: 48 }
                    Slider {
                        id: temperature
                        Layout.fillWidth: true
                        from: -100; to: 100; value: 0
                        onValueChanged: updateAdjust()
                    }
                }
                RowLayout {
                    Label { text: "锐度"; color: "white"; Layout.preferredWidth: 48 }
                    Slider {
                        id: sharpness
                        Layout.fillWidth: true
                        from: 0; to: 100; value: 0
                        onValueChanged: updateAdjust()
                    }
                }
            }

            // ---- 滤镜 ----
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                RowLayout {
                    spacing: 8
                    Button { text: "鲜艳"; onClicked: App.applyImageFilter("vivid", 1.0) }
                    Button { text: "黑白"; onClicked: App.applyImageFilter("mono", 1.0) }
                    Button { text: "暖色"; onClicked: App.applyImageFilter("warm", 1.0) }
                    Button { text: "冷色"; onClicked: App.applyImageFilter("cool", 1.0) }
                    Button { text: "褪色"; onClicked: App.applyImageFilter("fade", 1.0) }
                }
                Label {
                    text: "滤镜强度微调在后续版本提供"
                    color: "#aaaaaa"
                    font.pixelSize: 11
                }
            }
        }
    }

    function updateAdjust() {
        App.applyEdit({
            "brightness": brightness.value,
            "contrast": contrast.value,
            "saturation": saturation.value,
            "temperature": temperature.value,
            "sharpness": sharpness.value
        })
    }

    // 保存对话框
    Dialog {
        id: saveDialog
        anchors.centerIn: parent
        modal: true
        title: "保存编辑结果"
        ColumnLayout {
            width: parent.width
            Label { text: "保存副本将生成新文件，原始照片保持不变。" }
            Button {
                text: "保存副本"
                Layout.fillWidth: true
                highlighted: true
                onClicked: {
                    const base = App.editingSource
                    const idx = base.lastIndexOf(".")
                    const dest = base.slice(0, idx) + "_edited.jpg"
                    if (App.saveEditedCopy(dest))
                        App.closeEditor()
                    saveDialog.close()
                }
            }
            Button {
                text: "替换原图（保留 .orig 备份）"
                Layout.fillWidth: true
                onClicked: {
                    if (App.saveEditedCopy(App.editingSource)) {
                        // 替换原图
                        App.closeEditor()
                    }
                    saveDialog.close()
                }
            }
        }
    }
}
