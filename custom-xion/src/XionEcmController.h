#pragma once

#include <QtCore/QElapsedTimer>
#include <QtCore/QLoggingCategory>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtCore/QVariantList>

#include <memory>

#include "MAVLinkLib.h"

class LinkInterface;

Q_DECLARE_LOGGING_CATEGORY(XionEcmLog)

/// Talks to the Xion ECM over MAVLink (dialect custom-xion/mavlink/xion.xml).
///
/// Receives  ECM_STATUS (45001)             mode, locked target, engage mode
///           ECM_OBJECT_DETECTIONS (45000)  boxes to draw on the video
/// Sends     MAV_CMD_USER_1 (31010)  p1 = system mode 0-4
///           MAV_CMD_USER_2 (31011)  p1 = target track id, -1 = clear
///           MAV_CMD_USER_3 (31012)  p1 = engage: 0 off, 1 recover, 2 follow
///           MAV_CMD_CAMERA_TRACK_RECTANGLE (2005)  p1-p4 = box corners, 0-1
///
/// The ECM is whichever system/component sends ECM_STATUS; commands go back to
/// that address on the link it was last heard on. It does not have to be a
/// vehicle QGC knows about, so this listens to MAVLinkProtocol directly.
///
/// QML: import XionControl, singleton "XionEcm".
class XionEcmController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(LinkState    linkState       READ linkState      NOTIFY linkStateChanged)
    Q_PROPERTY(bool         connected       READ connected      NOTIFY linkStateChanged)
    Q_PROPERTY(int          systemMode      READ systemMode     NOTIFY statusChanged)
    Q_PROPERTY(int          targetId        READ targetId       NOTIFY statusChanged)
    Q_PROPERTY(int          engageMode      READ engageMode     NOTIFY statusChanged)
    Q_PROPERTY(int          tracker         READ tracker        NOTIFY statusChanged)
    Q_PROPERTY(QVariantList detections      READ detections     NOTIFY detectionsChanged)
    Q_PROPERTY(bool         targetVisible   READ targetVisible  NOTIFY targetVisibleChanged)
    Q_PROPERTY(bool         canEngage       READ canEngage      NOTIFY canEngageChanged)
    Q_PROPERTY(bool         showDetections  READ showDetections WRITE setShowDetections NOTIFY showDetectionsChanged)
    Q_PROPERTY(bool         drawBoxArmed    READ drawBoxArmed   WRITE setDrawBoxArmed   NOTIFY drawBoxArmedChanged)
    Q_PROPERTY(QString      lastError       READ lastError      NOTIFY lastErrorChanged)
    // Application Settings > ECM Setup. Seconds.
    Q_PROPERTY(double       reconnectingTime    READ reconnectingTime   WRITE setReconnectingTime   NOTIFY reconnectingTimeChanged)
    Q_PROPERTY(double       disconnectedTime    READ disconnectedTime   WRITE setDisconnectedTime   NOTIFY disconnectedTimeChanged)
    Q_PROPERTY(double       detectionsStaleTime READ detectionsStaleTime WRITE setDetectionsStaleTime NOTIFY detectionsStaleTimeChanged)
    Q_PROPERTY(double       errorShownTime      READ errorShownTime     WRITE setErrorShownTime     NOTIFY errorShownTimeChanged)
    Q_PROPERTY(double       minTime             READ minTime            CONSTANT)
    Q_PROPERTY(double       maxTime             READ maxTime            CONSTANT)

