import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
import FenSuCloudAlbum

// 全屏查看器：黑色沉浸背景、缩放、左右滑动切换、视频播放、信息、操作
Rectangle {
    id: viewer
    color: "black"

    property var items: App.viewerItems
    property int index: App.viewerIndex
    property var current: items.length > 0 ? items[Math.min(index, items.length - 1)] : ({})

    // 左右滑动切换
    SwipeView {
        id: swipe
        anchors.fill: parent
        currentIndex: viewer.index
        interactive: items.length > 1

        Repeater {
            model: items
            Item {
                // 视频播放
                MediaPlayer {
                    id: player
                    source: modelData.localPath !== "" ? "file://" + modelData.localPath : ""
                    audioOutput: AudioOutput {}
                }
                VideoOutput {
                    anchors.fill: parent
                    fillMode: VideoOutput.PreserveAspectFit
                    visible: modelData.isVideo
                }
                // 图片
                PinchImage {
                    anchors.fill: parent
                    visible: !modelData.isVideo
                    source: App.thumbUrl(modelData.id) !== "" ? App.thumbUrl(modelData.id)
                        : (modelData.localPath !== "" ? "file://" + modelData.localPath : "")
                    interactive: true
                    onSingleTapped: viewer.toggleBars()
                }
                Component.onCompleted: {
                    App.ensureThumbnail(modelData.id, modelData.localPath, modelData.isVideo)
                    if (modelData.isVideo)
                        player.play()
                }
                Component.onDestruction: player.stop()
            }
        }
        onCurrentIndexChanged: viewer.index = currentIndex
    }

    property bool barsVisible: true
    function toggleBars() { barsVisible = !barsVisible }

    // 顶部栏
    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 56
        color: Qt.rgba(0, 0, 0, 0.5)
        visible: barsVisible
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                icon.source: Icons.back()
                icon.color: "white"
                onClicked: App.closeViewer()
            }
            Label {
                text: current.fileName || ""
                color: "white"
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Label {
                text: (viewer.index + 1) + " / " + items.length
                color: "white"
            }
            ToolButton {
                icon.source: Icons.edit()
                icon.color: "white"
                visible: current.localPath !== "" && !current.isVideo
                onClicked: App.openEditor(current.localPath)
            }
            ToolButton {
                icon.source: Icons.more()
                icon.color: "white"
                onClicked: viewerMenu.open()
            }
        }
    }

    // 底部信息条
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 48
        color: Qt.rgba(0, 0, 0, 0.5)
        visible: barsVisible
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            Label {
                text: (current.sizeLabel || "") + "  " + (current.syncStatus || "")
                color: "white"
                font.pixelSize: 12
                Layout.fillWidth: true
            }
            ToolButton {
                icon.source: Icons.share()
                icon.color: "white"
                onClicked: App.shareLocalFile(current.localPath)
            }
            ToolButton {
                icon.source: Icons.download()
                icon.color: "white"
                onClicked: App.downloadOriginal(current.id)
            }
            ToolButton {
                icon.source: Icons.info()
                icon.color: "white"
                onClicked: infoPopup.open()
            }
        }
    }

    // 查看器菜单
    Menu {
        id: viewerMenu
        MenuItem {
            text: "查看详细信息"
            onTriggered: infoPopup.open()
        }
        MenuItem {
            text: "编辑"
            enabled: current.localPath !== "" && !current.isVideo
            onTriggered: App.openEditor(current.localPath)
        }
        MenuItem {
            text: "从设备中删除"
            onTriggered: confirmDelete.open()
        }
        MenuItem {
            text: "从云端删除"
            onTriggered: {
                App.deleteMedia([current.id], false, true)
            }
        }
        MenuItem {
            text: "下载原图"
            onTriggered: App.downloadOriginal(current.id)
        }
    }

    Dialog {
        id: confirmDelete
        anchors.centerIn: parent
        modal: true
        title: "删除确认"
        Label { text: "从设备和云端删除此文件？" }
        footer: RowLayout {
            Layout.alignment: Qt.AlignRight
            Button { text: "取消"; flat: true; onClicked: confirmDelete.close() }
            Button {
                text: "删除"
                highlighted: true
                onClicked: {
                    App.deleteMedia([current.id], true, true)
                    confirmDelete.close()
                    App.closeViewer()
                }
            }
        }
    }

    Popup {
        id: infoPopup
        anchors.centerIn: parent
        width: parent.width - 48
        modal: true
        padding: 16
        background: Rectangle { color: Theme.surface; radius: Theme.radiusL }
        Label {
            text: App.mediaInfo(current.id)
            wrapMode: Text.WordWrap
            color: Theme.onSurface
        }
    }

    // 同步 viewer.index 到 App
    Connections {
        target: App
        function onViewerChanged() {
            viewer.index = App.viewerIndex
        }
    }
}
