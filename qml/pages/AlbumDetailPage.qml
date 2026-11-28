import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 相册详情页：相册内媒体网格 + 工具栏（重命名/删除/同步/封面）
Page {
    id: page
    background: Rectangle { color: Theme.background }

    property string albumId: App.currentAlbumId
    property var albumData: ({})
    property bool selectionMode: false
    property var selectedIds: ({})
    property int selectedCount: 0

    Component.onCompleted: loadAlbum()

    function loadAlbum() {
        for (let a of App.albums) {
            if (a.id === albumId) {
                albumData = a
                break
            }
        }
    }

    function enterSelection(mediaId) {
        selectionMode = true
        selectedIds = {}
        if (mediaId !== "")
            selectedIds[mediaId] = true
        selectedCount = Object.keys(selectedIds).length
    }
    function exitSelection() {
        selectionMode = false
        selectedIds = {}
        selectedCount = 0
    }
    function toggleSelection(mediaId) {
        if (selectedIds[mediaId] === true)
            delete selectedIds[mediaId]
        else
            selectedIds[mediaId] = true
        selectedCount = Object.keys(selectedIds).length
        if (selectedCount === 0)
            exitSelection()
    }
    function selectedList() { return Object.keys(selectedIds) }

    header: Rectangle {
        height: 56
        color: Theme.surface
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 8
            ToolButton {
                icon.source: Icons.back()
                onClicked: App.closeAlbumDetail()
            }
            Label {
                text: albumData.name || "相册"
                font.pixelSize: 20
                font.bold: true
                color: Theme.onSurface
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            ToolButton {
                icon.source: Icons.cloudUpload()
                onClicked: App.syncAlbumById(albumId)
            }
            ToolButton {
                icon.source: Icons.download()
                onClicked: App.downloadAlbumById(albumId)
            }
            ToolButton {
                icon.source: Icons.more()
                onClicked: albumMenu.open()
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
        model: App.currentAlbumMedia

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
            selectionMode: page.selectionMode
            selected: page.selectedIds[modelData.id] === true
            onClicked: {
                if (page.selectionMode) {
                    page.toggleSelection(modelData.id)
                } else {
                    App.openViewer(App.currentAlbumMedia, index)
                }
            }
            onLongPressed: {
                if (!page.selectionMode)
                    page.enterSelection(modelData.id)
                else
                    page.toggleSelection(modelData.id)
            }
        }
    }

    // 相册菜单
    Menu {
        id: albumMenu
        MenuItem {
            text: "重命名"
            onTriggered: renameDialog.open()
        }
        MenuItem {
            text: "删除相册"
            onTriggered: deleteAlbumDialog.open()
        }
        MenuItem {
            text: "同步此相册"
            onTriggered: App.syncAlbumById(albumId)
        }
    }

    Dialog {
        id: renameDialog
        anchors.centerIn: parent
        modal: true
        title: "重命名相册"
        ColumnLayout {
            width: parent.width
            TextField {
                id: renameField
                Layout.fillWidth: true
                text: albumData.name
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Button { text: "取消"; flat: true; onClicked: renameDialog.close() }
                Button {
                    text: "确定"
                    highlighted: true
                    onClicked: {
                        App.renameAlbum(albumId, renameField.text)
                        renameDialog.close()
                        loadAlbum()
                    }
                }
            }
        }
    }

    Dialog {
        id: deleteAlbumDialog
        anchors.centerIn: parent
        modal: true
        title: "删除相册"
        Label { text: "确定删除相册及其内容？本地文件将保留在回收缓存中。" }
        footer: RowLayout {
            Layout.alignment: Qt.AlignRight
            Button { text: "取消"; flat: true; onClicked: deleteAlbumDialog.close() }
            Button {
                text: "删除"
                highlighted: true
                onClicked: {
                    App.deleteAlbum(albumId)
                    deleteAlbumDialog.close()
                }
            }
        }
    }
}
