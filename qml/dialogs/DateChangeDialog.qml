import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FenSuCloudAlbum

// 修改日期和时间对话框（滚轮选择）
Dialog {
    id: dlg
    property var mediaIds: []
    signal submitted(string isoDateTime)

    modal: true
    anchors.centerIn: parent
    width: parent.width - 32
    title: "修改日期和时间"

    ColumnLayout {
        width: parent.width
        spacing: 8

        RowLayout {
            // 年 月 日
            Tumbler {
                id: yearT
                Layout.preferredWidth: 90
                model: {
                    const years = []
                    const now = new Date()
                    for (let y = now.getFullYear() - 50; y <= now.getFullYear() + 1; ++y)
                        years.push(y)
                    return years
                }
                currentIndex: 50
            }
            Tumbler {
                id: monthT
                Layout.preferredWidth: 60
                model: 12
                currentIndex: new Date().getMonth()
            }
            Tumbler {
                id: dayT
                Layout.preferredWidth: 60
                model: 31
                currentIndex: new Date().getDate() - 1
            }
        }
        RowLayout {
            Tumbler {
                id: hourT
                Layout.preferredWidth: 60
                model: 24
                currentIndex: new Date().getHours()
            }
            Tumbler {
                id: minT
                Layout.preferredWidth: 60
                model: 60
                currentIndex: new Date().getMinutes()
            }
            Tumbler {
                id: secT
                Layout.preferredWidth: 60
                model: 60
                currentIndex: new Date().getSeconds()
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Button {
                text: "取消"
                flat: true
                onClicked: dlg.close()
            }
            Button {
                text: "确定"
                highlighted: true
                onClicked: submit()
            }
        }
    }

    function pad(n) { return n < 10 ? "0" + n : "" + n }

    function submit() {
        const iso = yearT.currentIndex + 0 === 0 ? "" :
            "" + yearT.model[yearT.currentIndex] + "-" + pad(monthT.currentIndex + 1) + "-" + pad(dayT.currentIndex + 1)
            + "T" + pad(hourT.currentIndex) + ":" + pad(minT.currentIndex) + ":" + pad(secT.currentIndex)
        dlg.submitted(iso)
        dlg.close()
    }
}
