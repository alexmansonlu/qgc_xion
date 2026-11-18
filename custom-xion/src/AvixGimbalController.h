#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QElapsedTimer>
#include <QtCore/QLoggingCategory>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QTimer>

class QAbstractSocket;

Q_DECLARE_LOGGING_CATEGORY(AvixGimbalLog)

/// Talks to the Avix gimbal with its own protocol ("Gimbal Interface Control
/// Document" section 1), over a UDP or TCP socket of its own. Nothing here
/// goes through MAVLink.
///
/// Frame   AB CD | version 01 | from | to | sequence | length | message id |
///         data[length] | checksum (sum of all bytes before it, mod 256)
///         PC = 0xA0, gimbal = 0x01. Multi-byte fields are little-endian.
///
/// Sends   0x31  follow aircraft nose   data: 1 byte, 1 = follow, 0 = free
///         0x32  velocity               data: yaw float, pitch float (deg/s), flags (bit 0 = follow nose)
///         0x3A  camera                 data: mode 0 (zoom), zoom 0 stop / 1 in / 2 out, focus 0, record 0
/// Reads   0xF0  gimbal status, 10 Hz   the gimbal's heartbeat: angles, zoom, range, flags
///                                      (byte 33 bit 4 = following the aircraft nose)
///
/// Link    Connects by itself and keeps trying every 5 s until disabled.
///         TCP: connected means the socket is connected.
///         UDP: there is no connection to speak of, so connected means the
///         heartbeat (0xF0) is arriving. Nothing is sent to ask for it. The
///         socket is bound to the gimbal's port number on our side as well.
///
/// Settings (enabled, transport, host, port, speed) are kept in QSettings,
/// group "AvixGimbal", and take effect as soon as they are changed.
///
/// QML: import XionControl, singleton "XionGimbal".
class AvixGimbalController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool         enabled         READ enabled        WRITE setEnabled        NOTIFY enabledChanged)
    Q_PROPERTY(Transport    transport       READ transport      WRITE setTransport      NOTIFY transportChanged)
    Q_PROPERTY(QString      host            READ host           WRITE setHost           NOTIFY hostChanged)
    Q_PROPERTY(int          port            READ port           WRITE setPort           NOTIFY portChanged)
    Q_PROPERTY(double       speed           READ speed          WRITE setSpeed          NOTIFY speedChanged)
    Q_PROPERTY(LinkState    linkState       READ linkState      NOTIFY linkStateChanged)
    Q_PROPERTY(bool         canSend         READ canSend        NOTIFY canSendChanged)
    Q_PROPERTY(bool         followNose      READ followNose     NOTIFY followNoseChanged)
    Q_PROPERTY(bool         showControls    READ showControls   WRITE setShowControls   NOTIFY showControlsChanged)
    // The gimbal's heartbeat (status message 0xF0)
    Q_PROPERTY(bool         heartbeatAlive  READ heartbeatAlive NOTIFY heartbeatChanged)
    Q_PROPERTY(double       heartbeatRate   READ heartbeatRate  NOTIFY heartbeatChanged)
    Q_PROPERTY(double       roll            READ roll           NOTIFY heartbeatChanged)
    Q_PROPERTY(double       pitch           READ pitch          NOTIFY heartbeatChanged)
    Q_PROPERTY(double       yaw             READ yaw            NOTIFY heartbeatChanged)
    Q_PROPERTY(double       zoom            READ zoom           NOTIFY heartbeatChanged)
    Q_PROPERTY(double       thermalZoom     READ thermalZoom    NOTIFY heartbeatChanged)
    Q_PROPERTY(double       targetDistance  READ targetDistance NOTIFY heartbeatChanged)
    Q_PROPERTY(double       targetAltitude  READ targetAltitude NOTIFY heartbeatChanged)
    Q_PROPERTY(double       targetLatitude  READ targetLatitude NOTIFY heartbeatChanged)
    Q_PROPERTY(double       targetLongitude READ targetLongitude NOTIFY heartbeatChanged)
    Q_PROPERTY(int          receiveRate     READ receiveRate    NOTIFY heartbeatChanged)
    Q_PROPERTY(int          statusFlags     READ statusFlags    NOTIFY heartbeatChanged)
    Q_PROPERTY(bool         rangingOk       READ rangingOk      NOTIFY heartbeatChanged)
    Q_PROPERTY(bool         axesOk          READ axesOk         NOTIFY heartbeatChanged)

