import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 搜索页面
Page {
    id: page
    background: Rectangle { color: Theme.background }

    header: Rectangle {
        height: 64
        color: Theme.surface
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                Layout.fillWidth: true
                height: 40
                radius: 20
                color: Theme.surfaceVariant
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 8
                    Image { source: Icons.search(); width: 18; height: 18 }
                    TextField {
                        id: searchField
                        Layout.fillWidth: true
                        placeholderText: "搜索照片"
                        background: null
                        onTextChanged: App.search(text)
                    }
                }
            }
        }
    }

    GridView {
        id: grid
        anchors.fill: parent
        anchors.margins: 4
        cellWidth: grid.width / columns()
        cellHeight: cellWidth
        clip: true
        model: App.searchResults

        function columns() {
            const w = grid.width
            if (w >= 900) return 6
            if (w >= 600) return 5
            if (w >= 420) return 4
            return 3
        }

        delegate: PhotoCard {
            width: grid.cellWidth - 2
            height: grid.cellHeight - 2
            mediaId: modelData.id
            sourcePath: modelData.localPath
            isVideo: modelData.isVideo === true || modelData.mediaType === "video"
            duration: modelData.duration || 0
            onClicked: App.openViewer(App.searchResults, index)
            onLongPressed: App.openViewer(App.searchResults, index)
        }
    }

    EmptyState {
        anchors.fill: parent
        visible: App.searchResults.length === 0
        iconSource: Icons.search()
        text: "无搜索结果"
        hint: searchField.text === "" ? "输入关键词开始搜索" : ""
    }
}