public:
    /// Link to the ECM, judged by the age of its last message
    enum LinkState {
        LinkDisconnected = 0,   ///< nothing for disconnectedTime (10 s), or never heard
        LinkConnected,          ///< receiving
        LinkReconnecting,       ///< nothing for reconnectingTime (1 s)
    };
    Q_ENUM(LinkState)

    /// ECM_MODE in xion.xml
    enum Mode {
        ModeIdle            = ECM_MODE_IDLE,
        ModeDetection       = ECM_MODE_DETECTION,
        ModeGimbalTracking  = ECM_MODE_GIMBAL_TRACKING,  ///< obsolete
        ModeDroneFollowing  = ECM_MODE_DRONE_FOLLOWING,  ///< obsolete
        ModeVisualTracking  = ECM_MODE_VISUAL_TRACKING,
    };
    Q_ENUM(Mode)

    /// ECM_ENGAGE in xion.xml
    enum Engage {
        EngageOff       = ECM_ENGAGE_OFF,
        EngageRecovery  = ECM_ENGAGE_RECOVERY,
        EngageFollow    = ECM_ENGAGE_FOLLOW,
    };
    Q_ENUM(Engage)

    explicit XionEcmController(QObject *parent = nullptr);
    ~XionEcmController();

    static XionEcmController *instance();

    /// Starts listening for MAVLink. Call once the application is up.
    void init();

    LinkState linkState() const { return _linkState; }
    bool connected() const { return _linkState == LinkConnected; }
    int systemMode() const { return _systemMode; }
    int targetId() const { return _targetId; }
    int engageMode() const { return _engageMode; }
    int tracker() const { return _tracker; }
    /// One map per box: trackId, classId, confidence, isTarget and x, y, w, h as 0-1 of the camera frame
    QVariantList detections() const { return _detections; }
    /// The locked target is in the detections currently being received
    bool targetVisible() const { return _targetVisible; }
    /// Follow / recover may be started: connected, a target is locked and it is being detected
    bool canEngage() const { return connected() && (_targetId >= 0) && _targetVisible; }
    bool showDetections() const { return _showDetections; }
    void setShowDetections(bool show);
    /// The next drag on the video draws the box for visual tracking
    bool drawBoxArmed() const { return _drawBoxArmed; }
    void setDrawBoxArmed(bool armed);
    QString lastError() const { return _lastError; }

    /// Nothing from the ECM for this long: Reconnecting
    double reconnectingTime() const { return _reconnectingMs / 1000.0; }
    void setReconnectingTime(double seconds);
    /// Nothing for this long: Disconnected. Never below reconnectingTime.
    double disconnectedTime() const { return _disconnectedMs / 1000.0; }
    void setDisconnectedTime(double seconds);
    /// No detections message for this long: the boxes are taken off the video
    double detectionsStaleTime() const { return _detectionsStaleMs / 1000.0; }
    void setDetectionsStaleTime(double seconds);
    /// How long a refused command stays on the ECM status box
    double errorShownTime() const { return _errorShownMs / 1000.0; }
    void setErrorShownTime(double seconds);
    double minTime() const { return kMinTimeS; }
    double maxTime() const { return kMaxTimeS; }
    /// The four times and showDetections
    Q_INVOKABLE void restoreDefaults();

    Q_INVOKABLE void setMode(int mode);
    Q_INVOKABLE void setTarget(int trackId);
    Q_INVOKABLE void setEngage(int engage);
    /// Corners as 0-1 of the camera frame: (x0, y0) top left, (x1, y1) bottom right
    Q_INVOKABLE void trackRectangle(double x0, double y0, double x1, double y1);

signals:
    void linkStateChanged();
    void statusChanged();
    void detectionsChanged();
    void targetVisibleChanged();
    void canEngageChanged();
    void showDetectionsChanged();
    void drawBoxArmedChanged();
    void lastErrorChanged();
    void reconnectingTimeChanged();
    void disconnectedTimeChanged();
    void detectionsStaleTimeChanged();
    void errorShownTimeChanged();

private slots:
    void _mavlinkMessageReceived(LinkInterface *link, const mavlink_message_t &message);
    void _tick();

private:
    void _handleStatus(const mavlink_message_t &message);
    void _handleDetections(const mavlink_message_t &message);
    void _handleCommandAck(const mavlink_message_t &message);
    void _sendCommand(uint16_t command, float p1 = 0, float p2 = 0, float p3 = 0, float p4 = 0);
    void _setLinkState(LinkState state);
    void _setTargetVisible(bool visible);
    void _setLastError(const QString &error);
    void _clearDetections();

    bool _setTime(int &member, const char *key, double seconds);

    static constexpr double kDefaultReconnectingS = 1.0;
    static constexpr double kDefaultDisconnectedS = 10.0;
    static constexpr double kDefaultDetectionsStaleS = 1.0;
    static constexpr double kDefaultErrorShownS = 5.0;
    static constexpr double kMinTimeS = 0.2;    ///< the timeouts are checked every 0.1 s
    static constexpr double kMaxTimeS = 600.0;

    int _reconnectingMs = 1000;
    int _disconnectedMs = 10000;
    int _detectionsStaleMs = 1000;
    int _errorShownMs = 5000;

    bool _ecmKnown = false;
    uint8_t _ecmSysId = 0;
    uint8_t _ecmCompId = 0;
    std::weak_ptr<LinkInterface> _ecmLink;
    QElapsedTimer _lastHeard;

    LinkState _linkState = LinkDisconnected;
    int _systemMode = ModeIdle;
    int _targetId = -1;
    int _engageMode = EngageOff;
    int _tracker = 0;

    QVariantList _detections;
    QElapsedTimer _lastDetections;
    uint16_t _lastFrameId = 0;
    bool _targetVisible = false;
    bool _lastCanEngage = false;

    bool _showDetections = true;
    bool _drawBoxArmed = false;
    QString _lastError;
    QElapsedTimer _lastErrorSet;

    QTimer _tickTimer;
};
