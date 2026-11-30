import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.AppSettings
import QGroundControl.Controls
import QGroundControl.Palette
import QGroundControl.ScreenTools

import XionControl

// Application Settings > ECM Setup: how XionGCS judges the ECM's MAVLink link
// and its detections. These are settings of the GCS only; nothing here is
// sent to the ECM box. Every change is saved and applied straight away.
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

    // A time in seconds. The controller clamps it; the field then shows what was kept.
    component SecondsRow: SettingRow {
        id: secondsRow

        property real value
        signal edited(real seconds)

        QGCTextField {
            Layout.preferredWidth:  _fieldWidth
            text:                   secondsRow.value
            inputMethodHints:       Qt.ImhFormattedNumbersOnly
            validator:              DoubleValidator { bottom: XionEcm.minTime; top: XionEcm.maxTime; decimals: 1; notation: DoubleValidator.StandardNotation }
            onEditingFinished: {
                secondsRow.edited(parseFloat(text))
                text = Qt.binding(function() { return secondsRow.value })
            }
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth:   true
        heading:            qsTr("Link")
        headingDescription: qsTr("The ECM is found by itself on the MAVLink links. Its link is judged by how long ago its last message arrived. Times are in seconds, %1 to %2.").arg(XionEcm.minTime).arg(XionEcm.maxTime)

        SettingRow {
            label: qsTr("Status")

            Rectangle {
                width:  ScreenTools.defaultFontPixelHeight * 0.75
                height: width
                radius: width / 2
                color: {
                    switch (XionEcm.linkState) {
                    case XionEcm.LinkConnected:     return qgcPal.colorGreen
                    case XionEcm.LinkDisconnected:  return qgcPal.colorRed
                    default:                        return qgcPal.colorGrey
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

        SecondsRow {
            label:      qsTr("Reconnecting after no message for (s)")
            value:      XionEcm.reconnectingTime
            onEdited:   (seconds) => { XionEcm.reconnectingTime = seconds }
        }

        SecondsRow {
            label:      qsTr("Disconnected after no message for (s)")
            value:      XionEcm.disconnectedTime
            onEdited:   (seconds) => { XionEcm.disconnectedTime = seconds }
        }

        QGCLabel {
            Layout.fillWidth:   true
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            text:               qsTr("Disconnected is never shorter than Reconnecting: raising Reconnecting above it raises both.")
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth:   true
        heading:            qsTr("Detections and errors")

        QGCCheckBox {
            text:       qsTr("Show detection boxes on the video")
            checked:    XionEcm.showDetections
            onClicked:  XionEcm.showDetections = checked
        }

        SecondsRow {
            label:      qsTr("Remove the boxes after no detections for (s)")
            value:      XionEcm.detectionsStaleTime
            onEdited:   (seconds) => { XionEcm.detectionsStaleTime = seconds }
        }

        SecondsRow {
            label:      qsTr("Show a refused command for (s)")
            value:      XionEcm.errorShownTime
            onEdited:   (seconds) => { XionEcm.errorShownTime = seconds }
        }

        QGCButton {
            text:       qsTr("Restore defaults")
            onClicked:  XionEcm.restoreDefaults()
        }
    }
}
