import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 相册卡片（Google Photos 风格）
Rectangle {
    id: card
    property string albumId: ""
    property string albumName: ""
    property string coverPath: ""
    property int mediaCount: 0
    property string countLabel: ""
    property bool backupEnabled: false
    signal clicked()

    color: "transparent"

    Column {
        anchors.fill: parent
        spacing: 6

        // 封面
        Rectangle {
            width: parent.width
            height: parent.width * 0.75
            radius: Theme.radiusL
            color: Theme.surfaceVariant
            clip: true

            Image {
                anchors.fill: parent
                source: coverPath !== "" ? "file://" + coverPath : ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                visible: coverPath !== ""
                sourceSize.width: 512
            }
            Image {
                anchors.centerIn: parent
                source: Icons.emptyAlbum()
                width: 48
                height: 48
                opacity: 0.4
                visible: coverPath === ""
            }
            // 视频封面角标
            Image {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 6
                source: Icons.video()
                width: 20
                height: 20
                visible: false
            }
        }

        RowLayout {
            width: parent.width
            spacing: 4
            Label {
                text: albumName
                font.pixelSize: 15
                color: Theme.onBackground
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Image {
                source: backupEnabled ? Icons.cloud() : Icons.cloudOff()
                width: 16
                height: 16
                visible: false
            }
        }
        Label {
            text: countLabel
            font.pixelSize: 12
            color: Theme.onSurfaceVariant
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: card.clicked()
        onPressAndHold: card.clicked()
    }
}
