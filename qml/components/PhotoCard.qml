import QtQuick
import QtQuick.Controls
import FenSuCloudAlbum

// 照片/视频缩略图卡片，支持多选状态
Rectangle {
    id: card
    property string mediaId: ""
    property string sourcePath: ""     // 本地源文件（生成缩略图用）
    property bool isVideo: false
    property int duration: 0
    property bool selectionMode: false
    property bool selected: false

    signal clicked()
    signal longPressed()

    color: Theme.surfaceVariant
    radius: 4
    clip: true

    // 缩略图
    Image {
        id: thumb
        anchors.fill: parent
        source: App.thumbUrl(mediaId)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize.width: 512
        visible: App.thumbUrl(mediaId) !== ""
    }
    // 无缩略图占位
    Image {
        anchors.centerIn: parent
        source: isVideo ? Icons.video() : Icons.photos()
        width: 32
        height: 32
        opacity: 0.4
        visible: App.thumbUrl(mediaId) === ""
    }

    Component.onCompleted: App.ensureThumbnail(mediaId, sourcePath, isVideo)

    // 视频角标：播放图标 + 时长
    Column {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 6
        spacing: 2
        visible: isVideo
        Image { source: Icons.play(); width: 16; height: 16 }
        Label {
            text: App.formatDuration(duration)
            color: "white"
            font.pixelSize: 10
            background: Rectangle { color: Qt.rgba(0,0,0,0.6); radius: 3 }
        }
    }

    // 选中指示器（左上角）
    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 6
        width: 22
        height: 22
        radius: 11
        color: selected ? Theme.accent : Qt.rgba(0,0,0,0.35)
        border.color: "white"
        border.width: 1.5
        visible: selectionMode
        Image {
            anchors.centerIn: parent
            source: Icons.check()
            width: 14
            height: 14
            visible: selected
        }
    }
    // 选中时边框
    Rectangle {
        anchors.fill: parent
        border.color: Theme.accent
        border.width: 3
        color: "transparent"
        visible: selectionMode && selected
    }

    // 选中缩放动画
    scale: selectionMode && selected ? 0.92 : 1.0
    Behavior on scale { NumberAnimation { duration: 120 } }

    MouseArea {
        anchors.fill: parent
        onClicked: card.clicked()
        onPressAndHold: card.longPressed()
    }
}
