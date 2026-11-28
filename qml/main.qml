import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

ApplicationWindow {
    id: win
    width: 400
    height: 800
    visible: true
    title: "FenSu Cloud Album"
    color: Theme.background

    Connections {
        target: App
        function onToast(message) { toast.show(message) }
    }

    // 底部导航 + 页面
    TabShell {
        anchors.fill: parent
    }

    // 相册详情（覆盖层）
    Loader {
        anchors.fill: parent
        active: App.albumDetailOpen
        sourceComponent: AlbumDetailPage {}
    }

    // 全屏查看器
    Loader {
        anchors.fill: parent
        active: App.viewerOpen
        sourceComponent: ViewerPage {}
    }

    // 照片编辑器
    Loader {
        anchors.fill: parent
        active: App.editorOpen
        sourceComponent: EditorPage {}
    }

    // 设置页
    Loader {
        anchors.fill: parent
        active: App.settingsOpen
        sourceComponent: SettingsPage {}
    }

    // Toast
    Popup {
        id: toast
        x: (win.width - toastContent.width) / 2
        y: win.height - 140
        padding: 0
        background: Rectangle {
            color: Theme.onBackground
            radius: 24
        }
        contentItem: Label {
            id: toastContent
            text: ""
            color: Theme.background
            padding: 14
        }
        function show(message) {
            toastContent.text = message
            open()
            toastTimer.restart()
        }
        Timer {
            id: toastTimer
            interval: 2500
            onTriggered: toast.close()
        }
    }
}
