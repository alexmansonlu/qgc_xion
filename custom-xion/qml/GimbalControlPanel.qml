import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls
import QGroundControl.Palette
import QGroundControl.ScreenTools

import XionControl

// Avix gimbal buttons, one column: follow aircraft nose (0x31), face front
// (0x33, yaw 0 pitch 0), zoom in, zoom out (0x3A), and four arrows that turn
// the gimbal (0x32).
// Zoom and the arrows act while held and send a stop on release.
// The keyboard arrow keys do the same as the four arrows while this is showing.
Rectangle {
    id:             _root
    width:          content.implicitWidth + _pad * 2
    height:         content.implicitHeight + _pad * 2
    radius:         ScreenTools.defaultFontPixelHeight / 3
    color:          Qt.rgba(qgcPal.window.r, qgcPal.window.g, qgcPal.window.b, 0.92)
    border.color:   qgcPal.groupBorder
    border.width:   1

    readonly property real _pad:    ScreenTools.defaultFontPixelWidth
    readonly property real _cell:   Math.max(ScreenTools.defaultFontPixelHeight * 2.4, ScreenTools.isMobile ? ScreenTools.minTouchPixels : 0)
    readonly property real _gap:    ScreenTools.defaultFontPixelWidth * 0.5
    readonly property bool _usable: XionGimbal.canSend

    QGCPalette { id: qgcPal; colorGroupEnabled: true }

    // Swallow clicks so they do not reach the map or video underneath
    MouseArea {
        anchors.fill:   parent
        onWheel:        (wheel) => { wheel.accepted = true }
    }

    // The window lost the mouse or the link went away mid-press: stop everything
    on_UsableChanged: {
        if (!_usable) {
            XionGimbal.stopMove()
        }
    }

    component GimbalButton: Rectangle {
        id: button

        property string text
        property bool   checked:    false
        property real   fontScale:  1

        signal clicked()
        signal pressStarted()
        signal pressEnded()      // released, or the press was taken away

        implicitWidth:  Math.max(_cell, label.implicitWidth + ScreenTools.defaultFontPixelWidth * 2)
        implicitHeight: _cell
        radius:         ScreenTools.buttonBorderRadius
        color:          (checked || mouse.pressed) ? qgcPal.buttonHighlight : qgcPal.button
        border.color:   qgcPal.buttonBorder
        border.width:   checked ? 0 : 1
        opacity:        _usable ? 1 : 0.4

        QGCLabel {
            id:                 label
            anchors.centerIn:   parent
            text:               button.text
            font.pointSize:     ScreenTools.defaultFontPointSize * button.fontScale
            color:              (button.checked || mouse.pressed) ? qgcPal.buttonHighlightText : qgcPal.buttonText
        }

        MouseArea {
            id:             mouse
            anchors.fill:   parent
            enabled:        _usable
            cursorShape:    Qt.PointingHandCursor

            property bool _down: false

            function _release() {
                if (_down) {
                    _down = false
                    button.pressEnded()
                }
            }

            onPressed:      { _down = true; button.pressStarted() }
            onReleased:     _release()
            onCanceled:     _release()
            onClicked:      button.clicked()
            // Disabled or hidden while held
            onEnabledChanged:   if (!enabled) _release()
            onVisibleChanged:   if (!visible) _release()
        }
    }

    ColumnLayout {
        id:         content
        x:          _pad
        y:          _pad
        spacing:    _gap

        QGCLabel {
            Layout.alignment:   Qt.AlignHCenter
            text:               qsTr("GIMBAL")
            font.bold:          true
            font.pointSize:     ScreenTools.smallFontPointSize
        }

        GimbalButton {
            Layout.fillWidth:   true
            text:               qsTr("Follow Nose")
            checked:            XionGimbal.followNose
            onClicked:          XionGimbal.setFollowNose(!XionGimbal.followNose)
        }
        GimbalButton {
            Layout.fillWidth:   true
            text:               qsTr("Front")
            onClicked:          XionGimbal.faceFront()
        }
        GimbalButton {
            Layout.fillWidth:   true
            text:               qsTr("Zoom +")
            onPressStarted:             XionGimbal.startZoom(1)
            onPressEnded:           XionGimbal.stopZoom()
        }
        GimbalButton {
            Layout.fillWidth:   true
            text:               qsTr("Zoom −")
            onPressStarted:             XionGimbal.startZoom(-1)
            onPressEnded:           XionGimbal.stopZoom()
        }

        GridLayout {
            Layout.alignment:   Qt.AlignHCenter
            Layout.topMargin:   _gap
            columns:            3
            rowSpacing:         _gap
            columnSpacing:      _gap

            Item { implicitWidth: _cell; implicitHeight: _cell }
            GimbalButton { text: "▲"; fontScale: 1.3; onPressStarted: XionGimbal.startMove(0, 1);  onPressEnded: XionGimbal.stopMove() }
            Item { implicitWidth: _cell; implicitHeight: _cell }

            GimbalButton { text: "◀"; fontScale: 1.3; onPressStarted: XionGimbal.startMove(-1, 0); onPressEnded: XionGimbal.stopMove() }
            Item { implicitWidth: _cell; implicitHeight: _cell }
            GimbalButton { text: "▶"; fontScale: 1.3; onPressStarted: XionGimbal.startMove(1, 0);  onPressEnded: XionGimbal.stopMove() }

            Item { implicitWidth: _cell; implicitHeight: _cell }
            GimbalButton { text: "▼"; fontScale: 1.3; onPressStarted: XionGimbal.startMove(0, -1); onPressEnded: XionGimbal.stopMove() }
            Item { implicitWidth: _cell; implicitHeight: _cell }
        }
    }
}
