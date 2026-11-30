import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.AppSettings
import QGroundControl.Controls
import QGroundControl.Palette
import QGroundControl.ScreenTools

import XionControl

// Application Settings > Avix Gimbal: the gimbal's own UDP/TCP link.
// Every change is saved and applied straight away (the link reopens).
SettingsPage {
    readonly property real _fieldWidth: ScreenTools.defaultFontPixelWidth * 24

    QGCPalette { id: qgcPal; colorGroupEnabled: true }

    component SettingRow: RowLayout {
        property alias label: rowLabel.text
        Layout.fillWidth:   true
        spacing:            ScreenTools.defaultFontPixelWidth * 2

        QGCLabel {
            id:                 rowLabel
            Layout.fillWidth:   true
        }
    }

    // One value of the heartbeat; a dash while none is arriving
    component ValueRow: SettingRow {
        property string value
        QGCLabel { text: XionGimbal.heartbeatAlive ? value : "—" }
    }

    SettingsGroupLayout {
        Layout.fillWidth:   true
        heading:            qsTr("Connection")
        headingDescription: qsTr("XionGCS connects by itself and tries again every 5 seconds until it is disabled here. Over UDP it sends a keepalive every second (a version request, 0xF2), so the ECM's relay to the gimbal (port 1048) knows where to send the gimbal's status.")

        QGCCheckBox {
            text:       qsTr("Enable gimbal connection")
            checked:    XionGimbal.enabled
            onClicked:  XionGimbal.enabled = checked
        }

        SettingRow {
            label:      qsTr("Protocol")
            enabled:    XionGimbal.enabled

            QGCComboBox {
                Layout.preferredWidth:  _fieldWidth
                model:                  [ qsTr("UDP"), qsTr("TCP") ]
                currentIndex:           XionGimbal.transport === XionGimbal.TransportTcp ? 1 : 0
                onActivated: (index) => { XionGimbal.transport = index === 1 ? XionGimbal.TransportTcp : XionGimbal.TransportUdp }
            }
        }

        SettingRow {
            label:      qsTr("IP address")
            enabled:    XionGimbal.enabled

            QGCTextField {
                Layout.preferredWidth:  _fieldWidth
                text:                   XionGimbal.host
                inputMethodHints:       Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                onEditingFinished: {
                    XionGimbal.host = text
                    text = Qt.binding(function() { return XionGimbal.host })
                }
            }
        }

        SettingRow {
            label:      qsTr("Port")
            enabled:    XionGimbal.enabled

            QGCTextField {
                Layout.preferredWidth:  _fieldWidth
                text:                   XionGimbal.port
                inputMethodHints:       Qt.ImhDigitsOnly
                validator:              IntValidator { bottom: 1; top: 65535 }
                onEditingFinished: {
                    XionGimbal.port = parseInt(text)
                    text = Qt.binding(function() { return XionGimbal.port })
                }
            }
        }

        SettingRow {
            label: qsTr("Status")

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
    }

    SettingsGroupLayout {
        Layout.fillWidth:   true
        heading:            qsTr("Heartbeat (gimbal status 0xF0)")
        headingDescription: qsTr("The status message the gimbal sends about 10 times a second. Over UDP it is what decides Connected.")

        SettingRow {
            label: qsTr("Heartbeat")
            QGCLabel {
                text:   XionGimbal.heartbeatAlive ? qsTr("Receiving, %1 Hz").arg(XionGimbal.heartbeatRate.toFixed(1)) : qsTr("None")
                color:  XionGimbal.heartbeatAlive ? qgcPal.colorGreen : qgcPal.text
            }
        }
        ValueRow { label: qsTr("Roll");                     value: qsTr("%1°").arg(XionGimbal.roll.toFixed(1)) }
        ValueRow { label: qsTr("Pitch");                    value: qsTr("%1°").arg(XionGimbal.pitch.toFixed(1)) }
        ValueRow { label: qsTr("Yaw");                      value: qsTr("%1°").arg(XionGimbal.yaw.toFixed(1)) }
        ValueRow { label: qsTr("Visible light zoom");       value: qsTr("%1x").arg(XionGimbal.zoom.toFixed(1)) }
        ValueRow { label: qsTr("Thermal zoom");             value: qsTr("%1x").arg(XionGimbal.thermalZoom.toFixed(1)) }
        ValueRow { label: qsTr("Target distance");          value: qsTr("%1 m").arg(XionGimbal.targetDistance.toFixed(1)) }
        ValueRow { label: qsTr("Target altitude");          value: qsTr("%1 m").arg(XionGimbal.targetAltitude.toFixed(1)) }
        ValueRow { label: qsTr("Target latitude");          value: XionGimbal.targetLatitude.toFixed(7) }
        ValueRow { label: qsTr("Target longitude");         value: XionGimbal.targetLongitude.toFixed(7) }
        ValueRow { label: qsTr("Data reception frequency"); value: qsTr("%1 Hz").arg(XionGimbal.receiveRate) }
        ValueRow { label: qsTr("IMU calibration");          value: (XionGimbal.statusFlags & 1) ? qsTr("Normal") : qsTr("Fault") }
        ValueRow { label: qsTr("Pitch axis");               value: (XionGimbal.statusFlags & 2) ? qsTr("Normal") : qsTr("Fault") }
        ValueRow { label: qsTr("Roll axis");                value: (XionGimbal.statusFlags & 4) ? qsTr("Normal") : qsTr("Fault") }
        ValueRow { label: qsTr("Yaw axis");                 value: (XionGimbal.statusFlags & 8) ? qsTr("Normal") : qsTr("Fault") }
        ValueRow { label: qsTr("Mode");                     value: (XionGimbal.statusFlags & 0x10) ? qsTr("Follow aircraft nose") : qsTr("Free") }
        ValueRow { label: qsTr("Ranging");                  value: XionGimbal.rangingOk ? qsTr("Successful") : qsTr("No ranging") }
    }

    SettingsGroupLayout {
        Layout.fillWidth:   true
        heading:            qsTr("Control")

        SettingRow {
            label: qsTr("Arrow button and arrow key speed (deg/s, 1-100)")

            QGCTextField {
                Layout.preferredWidth:  _fieldWidth
                text:                   XionGimbal.speed
                inputMethodHints:       Qt.ImhFormattedNumbersOnly
                validator:              DoubleValidator { bottom: 1; top: 100; decimals: 1; notation: DoubleValidator.StandardNotation }
                onEditingFinished: {
                    XionGimbal.speed = parseFloat(text)
                    text = Qt.binding(function() { return XionGimbal.speed })
                }
            }
        }

        QGCButton {
            text:       qsTr("Restore defaults")
            onClicked:  XionGimbal.restoreDefaults()
        }
    }
}
