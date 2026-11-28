import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 全部照片页面：日期分组 + 多选模式 + 日期时间线
Page {
    id: page
    background: Rectangle { color: Theme.background }

    property bool selectionMode: false
    property var selectedIds: ({})
    property int selectedCount: 0

    // 多选状态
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
        if (selectedIds[mediaId] === true) {
            delete selectedIds[mediaId]
        } else {
            selectedIds[mediaId] = true
        }
        selectedCount = Object.keys(selectedIds).length
        if (selectedCount === 0)
            exitSelection()
    }
    function selectedList() {
        return Object.keys(selectedIds)
    }
    function isSelected(mediaId) {
        return selectedIds[mediaId] === true
    }

    // 顶部栏：普通模式 / 多选模式
    header: Loader {
        sourceComponent: selectionMode ? selectionBar : normalHeader
    }

    Component {
        id: normalHeader
        Rectangle {
            height: 56
            width: page.width
            color: Theme.surface
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 8
                Label {
                    text: "全部照片"
                    font.pixelSize: 22
                    font.bold: true
                    color: Theme.onSurface
                    Layout.fillWidth: true
                }
                ToolButton {
                    width: 44
                    height: 44
                    icon.source: Icons.refresh()
                    onClicked: App.refreshPhotos()
                }
                ToolButton {
                    width: 44
                    height: 44
                    icon.source: Icons.settings()
                    onClicked: App.openSettings()
                }
            }
        }
    }

    Component {
        id: selectionBar
        SelectionTopBar {
            selectedCount: page.selectedCount
            onExitSelection: page.exitSelection()
            onShareRequested: confirmDelete.visible = false
            onAddToAlbumRequested: albumPicker.openForMove()
            onDeleteRequested: confirmDialog.open()
            onMoreRequested: moreSheet.open()
            onSelectAllRequested: {
                selectedIds = {}
                for (let g of App.photoGroups)
                    for (let m of g.items)
                        selectedIds[m.id] = true
                selectedCount = Object.keys(selectedIds).length
            }
        }
    }

    // 日期时间线
    DateChips {
        id: chips
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 40
        groups: App.photoGroups
        onJumpTo: function(index) {
            listView.positionViewAtIndex(index, ListView.Beginning)
        }
    }

    // 日期分组列表
    ListView {
        id: listView
        anchors.top: chips.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: page.selectionMode ? bottomBar.top : parent.bottom
        clip: true
        model: App.photoGroups
        spacing: 8

        // 滚动与时间线联动
        onContentYChanged: {
            let best = -1
            for (let i = 0; i < contentItem.children.length; ++i) {
                const child = contentItem.children[i]
                if (child.y <= contentY + listView.height / 3)
                    best = i
            }
            if (best !== chips.currentIndex)
                chips.currentIndex = best
        }

        delegate: Column {
            width: listView.width
            spacing: 4

            DateSectionHeader {
                width: parent.width
                title: modelData.title
            }

            GridView {
                id: photoGrid
                width: parent.width
                height: Math.ceil(modelData.items.length / photoGrid.columns()) * photoGrid.cellHeight + 4
                cellWidth: parent.width / photoGrid.columns()
                cellHeight: cellWidth
                interactive: false
                model: modelData.items
                clip: true

                function columns() {
                    const w = parent.width
                    if (w >= 900) return 6
                    if (w >= 600) return 5
                    if (w >= 420) return 4
                    return 3
                }

                delegate: PhotoCard {
                    width: photoGrid.cellWidth - 2
                    height: photoGrid.cellHeight - 2
                    mediaId: modelData.id
                    sourcePath: modelData.localPath
                    isVideo: modelData.isVideo === true || modelData.mediaType === "video"
                    duration: modelData.duration || 0
                    selectionMode: page.selectionMode
                    selected: page.isSelected(modelData.id)

                    onClicked: {
                        if (page.selectionMode) {
                            page.toggleSelection(modelData.id)
                        } else {
                            // 打开查看器：扁平化所有照片
                            const flat = []
                            let target = 0
                            for (let g of App.photoGroups) {
                                for (let m of g.items) {
                                    if (m.id === modelData.id)
                                        target = flat.length
                                    flat.push(m)
                                }
                            }
                            App.openViewer(flat, target)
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
        }
    }

    EmptyState {
        anchors.fill: parent
        visible: App.photoGroups.length === 0
        iconSource: Icons.photos()
        text: "没有照片"
        hint: "在设置中配置 WebDAV 并同步相册"
    }

    // 多选模式底部操作栏
    BottomActionBar {
        id: bottomBar
        anchors.bottom: parent.bottom
        width: parent.width
        visible: page.selectionMode
        onShareRequested: {
            // 分享本地文件
            if (page.selectedCount === 1) {
                const id = page.selectedList()[0]
                App.shareLocalFile(id)
            }
        }
        onAddToAlbumRequested: albumPicker.openForMove()
        onCreateRequested: {}
        onTrashRequested: confirmDelete.open()
        onArchiveRequested: confirmArchive.open()
    }

    // 删除确认
    Dialog {
        id: confirmDelete
        anchors.centerIn: parent
        modal: true
        title: "删除确认"
        Label {
            text: "确定要删除选中的 " + page.selectedCount + " 项吗？\n将从设备和云端同时删除。"
            wrapMode: Text.WordWrap
        }
        footer: RowLayout {
            Layout.alignment: Qt.AlignRight
            Button { text: "取消"; flat: true; onClicked: confirmDelete.close() }
            Button {
                text: "删除"
                highlighted: true
                onClicked: {
                    App.deleteMedia(page.selectedList(), true, true)
                    page.exitSelection()
                    confirmDelete.close()
                }
            }
        }
    }

    // 归档确认
    Dialog {
        id: confirmArchive
        anchors.centerIn: parent
        modal: true
        title: "归档确认"
        Label { text: "将选中项移至归档相册？" }
        footer: RowLayout {
            Layout.alignment: Qt.AlignRight
            Button { text: "取消"; flat: true; onClicked: confirmArchive.close() }
            Button {
                text: "归档"
                highlighted: true
                onClicked: {
                    App.moveMediaToAlbum(page.selectedList(), "archive")
                    page.exitSelection()
                    confirmArchive.close()
                }
            }
        }
    }

    // 相册选择器（移动到文件夹）
    Dialog {
        id: albumPicker
        anchors.centerIn: parent
        modal: true
        title: "选择目标相册"
        width: parent.width - 48
        property bool moveMode: true

        function openForMove() {
            moveMode = true
            open()
        }

        ColumnLayout {
            width: parent.width
            spacing: 4
            Repeater {
                model: App.albums
                delegate: ItemDelegate {
                    Layout.fillWidth: true
                    text: modelData.name
                    onClicked: {
                        App.moveMediaToAlbum(page.selectedList(), modelData.id)
                        page.exitSelection()
                        albumPicker.close()
                    }
                }
            }
            Button {
                Layout.fillWidth: true
                text: "取消"
                flat: true
                onClicked: albumPicker.close()
            }
        }
    }

    // 更多菜单
    MoreSheet {
        id: moreSheet
        mediaItems: page.selectedList().map(function(id) {
            for (let g of App.photoGroups)
                for (let m of g.items)
                    if (m.id === id) return m
            return {}
        })
        onActionPicked: function(action) {
            const ids = page.selectedList()
            switch (action) {
            case "editDateTime":
                dateDialog.open()
                break
            case "moveToAlbum":
                albumPicker.openForMove()
                break
            case "deleteDevice":
                App.deleteMedia(ids, true, false)
                page.exitSelection()
                break
            case "deleteCloud":
                App.deleteMedia(ids, false, true)
                page.exitSelection()
                break
            case "downloadOriginal":
                for (let id of ids)
                    App.downloadOriginal(id)
                page.exitSelection()
                break
            case "details":
                if (ids.length === 1)
                    infoSheet.show(ids[0])
                break
            case "resync":
                App.syncAll()
                break
            }
        }
    }

    // 修改日期对话框
    Dialog {
        id: dateDialog
        anchors.centerIn: parent
        modal: true
        title: "修改日期和时间"
        width: parent.width - 48
        property var targetIds: []

        function open() {
            targetIds = page.selectedList()
            visible = true
        }

        ColumnLayout {
            width: parent.width
            spacing: 12
            Label { text: "日期（YYYY-MM-DD）" }
            TextField {
                id: dateField
                Layout.fillWidth: true
                text: new Date().toISOString().slice(0, 10)
            }
            Label { text: "时间（HH:MM:SS）" }
            TextField {
                id: timeField
                Layout.fillWidth: true
                text: "12:00:00"
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Button { text: "取消"; flat: true; onClicked: dateDialog.close() }
                Button {
                    text: "确定"
                    highlighted: true
                    onClicked: {
                        App.setMediaDate(dateDialog.targetIds,
                            dateField.text + "T" + timeField.text)
                        page.exitSelection()
                        dateDialog.close()
                    }
                }
            }
        }
    }

    // 详情弹层
    Popup {
        id: infoSheet
        property string mediaId: ""
        modal: true
        anchors.centerIn: parent
        width: parent.width - 48
        padding: 16
        background: Rectangle { color: Theme.surface; radius: Theme.radiusL }
        function show(id) {
            mediaId = id
            open()
        }
        Column {
            width: parent.width
            Label { text: App.mediaInfo(infoSheet.mediaId); wrapMode: Text.WordWrap; color: Theme.onSurface }
        }
    }
}
