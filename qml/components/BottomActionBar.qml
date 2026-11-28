import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 底部操作栏（Google Photos 风格）：分享 添加到相册 创作 移至回收站 归档
Rectangle {
    id: bar
    height: 64
    color: Theme.surface

    signal shareRequested()
    signal addToAlbumRequested()
    signal createRequested()
    signal trashRequested()
    signal archiveRequested()

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.divider
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 4
        anchors.rightMargin: 4

        Item {
            Layout.fillWidth: true
            height: 64
            Column {
                anchors.centerIn: parent
                spacing: 2
                Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.share(); width: 22; height: 22 }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: "分享"; font.pixelSize: 10; color: Theme.onSurface }
            }
            MouseArea { anchors.fill: parent; onClicked: bar.shareRequested() }
        }
        Item {
            Layout.fillWidth: true
            height: 64
            Column {
                anchors.centerIn: parent
                spacing: 2
                Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.addAlbum(); width: 22; height: 22 }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: "添加到相册"; font.pixelSize: 10; color: Theme.onSurface }
            }
            MouseArea { anchors.fill: parent; onClicked: bar.addToAlbumRequested() }
        }
        Item {
            Layout.fillWidth: true
            height: 64
            Column {
                anchors.centerIn: parent
                spacing: 2
                Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.autoFix(); width: 22; height: 22 }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: "创作"; font.pixelSize: 10; color: Theme.onSurface }
            }
            MouseArea { anchors.fill: parent; onClicked: bar.createRequested() }
        }
        Item {
            Layout.fillWidth: true
            height: 64
            Column {
                anchors.centerIn: parent
                spacing: 2
                Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.trash(); width: 22; height: 22 }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: "移至回收站"; font.pixelSize: 10; color: Theme.onSurface }
            }
            MouseArea { anchors.fill: parent; onClicked: bar.trashRequested() }
        }
        Item {
            Layout.fillWidth: true
            height: 64
            Column {
                anchors.centerIn: parent
                spacing: 2
                Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.archive(); width: 22; height: 22 }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: "归档"; font.pixelSize: 10; color: Theme.onSurface }
            }
            MouseArea { anchors.fill: parent; onClicked: bar.archiveRequested() }
        }
    }
}
