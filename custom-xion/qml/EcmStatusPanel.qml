import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls
import QGroundControl.Palette
import QGroundControl.ScreenTools

import XionControl

// ECM status box: link, mode, locked target, sub-mode, and the buttons that
// change them. Everything shown comes from ECM_STATUS; the buttons only send
// commands, the display changes when the ECM reports the new state.
Rectangle {
    id:             _root
    width:          content.implicitWidth + _pad * 2
    height:         content.implicitHeight + _pad * 2
    radius:         ScreenTools.defaultFontPixelHeight / 3
    color:          Qt.rgba(qgcPal.window.r, qgcPal.window.g, qgcPal.window.b, 0.92)
    border.color:   qgcPal.groupBorder
    border.width:   1

    readonly property real _pad:        ScreenTools.defaultFontPixelWidth * 1.25
    readonly property bool _connected:  XionEcm.connected
    // Values from a link that has gone quiet for 10 s are not worth showing
    readonly property bool _haveStatus: XionEcm.linkState !== XionEcm.LinkDisconnected
    readonly property int  _mode:       XionEcm.systemMode
    readonly property int  _engage:     XionEcm.engageMode

    function _modeName(mode) {
        switch (mode) {
        case XionEcm.ModeIdle:              return qsTr("Idle")
        case XionEcm.ModeDetection:         return qsTr("Detection")
        case XionEcm.ModeGimbalTracking:    return qsTr("Gimbal Tracking")
        case XionEcm.ModeDroneFollowing:    return qsTr("Drone Following")
        case XionEcm.ModeVisualTracking:    return qsTr("Visual Tracking")
        }
        return qsTr("Unknown (%1)").arg(mode)
    }

    function _engageName(engage) {
        switch (engage) {
        case XionEcm.EngageOff:         return qsTr("Off")
        case XionEcm.EngageRecovery:    return qsTr("Recover")
        case XionEcm.EngageFollow:      return qsTr("Follow")
        }
        return qsTr("Unknown (%1)").arg(engage)
    }

    QGCPalette { id: qgcPal; colorGroupEnabled: true }

    // Swallow clicks so they do not reach the map or video underneath
    MouseArea {
        anchors.fill:   parent
        onWheel:        (wheel) => { wheel.accepted = true }
    }

    component Field: ColumnLayout {
        property string caption
        property string value
        spacing: 0

        QGCLabel {
            text:           caption
            font.pointSize: ScreenTools.smallFontPointSize
            color:          qgcPal.colorGrey
        }
        QGCLabel {
            text:           _haveStatus ? value : "—"
            font.pointSize: ScreenTools.mediumFontPointSize
            font.bold:      true
        }
    }

    component EcmButton: Rectangle {
        id: button

        property string text
        property bool   pressable:      true
        property bool   highlighted:    false   // this is the current state
        property color  highlightColor: qgcPal.buttonHighlight
        property color  highlightText:  qgcPal.buttonHighlightText

        signal clicked()

        Layout.fillWidth:       true
        Layout.preferredHeight: Math.max(ScreenTools.defaultFontPixelHeight * 2.2, ScreenTools.isMobile ? ScreenTools.minTouchPixels : 0)
        implicitWidth:          label.implicitWidth + ScreenTools.defaultFontPixelWidth * 2.5
        radius:                 ScreenTools.buttonBorderRadius
        color:                  highlighted ? highlightColor : (mouse.pressed ? qgcPal.buttonHighlight : qgcPal.button)
        border.color:           qgcPal.buttonBorder
        border.width:           highlighted ? 0 : 1
        opacity:                (pressable || highlighted) ? 1 : 0.4

        QGCLabel {
            id:                 label
            anchors.centerIn:   parent
            text:               button.text
            color:              button.highlighted ? button.highlightText : (mouse.pressed ? qgcPal.buttonHighlightText : qgcPal.buttonText)
        }

        MouseArea {
            id:             mouse
            anchors.fill:   parent
            enabled:        button.pressable
            cursorShape:    Qt.PointingHandCursor
            onClicked:      button.clicked()
        }
    }

    ColumnLayout {
        id:         content
        x:          _pad
        y:          _pad
        spacing:    ScreenTools.defaultFontPixelHeight * 0.5

        RowLayout {
            Layout.fillWidth:   true
            spacing:            ScreenTools.defaultFontPixelWidth

            QGCLabel {
                text:           qsTr("ECM STATUS")
                font.bold:      true
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width:  ScreenTools.defaultFontPixelHeight * 0.75
                height: width
                radius: width / 2
                color: {
                    switch (XionEcm.linkState) {
                    case XionEcm.LinkConnected:     return qgcPal.colorGreen
                    case XionEcm.LinkReconnecting:  return qgcPal.colorGrey
                    default:                        return qgcPal.colorRed
                    }
                }
            }

            QGCLabel {
                text: {
                    switch (XionEcm.linkState) {
                    case XionEcm.LinkConnected:     return qsTr("Connected")
                    case XionEcm.LinkReconnecting:  return qsTr("Reconnecting")
                    default:                        return qsTr("Disconnected")
                    }
                }
            }
        }

        // Avix gimbal link (its own UDP/TCP socket, Application Settings > Avix Gimbal)
        RowLayout {
            Layout.fillWidth:   true
            spacing:            ScreenTools.defaultFontPixelWidth

            QGCLabel {
                text:           qsTr("AVIX GIMBAL")
                font.bold:      true
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width:  ScreenTools.defaultFontPixelHeight * 0.75
                height: width
                radius: width / 2
                color: {
                    switch (XionGimbal.linkState) {
                    case XionGimbal.LinkConnected:      return qgcPal.colorGreen
                    case XionGimbal.LinkDisconnected:   return qgcPal.colorRed
                    default:                            return qgcPal.colorGrey
                    }
                }
            }

            QGCLabel {
                text: {
                    switch (XionGimbal.linkState) {
                    case XionGimbal.LinkConnected:      return qsTr("Connected")
                    case XionGimbal.LinkReconnecting:   return qsTr("Reconnecting")
                    case XionGimbal.LinkDisconnected:   return qsTr("Disconnected")
                    default:                            return qsTr("Disabled")
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth:   true
            spacing:            ScreenTools.defaultFontPixelWidth * 4

            Field {
                caption:    qsTr("Mode")
                value:      _modeName(_mode)
            }
            Field {
                caption:    qsTr("Target ID")
                value:      XionEcm.targetId >= 0 ? XionEcm.targetId : qsTr("None")
            }
            Field {
                caption:    qsTr("Sub-mode")
                value:      _engageName(_engage)
            }
            Item { Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth:   true
            spacing:            ScreenTools.defaultFontPixelWidth * 0.75

            // Main mode: MAV_CMD_USER_1. The current mode's button cannot be pressed.
            EcmButton {
                text:           qsTr("Idle")
                highlighted:    _haveStatus && _mode === XionEcm.ModeIdle
                pressable:      _connected && !highlighted
                onClicked:      XionEcm.setMode(XionEcm.ModeIdle)
            }
            EcmButton {
                text:           qsTr("Detection")
                highlighted:    _haveStatus && _mode === XionEcm.ModeDetection
                pressable:      _connected && !highlighted
                onClicked:      XionEcm.setMode(XionEcm.ModeDetection)
            }
            EcmButton {
                text:           qsTr("Visual Tracking")
                highlighted:    _haveStatus && _mode === XionEcm.ModeVisualTracking
                pressable:      _connected && !highlighted
                onClicked:      XionEcm.setMode(XionEcm.ModeVisualTracking)
            }

            // Sub-mode: MAV_CMD_USER_3. Starting needs a locked target that is being
            // detected; stopping is always allowed.
            EcmButton {
                text:           highlighted ? qsTr("Stop Follow") : qsTr("Start Follow")
                highlighted:    _haveStatus && _engage === XionEcm.EngageFollow
                highlightColor: qgcPal.colorOrange
                highlightText:  "black"
                pressable:      _connected && (highlighted || XionEcm.canEngage)
                onClicked:      XionEcm.setEngage(highlighted ? XionEcm.EngageOff : XionEcm.EngageFollow)
            }
            EcmButton {
                text:           highlighted ? qsTr("Stop Recover") : qsTr("Start Recover")
                highlighted:    _haveStatus && _engage === XionEcm.EngageRecovery
                highlightColor: qgcPal.colorOrange
                highlightText:  "black"
                pressable:      _connected && (highlighted || XionEcm.canEngage)
                onClicked:      XionEcm.setEngage(highlighted ? XionEcm.EngageOff : XionEcm.EngageRecovery)
            }
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               XionEcm.lastError
            color:              qgcPal.warningText
            visible:            text.length > 0
            wrapMode:           Text.WordWrap
        }
    }
}