public:
    enum Transport {
        TransportUdp = 0,
        TransportTcp,
    };
    Q_ENUM(Transport)

    enum LinkState {
        LinkDisabled = 0,   ///< switched off in the settings
        LinkConnected,      ///< TCP connected / UDP receiving the heartbeat
        LinkReconnecting,   ///< trying, for less than 10 s
        LinkDisconnected,   ///< still trying, nothing for 10 s
    };
    Q_ENUM(LinkState)

    explicit AvixGimbalController(QObject *parent = nullptr);
    ~AvixGimbalController();

    static AvixGimbalController *instance();

    /// Opens the link (if enabled). Call once the application is up.
    void init();

    bool enabled() const { return _enabled; }
    void setEnabled(bool enabled);
    Transport transport() const { return _transport; }
    void setTransport(Transport transport);
    QString host() const { return _host; }
    void setHost(const QString &host);
    int port() const { return _port; }
    void setPort(int port);
    /// How fast the arrow buttons turn the gimbal, degrees/second (1-100)
    double speed() const { return _speed; }
    void setSpeed(double speed);

    LinkState linkState() const { return _linkState; }
    /// A frame written now has somewhere to go: TCP connected, or the UDP socket is ready
    bool canSend() const;
    /// From the gimbal's status when it sends one, otherwise what was last commanded
    bool followNose() const { return _followNose; }
    /// The gimbal buttons are shown on the fly view
    bool showControls() const { return _showControls; }
    void setShowControls(bool show);

    /// A heartbeat arrived within the last 3 s
    bool heartbeatAlive() const;
    /// Heartbeats per second, measured (the gimbal sends 10)
    double heartbeatRate() const { return _heartbeatRate; }
    double roll() const { return _roll; }           ///< degrees
    double pitch() const { return _pitch; }         ///< degrees
    double yaw() const { return _yaw; }             ///< degrees
    double zoom() const { return _zoom; }           ///< visible camera, x
    double thermalZoom() const { return _thermalZoom; }
    double targetDistance() const { return _targetDistance; }   ///< metres, valid when rangingOk
    double targetAltitude() const { return _targetAltitude; }   ///< metres
    double targetLatitude() const { return _targetLatitude; }   ///< degrees
    double targetLongitude() const { return _targetLongitude; } ///< degrees
    /// "Data reception frequency" as the gimbal reports it, Hz
    int receiveRate() const { return _receiveRate; }
    /// Byte 33 as sent: bit 0 IMU calibration, 1 pitch, 2 roll, 3 yaw axis (1 = normal),
    /// 4 follow aircraft nose, 5 ranging successful
    int statusFlags() const { return _statusFlags; }
    bool rangingOk() const;
    /// IMU calibration and all three axes report normal
    bool axesOk() const;

    Q_INVOKABLE void setFollowNose(bool follow);
    /// Turn while held: yaw -1 left / +1 right, pitch +1 up / -1 down. Resent at 10 Hz until stopMove().
    Q_INVOKABLE void startMove(int yaw, int pitch);
    Q_INVOKABLE void stopMove();
    /// direction +1 in, -1 out. The gimbal zooms until stopZoom().
    Q_INVOKABLE void startZoom(int direction);
    Q_INVOKABLE void stopZoom();
    Q_INVOKABLE void restoreDefaults();

    static constexpr const char *kDefaultHost = "192.168.144.122";
    static constexpr int kDefaultPort = 1049;
    static constexpr double kDefaultSpeed = 20.0;

    // Direction of positive velocity. Not stated in the ICD: flip the sign here
    // if an arrow turns the gimbal the wrong way.
    static constexpr double kYawRightSign = 1.0;
    static constexpr double kPitchUpSign = 1.0;

signals:
    void enabledChanged();
    void transportChanged();
    void hostChanged();
    void portChanged();
    void speedChanged();
    void linkStateChanged();
    void canSendChanged();
    void followNoseChanged();
    void showControlsChanged();
    void heartbeatChanged();

private slots:
    void _retry();
    void _tick();
    void _readyRead();
    void _socketStateChanged();

private:
    void _restart();
    void _open();
    void _close();
    bool _send(quint8 messageId, const QByteArray &data = QByteArray());
    void _sendVelocity(double yaw, double pitch);
    void _sendZoom(quint8 zoomControl);
    void _parse();
    void _handleFrame(quint8 messageId, const QByteArray &data);
    void _setLinkState(LinkState state);
    void _setFollowNose(bool follow);
    void _saveSetting(const char *key, const QVariant &value);

    static constexpr int kRetryMs = 5000;
    static constexpr int kHeartbeatTimeoutMs = 3000;    ///< no heartbeat for this long = lost (UDP: not connected)
    static constexpr int kDisconnectedMs = 10000;
    static constexpr int kMoveResendMs = 100;
    static constexpr int kCommandHoldMs = 2000;     ///< ignore the status' follow bit this long after commanding it

    bool _started = false;
    bool _enabled = true;
    Transport _transport = TransportUdp;
    QString _host;
    int _port = kDefaultPort;
    double _speed = kDefaultSpeed;
    bool _showControls = false;

    QAbstractSocket *_socket = nullptr;
    QByteArray _rxBuffer;
    quint8 _sequence = 0;
    QElapsedTimer _lastHeartbeat;
    bool _lastHeartbeatAlive = false;
    QElapsedTimer _rateWindow;
    int _heartbeatCount = 0;
    double _heartbeatRate = 0;
    double _roll = 0;
    double _pitch = 0;
    double _yaw = 0;
    double _zoom = 0;
    double _thermalZoom = 0;
    double _targetDistance = 0;
    double _targetAltitude = 0;
    double _targetLatitude = 0;
    double _targetLongitude = 0;
    int _receiveRate = 0;
    quint8 _statusFlags = 0;
    QElapsedTimer _notConnectedSince;
    LinkState _linkState = LinkDisabled;
    bool _lastCanSend = false;

    bool _followNose = false;
    QElapsedTimer _followCommanded;
    int _moveYaw = 0;
    int _movePitch = 0;

    QTimer _retryTimer;
    QTimer _tickTimer;
    QTimer _moveTimer;
};
