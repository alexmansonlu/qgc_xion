import QtQuick

import QGroundControl
import QGroundControl.Controls
import QGroundControl.Palette
import QGroundControl.ScreenTools

import XionControl

// Drawn inside the video view (loaded by FlyViewVideo.qml through
// QGCFlyViewOptions.videoOverlayUrl), so it follows the video between
// picture-in-picture, expanded and its own window.
//   - ECM detection boxes (ECM_OBJECT_DETECTIONS)
//   - double click a box: lock that target (MAV_CMD_USER_2, p1 = track id)
//   - click empty video while a target is locked: clear it (p1 = -1)
//   - "Draw Box" armed: drag the area to track (MAV_CMD_CAMERA_TRACK_RECTANGLE)
// Mouse handling is only active while the video is expanded.
Item {
    id: _root

    // Given by the Loader in FlyViewVideo.qml
    property var  videoItem:    parent ? parent.videoItem : null
    property bool videoIsFull:  parent ? parent.videoIsFull : false

    // Where the picture is inside this item. The picture keeps the stream's
    // aspect ratio, so it can be narrower or shorter than the item (black bars)
    // or, in the cropping fit modes, larger. Box coordinates are 0-1 of the picture.
    readonly property real _videoWidth:     videoItem ? videoItem.getWidth() : width
    readonly property real _videoHeight:    videoItem ? videoItem.getHeight() : height
    readonly property real _videoX:         (width - _videoWidth) / 2
    readonly property real _videoY:         (height - _videoHeight) / 2

    readonly property var  _detections:     XionEcm.detections
    readonly property bool _showBoxes:      XionEcm.showDetections && XionEcm.linkState !== XionEcm.LinkDisconnected
    readonly property bool _drawArmed:      XionEcm.drawBoxArmed && videoIsFull

    readonly property color _boxColor:      "#16A751"   // Xion green
    readonly property color _targetColor:   "#F28C28"   // Xion orange: the locked target

    function _className(classId) {
        switch (classId) {
        case 0:     return qsTr("person")
        case 2:     return qsTr("car")
        case 8:     return qsTr("boat")
        case 255:   return ""
        }
        return qsTr("class %1").arg(classId)
    }

    /// The detection under a point of this item, or null. Smallest box wins when they overlap.
    function _boxAt(px, py) {
        var slop = ScreenTools.defaultFontPixelWidth    // boxes can be tiny: be forgiving
        var nx = (px - _videoX) / _videoWidth
        var ny = (py - _videoY) / _videoHeight
        var sx = slop / _videoWidth
        var sy = slop / _videoHeight
        var best = null
        for (var i = 0; i < _detections.length; i++) {
            var d = _detections[i]
            if (nx >= d.x - sx && nx <= d.x + d.w + sx && ny >= d.y - sy && ny <= d.y + d.h + sy) {
                if (best === null || d.w * d.h < best.w * best.h) {
                    best = d
                }
            }
        }
        return best
    }

    Repeater {
        model: 20   // ECM_OBJECT_DETECTIONS carries at most 20 boxes

        Rectangle {
            readonly property var  det:         index < _detections.length ? _detections[index] : null
            readonly property bool isTarget:    det ? det.isTarget : false

            visible:        _showBoxes && det !== null
            x:              det ? _videoX + det.x * _videoWidth : 0
            y:              det ? _videoY + det.y * _videoHeight : 0
            width:          det ? det.w * _videoWidth : 0
            height:         det ? det.h * _videoHeight : 0
            z:              isTarget ? 1 : 0
            color:          "transparent"
            border.color:   isTarget ? _targetColor : _boxColor
            border.width:   isTarget ? 3 : 2

            Rectangle {
                anchors.left:       parent.left
                anchors.bottom:     parent.top
                width:              boxLabel.implicitWidth + ScreenTools.defaultFontPixelWidth
                height:             boxLabel.implicitHeight
                color:              parent.border.color
                // Too cramped to read in the picture-in-picture
                visible:            videoIsFull

                QGCLabel {
                    id:                 boxLabel
                    anchors.centerIn:   parent
                    font.pointSize:     ScreenTools.smallFontPointSize
                    color:              "black"
                    text: {
                        if (!det) {
                            return ""
                        }
                        var parts = []
                        if (det.trackId >= 0) {
                            parts.push("#" + det.trackId)
                        }
                        var name = _className(det.classId)
                        if (name.length > 0) {
                            parts.push(name)
                        }
                        if (det.classId !== 255) {
                            parts.push(det.confidence + "%")
                        }
                        return parts.join(" ")
                    }
                }
            }
        }
    }

    // The box being dragged for visual tracking
    Rectangle {
        id:             dragBox
        visible:        mouseArea.dragging
        x:              Math.min(mouseArea.startX, mouseArea.endX)
        y:              Math.min(mouseArea.startY, mouseArea.endY)
        width:          Math.abs(mouseArea.endX - mouseArea.startX)
        height:         Math.abs(mouseArea.endY - mouseArea.startY)
        z:              2
        color:          Qt.rgba(_targetColor.r, _targetColor.g, _targetColor.b, 0.2)
        border.color:   _targetColor
        border.width:   2
    }

    Rectangle {
        anchors.horizontalCenter:   parent.horizontalCenter
        anchors.top:                parent.top
        anchors.topMargin:          ScreenTools.defaultFontPixelHeight
        width:                      hintLabel.implicitWidth + ScreenTools.defaultFontPixelWidth * 3
        height:                     hintLabel.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.75
        radius:                     height / 2
        color:                      Qt.rgba(0, 0, 0, 0.7)
        visible:                    _drawArmed
        z:                          3

        QGCLabel {
            id:                 hintLabel
            anchors.centerIn:   parent
            color:              "white"
            text:               qsTr("Drag a box around the area to track")
        }
    }

    MouseArea {
        id:             mouseArea
        anchors.fill:   parent
        // Only takes the mouse from the stock video handling when there is
        // something of ours to interact with.
        enabled:        videoIsFull && (_drawArmed || _showBoxes)
        cursorShape:    _drawArmed ? Qt.CrossCursor : Qt.ArrowCursor

        property bool dragging: false
        property real startX:   0
        property real startY:   0
        property real endX:     0
        property real endY:     0

        // Keep the drag inside the picture
        function _clampX(px) { return Math.max(Math.max(_videoX, 0), Math.min(px, Math.min(_videoX + _videoWidth, width))) }
        function _clampY(py) { return Math.max(Math.max(_videoY, 0), Math.min(py, Math.min(_videoY + _videoHeight, height))) }

        onPressed: (mouse) => {
            if (_drawArmed) {
                startX = endX = _clampX(mouse.x)
                startY = endY = _clampY(mouse.y)
                dragging = true
            }
        }

        onPositionChanged: (mouse) => {
            if (dragging) {
                endX = _clampX(mouse.x)
                endY = _clampY(mouse.y)
            }
        }

        onReleased: {
            if (!dragging) {
                return
            }
            dragging = false
            // A tap or a sliver is not a box: stay armed and let the user try again
            var minSize = ScreenTools.defaultFontPixelWidth
            if (dragBox.width < minSize || dragBox.height < minSize) {
                return
            }
            XionEcm.trackRectangle((dragBox.x - _videoX) / _videoWidth,
                                   (dragBox.y - _videoY) / _videoHeight,
                                   (dragBox.x + dragBox.width - _videoX) / _videoWidth,
                                   (dragBox.y + dragBox.height - _videoY) / _videoHeight)
            XionEcm.drawBoxArmed = false
        }

        onCanceled: dragging = false

        onClicked: (mouse) => {
            if (_drawArmed || !_showBoxes) {
                return
            }
            // Wait out the double-click interval: a double click on empty video
            // toggles full screen and must not clear the target on the way.
            if (XionEcm.targetId >= 0 && _boxAt(mouse.x, mouse.y) === null) {
                clearTargetTimer.restart()
            }
        }

        onDoubleClicked: (mouse) => {
            clearTargetTimer.stop()
            if (_drawArmed) {
                return
            }
            var box = _showBoxes ? _boxAt(mouse.x, mouse.y) : null
            if (box === null) {
                QGroundControl.videoManager.fullScreen = !QGroundControl.videoManager.fullScreen
            } else if (box.trackId >= 0) {
                XionEcm.setTarget(box.trackId)
            }
        }

        Timer {
            id:             clearTargetTimer
            interval:       Qt.styleHints.mouseDoubleClickInterval
            onTriggered:    XionEcm.setTarget(-1)
        }
    }
}
