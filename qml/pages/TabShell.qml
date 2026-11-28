import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 底部导航容器：相册 / 全部照片 / 创作 / 搜索
Item {
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        StackLayout {
            id: pageStack
            Layout.fillHeight: true
            currentIndex: tabBar.currentIndex

            AlbumsPage {}
            PhotosPage {}
            CreatePage {}
            SearchPage {}
        }

        // 底部导航栏
        TabBar {
            id: tabBar
            Layout.preferredHeight: 64
            background: Rectangle {
                color: Theme.surface
                Rectangle {
                    anchors.top: parent.top
                    width: parent.width
                    height: 1
                    color: Theme.divider
                }
            }

            TabButton {
                height: 64
                contentItem: Column {
                    spacing: 2
                    anchors.centerIn: parent
                    Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.albums(); width: 24; height: 24 }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: "相册"; font.pixelSize: 11; color: Theme.onSurface }
                }
            }
            TabButton {
                height: 64
                contentItem: Column {
                    spacing: 2
                    anchors.centerIn: parent
                    Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.photos(); width: 24; height: 24 }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: "全部照片"; font.pixelSize: 11; color: Theme.onSurface }
                }
            }
            TabButton {
                height: 64
                contentItem: Column {
                    spacing: 2
                    anchors.centerIn: parent
                    Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.create(); width: 24; height: 24 }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: "创作"; font.pixelSize: 11; color: Theme.onSurface }
                }
            }
            TabButton {
                height: 64
                contentItem: Column {
                    spacing: 2
                    anchors.centerIn: parent
                    Image { anchors.horizontalCenter: parent.horizontalCenter; source: Icons.search(); width: 24; height: 24 }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: "搜索"; font.pixelSize: 11; color: Theme.onSurface }
                }
            }
        }
    }
}
