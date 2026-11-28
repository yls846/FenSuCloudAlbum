import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 相册页面：网格相册卡片 + 新建文件夹
Page {
    id: page
    background: Rectangle { color: Theme.background }

    // 顶部栏
    header: Rectangle {
        height: 56
        color: Theme.surface
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 8
            Label {
                text: "相册"
                font.pixelSize: 22
                font.bold: true
                color: Theme.onSurface
                Layout.fillWidth: true
            }
            ToolButton {
                width: 44
                height: 44
                icon.source: Icons.refresh()
                onClicked: App.refreshAlbums()
            }
            ToolButton {
                width: 44
                height: 44
                icon.source: Icons.settings()
                onClicked: App.openSettings()
            }
        }
    }

    // 同步状态提示条
    Rectangle {
        id: syncBar
        anchors.top: parent.top
        width: parent.width
        height: 28
        color: Theme.primaryContainer
        visible: App.syncStatusText !== ""
        Label {
            anchors.centerIn: parent
            text: App.syncStatusText
            font.pixelSize: 12
            color: Theme.onPrimaryContainer
        }
    }

    GridView {
        id: grid
        anchors.top: syncBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        anchors.topMargin: 12
        cellWidth: grid.width / 2 - 6
        cellHeight: cellWidth * 0.75 + 52
        clip: true

        model: App.albums
        delegate: AlbumCard {
            width: grid.cellWidth - 6
            height: grid.cellHeight - 8
            albumId: modelData.id
            albumName: modelData.name
            coverPath: modelData.coverPath
            mediaCount: modelData.mediaCount
            countLabel: modelData.countLabel
            onClicked: App.openAlbum(modelData.id)
        }

        // 新建相册浮动按钮
        RoundButton {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 20
            radius: 28
            width: 56
            height: 56
            icon.source: Icons.create()
            icon.color: Theme.onPrimary
            background: Rectangle {
                color: Theme.accent
                radius: 28
            }
            onClicked: {
                inputDialog.openForCreate()
            }
        }
    }

    EmptyState {
        anchors.fill: parent
        visible: App.albums.length === 0
        iconSource: Icons.emptyAlbum()
        text: "还没有相册"
        hint: "点击右下角 + 新建相册"
    }

    // 新建相册对话框
    Dialog {
        id: inputDialog
        anchors.centerIn: parent
        width: parent.width - 48
        modal: true
        title: "新建相册"
        property bool createMode: true

        function openForCreate() {
            createMode = true
            nameField.text = ""
            open()
        }

        ColumnLayout {
            width: parent.width
            spacing: 12
            TextField {
                id: nameField
                Layout.fillWidth: true
                placeholderText: "相册名称"
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Button {
                    text: "取消"
                    flat: true
                    onClicked: inputDialog.close()
                }
                Button {
                    text: "创建"
                    highlighted: true
                    onClicked: {
                        App.createAlbum(nameField.text)
                        inputDialog.close()
                    }
                }
            }
        }
    }
}
