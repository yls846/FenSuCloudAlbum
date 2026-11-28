import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 设置页：WebDAV 连接配置、相机备份、缓存、主题、关于
Page {
    id: page
    background: Rectangle { color: Theme.background }

    header: Rectangle {
        height: 56
        color: Theme.surface
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 4
            ToolButton {
                icon.source: Icons.back()
                onClicked: App.closeSettings()
            }
            Label {
                text: "设置"
                font.pixelSize: 20
                font.bold: true
                color: Theme.onSurface
                Layout.fillWidth: true
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: page.width
            spacing: 4

            // ---- WebDAV 连接 ----
            Label {
                text: "WebDAV 服务器"
                font.pixelSize: 13
                color: Theme.onSurfaceVariant
                padding: 12
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                color: Theme.surface
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8
                    TextField {
                        id: urlField
                        Layout.fillWidth: true
                        placeholderText: "https://dav.example.com/dav/"
                        text: App.setting("webdav_url_display", "")
                    }
                    TextField {
                        id: userField
                        Layout.fillWidth: true
                        placeholderText: "用户名"
                        text: App.setting("webdav_user_display", "")
                    }
                    TextField {
                        id: passField
                        Layout.fillWidth: true
                        placeholderText: "密码 / Token"
                        echoMode: TextInput.Password
                    }
                    RowLayout {
                        Switch {
                            id: insecureSwitch
                            text: "允许不安全 TLS"
                            checked: App.setting("webdav_insecure", "0") === "1"
                        }
                    }
                    RowLayout {
                        Button {
                            text: "测试连接"
                            onClicked: App.testConnection(urlField.text, userField.text, passField.text, insecureSwitch.checked)
                        }
                        Button {
                            text: "保存"
                            highlighted: true
                            onClicked: {
                                App.saveConnection(urlField.text, userField.text, passField.text, insecureSwitch.checked)
                                App.setSetting("webdav_url_display", urlField.text)
                                App.setSetting("webdav_user_display", userField.text)
                                App.setSetting("webdav_insecure", insecureSwitch.checked ? "1" : "0")
                            }
                        }
                        Label {
                            text: App.serverConnected ? "已连接" : (App.hasConfig ? "已配置" : "未配置")
                            color: App.serverConnected ? "green" : Theme.onSurfaceVariant
                        }
                    }
                    Label {
                        text: "连接结果会在此显示"
                        color: Theme.onSurfaceVariant
                        font.pixelSize: 12
                    }
                }
            }

            // ---- 相机备份 ----
            Label {
                text: "相机备份"
                font.pixelSize: 13
                color: Theme.onSurfaceVariant
                padding: 12
            }
            Rectangle {
                Layout.fillWidth: true
                color: Theme.surface
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    RowLayout {
                        Label { text: "自动备份"; Layout.fillWidth: true }
                        Switch {
                            id: autoBackupSwitch
                            checked: App.setting("backup_enabled", "0") === "1"
                            onCheckedChanged: App.setSetting("backup_enabled", checked ? "1" : "0")
                        }
                    }
                    Label {
                        text: "相机目录：" + App.cameraDir()
                        font.pixelSize: 12
                        color: Theme.onSurfaceVariant
                    }
                    Label {
                        text: "图片目录：" + App.picturesDir()
                        font.pixelSize: 12
                        color: Theme.onSurfaceVariant
                    }
                    Label {
                        text: "截图目录：" + App.screenshotsDir()
                        font.pixelSize: 12
                        color: Theme.onSurfaceVariant
                    }
                }
            }

            // ---- 同步控制 ----
            Label {
                text: "同步"
                font.pixelSize: 13
                color: Theme.onSurfaceVariant
                padding: 12
            }
            Rectangle {
                Layout.fillWidth: true
                color: Theme.surface
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    RowLayout {
                        Button { text: "同步全部"; onClicked: App.syncAll() }
                        Button { text: "暂停"; onClicked: App.pauseSync() }
                        Button { text: "继续"; onClicked: App.resumeSync() }
                        Button { text: "重试失败"; onClicked: App.retryFailed() }
                    }
                    Label {
                        text: App.syncStatusText
                        color: Theme.onSurfaceVariant
                        font.pixelSize: 12
                    }
                }
            }

            // ---- 缓存 ----
            Label {
                text: "存储"
                font.pixelSize: 13
                color: Theme.onSurfaceVariant
                padding: 12
            }
            Rectangle {
                Layout.fillWidth: true
                color: Theme.surface
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    RowLayout {
                        Label {
                            text: "缓存占用：" + App.formatBytes(App.cacheSize())
                            Layout.fillWidth: true
                        }
                        Button {
                            text: "清理缓存"
                            onClicked: App.clearCache()
                        }
                    }
                    Label {
                        text: "数据目录：" + App.appDataDir()
                        font.pixelSize: 11
                        color: Theme.onSurfaceVariant
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }
            }

            // ---- 主题 ----
            Label {
                text: "外观"
                font.pixelSize: 13
                color: Theme.onSurfaceVariant
                padding: 12
            }
            Rectangle {
                Layout.fillWidth: true
                color: Theme.surface
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    Label { text: "深色模式"; Layout.fillWidth: true }
                    Switch {
                        id: darkSwitch
                        checked: App.isDarkTheme()
                        onCheckedChanged: App.setDarkTheme(checked)
                    }
                }
            }

            // ---- 关于 ----
            Label {
                text: "FenSu Cloud Album D版（第一版）\nAndroid 优先 · WebDAV 云相册\n版本 0.1.0"
                font.pixelSize: 12
                color: Theme.onSurfaceVariant
                padding: 16
                horizontalAlignment: Text.AlignHCenter
                Layout.fillWidth: true
            }
        }
    }
}
