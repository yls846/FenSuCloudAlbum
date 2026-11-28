import QtQuick

// 可缩放图片：双指缩放 + 双击缩放 + 拖动
Item {
    id: root
    property alias source: image.source
    property bool interactive: true
    signal singleTapped()

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: imageContainer.width
        contentHeight: imageContainer.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Item {
            id: imageContainer
            width: Math.max(flick.width, image.width * image.scale)
            height: Math.max(flick.height, image.height * image.scale)

            Image {
                id: image
                property real scale: 1.0
                anchors.centerIn: parent
                width: root.width * image.scale
                height: root.height * image.scale
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                sourceSize.width: 2048
            }
        }
    }

    PinchArea {
        anchors.fill: parent
        enabled: root.interactive
        property real lastScale: 1.0
        onPinchStarted: lastScale = image.scale
        onPinchUpdated: function(pinch) {
            image.scale = Math.max(1.0, Math.min(8.0, lastScale * pinch.scale))
        }
    }

    // 双击缩放；单击反馈给外部
    TapHandler {
        enabled: root.interactive
        onDoubleTapped: image.scale = image.scale > 1.0 ? 1.0 : 2.5
        onSingleTapped: root.singleTapped()
        gesturePolicy: TapHandler.ReleaseWithinBounds
    }
}
