import QtQuick

import QGroundControl
import QGroundControl.Controls
import QGroundControl.Palette
import QGroundControl.ScreenTools

import XionControl

// Xion additions drawn over the whole fly view (loaded by FlyView.qml through
// QGCFlyViewOptions.overlayUrl). Unlike the widget layer this stays visible
// when the video is full screen.
//   - ECM status box, bottom left
//   - the video's own buttons, at the top left of the video wherever it is
//     (picture-in-picture or expanded): show/hide detection boxes, draw a
//     tracking box, show/hide the gimbal buttons
//   - Avix gimbal buttons, a column at the right edge above the
//     picture-in-picture. While they are showing, the keyboard arrows turn
//     the gimbal too (handled in AvixGimbalController).
Item {
    id: _root

    // Given by the Loader in FlyView.qml
    property var pipView:           parent ? parent.pipView : null
    property var videoControl:      parent ? parent.videoControl : null
    property var parentToolInsets:  parent ? parent.parentToolInsets : null

    // Space this overlay takes at the bottom left, for the fly view's layout
    property real leftEdgeBottomInset: ecmPanel.width + _margin
    property real bottomEdgeLeftInset: ecmPanel.height + _margin

    readonly property real _margin:         ScreenTools.defaultFontPixelWidth * 0.75
    readonly property bool _hasVideo:       QGroundControl.videoManager.hasVideo && videoControl
    readonly property var  _videoState:     videoControl ? videoControl.pipState : null
    readonly property bool _videoIsFull:    _hasVideo && _videoState.state === _videoState.fullState
    readonly property bool _videoIsPip:     _hasVideo && _videoState.state === _videoState.pipState
                                                && pipView && pipView.visible && pipView._isExpanded

    QGCPalette { id: qgcPal; colorGroupEnabled: true }

    EcmStatusPanel {
        id:                 ecmPanel
        anchors.left:       parent.left
        anchors.bottom:     parent.bottom
        anchors.margins:    _margin
    }

    component VideoButton: Rectangle {
        id: button

        property string text
        property bool   checked:    false
        property bool   pressable:  true

        signal clicked()

        width:          label.implicitWidth + ScreenTools.defaultFontPixelWidth * 2
        height:         Math.max(ScreenTools.defaultFontPixelHeight * 1.8, ScreenTools.isMobile ? ScreenTools.minTouchPixels : 0)
        radius:         ScreenTools.buttonBorderRadius
        color:          checked ? qgcPal.buttonHighlight : Qt.rgba(0, 0, 0, 0.65)
        border.color:   checked ? qgcPal.buttonHighlight : Qt.rgba(1, 1, 1, 0.35)
        border.width:   1
        opacity:        pressable ? 1 : 0.45

        QGCLabel {
            id:                 label
            anchors.centerIn:   parent
            text:               button.text
            color:              "white"
        }

        MouseArea {
            anchors.fill:   parent
            enabled:        button.pressable
            cursorShape:    Qt.PointingHandCursor
            onClicked:      button.clicked()
        }
    }

    Row {
        id:         videoTools
        spacing:    _margin
        visible:    _videoIsFull || _videoIsPip
        // Expanded video: top left of the view, beside the tool strip.
        // Picture-in-picture: its top left corner, beside its resize handle.
        x:          _videoIsFull ? (parentToolInsets ? parentToolInsets.leftEdgeTopInset : 0) + _margin
                                 : (pipView ? pipView.x + ScreenTools.defaultFontPixelHeight * 2.5 : 0)
        y:          _videoIsFull ? _margin : (pipView ? pipView.y + _margin : 0)

        VideoButton {
            text:       qsTr("Boxes")
            checked:    XionEcm.showDetections
            onClicked:  XionEcm.showDetections = !XionEcm.showDetections
        }

        // Visual tracking only: the next drag on the expanded video draws the
        // area to track (MAV_CMD_CAMERA_TRACK_RECTANGLE).
        VideoButton {
            text:       XionEcm.drawBoxArmed ? qsTr("Cancel Box") : qsTr("Draw Box")
            checked:    XionEcm.drawBoxArmed
            pressable:  _videoIsFull && XionEcm.connected && XionEcm.systemMode === XionEcm.ModeVisualTracking
            onClicked:  XionEcm.drawBoxArmed = !XionEcm.drawBoxArmed
        }

        VideoButton {
            text:       qsTr("Gimbal")
            checked:    XionGimbal.showControls
            onClicked:  XionGimbal.showControls = !XionGimbal.showControls
        }
    }

    // Right edge, sitting on top of the picture-in-picture (bottom right)
    GimbalControlPanel {
        id:                     gimbalPanel
        visible:                XionGimbal.showControls && (_videoIsFull || _videoIsPip)
        anchors.right:          parent.right
        anchors.rightMargin:    _margin
        y:                      Math.max(_margin, ((pipView && pipView.visible) ? pipView.y : parent.height) - height - _margin)
    }

    // Keyboard arrows: only while the buttons can really be seen. "visible" is false in
    // the plan view; Application Settings and the other tools cover the fly view instead.
    Binding {
        target:     XionGimbal
        property:   "keyboardControl"
        value:      gimbalPanel.visible && !mainWindow.toolDrawerVisible
    }
    Component.onDestruction: XionGimbal.keyboardControl = false
}
