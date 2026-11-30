#include "AvixGimbalController.h"

#include "QGCLoggingCategory.h"

#include <QtCore/QApplicationStatic>
#include <QtCore/QCoreApplication>
#include <QtCore/QEvent>
#include <QtCore/QSettings>
#include <QtCore/QtEndian>
#include <QtGui/QGuiApplication>
#include <QtGui/QKeyEvent>
#include <QtGui/QWindow>
#include <QtNetwork/QHostAddress>
#include <QtNetwork/QTcpSocket>
#include <QtNetwork/QUdpSocket>
#include <QtQuick/QQuickItem>

#include <algorithm>
#include <cstring>

QGC_LOGGING_CATEGORY(AvixGimbalLog, "gcs.xion.gimbal")

Q_APPLICATION_STATIC(AvixGimbalController, _avixGimbalControllerInstance)

namespace {

constexpr const char *kSettingsGroup = "AvixGimbal";
constexpr const char *kEnabledKey = "Enabled";
constexpr const char *kTransportKey = "Transport";
constexpr const char *kHostKey = "Host";
constexpr const char *kPortKey = "Port";
constexpr const char *kSpeedKey = "Speed";
constexpr const char *kShowControlsKey = "ShowControls";

constexpr quint8 kHeader0 = 0xAB;
constexpr quint8 kHeader1 = 0xCD;
constexpr quint8 kVersion = 0x01;
constexpr quint8 kDevicePc = 0xA0;
constexpr quint8 kDeviceGimbal = 0x01;
constexpr int kFrameOverhead = 9;   // 8 header bytes + checksum

constexpr quint8 kMsgFollowNose = 0x31;
constexpr quint8 kMsgVelocity = 0x32;
constexpr quint8 kMsgCamera = 0x3A;
constexpr quint8 kMsgStatus = 0xF0;
constexpr quint8 kMsgAngle = 0x33;
constexpr quint8 kMsgGetVersion = 0xF2;
// Sent only so the relay in front of the gimbal keeps our address. A request with no
// data; the gimbal answers with its version (0xF1) and does nothing else.
constexpr quint8 kMsgKeepalive = kMsgGetVersion;

constexpr quint8 kAngleYawBit = 1 << 0;
constexpr quint8 kAnglePitchBit = 1 << 1;
constexpr quint8 kAngleFollowNoseBit = 1 << 2;

constexpr quint8 kZoomStop = 0;
constexpr quint8 kZoomIn = 1;
constexpr quint8 kZoomOut = 2;

constexpr int kStatusFlagsOffset = 33;
constexpr quint8 kStatusFollowNoseBit = 1 << 4;
constexpr quint8 kStatusRangingBit = 1 << 5;

quint8 checksum(const QByteArray &bytes, int length)
{
    quint8 sum = 0;
    for (int i = 0; i < length; i++) {
        sum = static_cast<quint8>(sum + static_cast<quint8>(bytes[i]));
    }
    return sum;
}

float readFloat(const uchar *bytes)
{
    const quint32 bits = qFromLittleEndian<quint32>(bytes);
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

// A text field, or anything inside a popup (dialog, drawer, combo box list), has the keyboard
bool keyboardIsTaken()
{
    QObject *const focus = QGuiApplication::focusObject();
    if (!focus) {
        return false;
    }
    if (focus->inherits("QQuickTextInput") || focus->inherits("QQuickTextEdit")) {
        return true;
    }
    for (const QQuickItem *item = qobject_cast<const QQuickItem *>(focus); item; item = item->parentItem()) {
        if (item->inherits("QQuickPopupItem") || item->inherits("QQuickOverlay")) {
            return true;
        }
    }
    return false;
}

void appendFloat(QByteArray &data, float value)
{
    quint32 bits;
    std::memcpy(&bits, &value, sizeof(bits));
    bits = qToLittleEndian(bits);
    data.append(reinterpret_cast<const char *>(&bits), sizeof(bits));
}

} // namespace

AvixGimbalController::AvixGimbalController(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    settings.beginGroup(kSettingsGroup);
    _enabled = settings.value(kEnabledKey, true).toBool();
    _transport = (settings.value(kTransportKey, TransportUdp).toInt() == TransportTcp) ? TransportTcp : TransportUdp;
    _host = settings.value(kHostKey, QString::fromLatin1(kDefaultHost)).toString();
    _port = std::clamp(settings.value(kPortKey, kDefaultPort).toInt(), 1, 65535);
    _speed = std::clamp(settings.value(kSpeedKey, kDefaultSpeed).toDouble(), 1.0, 100.0);
    _showControls = settings.value(kShowControlsKey, false).toBool();

    _retryTimer.setInterval(kRetryMs);
    (void) connect(&_retryTimer, &QTimer::timeout, this, &AvixGimbalController::_retry);
    _tickTimer.setInterval(250);
    (void) connect(&_tickTimer, &QTimer::timeout, this, &AvixGimbalController::_tick);
    _moveTimer.setInterval(kMoveResendMs);
    (void) connect(&_moveTimer, &QTimer::timeout, this, [this]() {
        _sendVelocity(_moveYaw * kYawRightSign * _speed, _movePitch * kPitchUpSign * _speed);
    });
    _keepaliveTimer.setInterval(kKeepaliveMs);
    (void) connect(&_keepaliveTimer, &QTimer::timeout, this, &AvixGimbalController::_sendKeepalive);
}

AvixGimbalController::~AvixGimbalController() = default;

AvixGimbalController *AvixGimbalController::instance()
{
    return _avixGimbalControllerInstance();
}

void AvixGimbalController::init()
{
    if (_started) {
        return;
    }
    _started = true;
    _restart();

    // Arrow keys. Whatever takes the keyboard away while one is held must stop the gimbal.
    qApp->installEventFilter(this);
    if (QGuiApplication *const app = qobject_cast<QGuiApplication *>(qApp)) {
        (void) connect(app, &QGuiApplication::focusWindowChanged, this, &AvixGimbalController::_releaseKeys);
        (void) connect(app, &QGuiApplication::applicationStateChanged, this, &AvixGimbalController::_releaseKeys);
        (void) connect(app, &QGuiApplication::focusObjectChanged, this, [this]() {
            if (keyboardIsTaken()) {
                _releaseKeys();
            }
        });
    }
}

// ---- settings ---------------------------------------------------------------

void AvixGimbalController::_saveSetting(const char *key, const QVariant &value)
{
    QSettings settings;
    settings.beginGroup(kSettingsGroup);
    settings.setValue(key, value);
}

void AvixGimbalController::setEnabled(bool enabled)
{
    if (enabled == _enabled) {
        return;
    }
    _enabled = enabled;
    _saveSetting(kEnabledKey, enabled);
    emit enabledChanged();
    _restart();
}

void AvixGimbalController::setTransport(Transport transport)
{
    if (transport == _transport) {
        return;
    }
    _transport = transport;
    _saveSetting(kTransportKey, static_cast<int>(transport));
    emit transportChanged();
    _restart();
}

void AvixGimbalController::setHost(const QString &host)
{
    const QString trimmed = host.trimmed();
    if (trimmed == _host) {
        return;
    }
    _host = trimmed;
    _saveSetting(kHostKey, trimmed);
    emit hostChanged();
    _restart();
}

void AvixGimbalController::setPort(int port)
{
    port = std::clamp(port, 1, 65535);
    if (port == _port) {
        return;
    }
    _port = port;
    _saveSetting(kPortKey, port);
    emit portChanged();
    _restart();
}

void AvixGimbalController::setSpeed(double speed)
{
    speed = std::clamp(speed, 1.0, 100.0);
    if (qFuzzyCompare(speed, _speed)) {
        return;
    }
    _speed = speed;
    _saveSetting(kSpeedKey, speed);
    emit speedChanged();
}

void AvixGimbalController::setShowControls(bool show)
{
    if (show == _showControls) {
        return;
    }
    _showControls = show;
    _saveSetting(kShowControlsKey, show);
    emit showControlsChanged();
    if (!show) {
        // The buttons are going away: nothing may be left turning or zooming
        _releaseKeys();
        stopMove();
    }
}

void AvixGimbalController::setKeyboardControl(bool on)
{
    if (on == _keyboardControl) {
        return;
    }
    _keyboardControl = on;
    emit keyboardControlChanged();
    if (!on) {
        _releaseKeys();
    }
}

void AvixGimbalController::restoreDefaults()
{
    setEnabled(true);
    setTransport(TransportUdp);
    setHost(QString::fromLatin1(kDefaultHost));
    setPort(kDefaultPort);
    setSpeed(kDefaultSpeed);
}

// ---- link -------------------------------------------------------------------

bool AvixGimbalController::canSend() const
{
    // UDP reaches "connected" as soon as the address is resolved; it only means the peer is fixed
    return _socket && (_socket->state() == QAbstractSocket::ConnectedState);
}

void AvixGimbalController::_restart()
{
    if (!_started) {
        return;
    }
    _close();
    if (!_enabled) {
        _setLinkState(LinkDisabled);
        return;
    }
    _notConnectedSince.start();
    _setLinkState(LinkReconnecting);
    _open();
    _retryTimer.start();
    _tickTimer.start();
    _keepaliveTimer.start();
}

void AvixGimbalController::_close()
{
    _retryTimer.stop();
    _tickTimer.stop();
    _keepaliveTimer.stop();
    _moveTimer.stop();
    _moveYaw = _movePitch = 0;
    _keyLeft = _keyRight = _keyUp = _keyDown = false;
    _rxBuffer.clear();
    _lastHeartbeat.invalidate();
    if (_socket) {
        _socket->disconnect(this);
        _socket->abort();
        _socket->deleteLater();
        _socket = nullptr;
    }
    if (_lastCanSend) {
        _lastCanSend = false;
        emit canSendChanged();
    }
}

void AvixGimbalController::_open()
{
    if (_socket) {
        _socket->disconnect(this);
        _socket->abort();
        _socket->deleteLater();
        _socket = nullptr;
    }
    _rxBuffer.clear();

    if (_transport == TransportTcp) {
        _socket = new QTcpSocket(this);
        _socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    } else {
        _socket = new QUdpSocket(this);
        // Use the gimbal's port number on our side too, so a far end that simply sends its
        // heartbeat to that port reaches us without us sending first. If the port cannot be
        // had, any free port does.
        if (!_socket->bind(QHostAddress::AnyIPv4, static_cast<quint16>(_port), QAbstractSocket::ShareAddress | QAbstractSocket::ReuseAddressHint)) {
            qCDebug(AvixGimbalLog) << "local port" << _port << "is taken, using any free port";
        }
    }
    (void) connect(_socket, &QAbstractSocket::readyRead, this, &AvixGimbalController::_readyRead);
    (void) connect(_socket, &QAbstractSocket::stateChanged, this, &AvixGimbalController::_socketStateChanged);
    (void) connect(_socket, &QAbstractSocket::errorOccurred, this, [this](QAbstractSocket::SocketError error) {
        // UDP reports "connection refused" when the far port is closed (ICMP): expected while the gimbal is off
        qCDebug(AvixGimbalLog) << "socket error" << error << (_socket ? _socket->errorString() : QString());
    });

    qCDebug(AvixGimbalLog) << "opening" << (_transport == TransportTcp ? "TCP" : "UDP") << _host << _port;
    // For UDP this only fixes the peer, so write() works and only its datagrams are read
    _socket->connectToHost(_host, static_cast<quint16>(_port));
}

void AvixGimbalController::_socketStateChanged()
{
    const bool sendable = canSend();
    if (sendable != _lastCanSend) {
        _lastCanSend = sendable;
        emit canSendChanged();
        if (!sendable) {
            _moveTimer.stop();
            _moveYaw = _movePitch = 0;
            _keyLeft = _keyRight = _keyUp = _keyDown = false;
        } else {
            // Do not wait for the timer: the relay sends nothing until it has heard from us
            _sendKeepalive();
        }
    }
    _tick();
}

void AvixGimbalController::_retry()
{
    if (!_enabled || (_linkState == LinkConnected)) {
        return;
    }
    // TCP: also gives up on a connect attempt that has been hanging for 5 s.
    // UDP: a fresh socket, in case the network came up or changed since the last one.
    _open();
}

bool AvixGimbalController::heartbeatAlive() const
{
    return _lastHeartbeat.isValid() && (_lastHeartbeat.elapsed() < kHeartbeatTimeoutMs);
}

void AvixGimbalController::_tick()
{
    const bool alive = heartbeatAlive();
    if (alive != _lastHeartbeatAlive) {
        _lastHeartbeatAlive = alive;
        if (!alive) {
            _heartbeatRate = 0;
        }
        emit heartbeatChanged();
    }
    if (!_enabled) {
        return;
    }
    bool connected;
    if (_transport == TransportTcp) {
        connected = _socket && (_socket->state() == QAbstractSocket::ConnectedState);
    } else {
        connected = heartbeatAlive();
    }

    if (connected) {
        _setLinkState(LinkConnected);
        return;
    }
    if (_linkState == LinkConnected) {
        _notConnectedSince.start();
    }
    _setLinkState(_notConnectedSince.elapsed() >= kDisconnectedMs ? LinkDisconnected : LinkReconnecting);
}

void AvixGimbalController::_setLinkState(LinkState state)
{
    if (state == _linkState) {
        return;
    }
    qCDebug(AvixGimbalLog) << "link" << _linkState << "->" << state;
    _linkState = state;
    emit linkStateChanged();
}

bool AvixGimbalController::rangingOk() const
{
    return _statusFlags & kStatusRangingBit;
}

bool AvixGimbalController::axesOk() const
{
    return (_statusFlags & 0x0F) == 0x0F;   // IMU calibration, pitch, roll, yaw
}

// ---- sending ----------------------------------------------------------------

bool AvixGimbalController::_send(quint8 messageId, const QByteArray &data)
{
    if (!canSend() || (data.size() > 255)) {
        return false;
    }
    QByteArray frame;
    frame.reserve(kFrameOverhead + data.size());
    frame.append(static_cast<char>(kHeader0));
    frame.append(static_cast<char>(kHeader1));
    frame.append(static_cast<char>(kVersion));
    frame.append(static_cast<char>(kDevicePc));
    frame.append(static_cast<char>(kDeviceGimbal));
    frame.append(static_cast<char>(++_sequence));   // first frame is 1, wraps at 256
    frame.append(static_cast<char>(data.size()));
    frame.append(static_cast<char>(messageId));
    frame.append(data);
    frame.append(static_cast<char>(checksum(frame, frame.size())));

    const bool ok = _socket->write(frame) == frame.size();
    if (!ok) {
        qCDebug(AvixGimbalLog) << "write failed" << _socket->errorString();
    }
    return ok;
}

void AvixGimbalController::_sendVelocity(double yaw, double pitch)
{
    QByteArray data;
    appendFloat(data, static_cast<float>(yaw));
    appendFloat(data, static_cast<float>(pitch));
    // Bit 0 keeps the gimbal following the nose while it is being turned, if that is on
    data.append(static_cast<char>(_followNose ? 0x01 : 0x00));
    (void) _send(kMsgVelocity, data);
}

void AvixGimbalController::_sendZoom(quint8 zoomControl)
{
    // mode 0 = zoom control, zoom, focus 0 = stop, recording 0 = stop (not acted on in zoom mode)
    const char data[] = { 0x00, static_cast<char>(zoomControl), 0x00, 0x00 };
    (void) _send(kMsgCamera, QByteArray(data, sizeof(data)));
}

void AvixGimbalController::_sendKeepalive()
{
    // TCP is a connection, the far end knows where we are
    if (_transport == TransportUdp) {
        (void) _send(kMsgKeepalive);
    }
}

void AvixGimbalController::setFollowNose(bool follow)
{
    if (!_send(kMsgFollowNose, QByteArray(1, follow ? 0x01 : 0x00))) {
        return;
    }
    _followCommanded.start();
    _setFollowNose(follow);
}

void AvixGimbalController::_setFollowNose(bool follow)
{
    if (follow != _followNose) {
        _followNose = follow;
        emit followNoseChanged();
    }
}

void AvixGimbalController::startMove(int yaw, int pitch)
{
    _moveYaw = std::clamp(yaw, -1, 1);
    _movePitch = std::clamp(pitch, -1, 1);
    if ((_moveYaw == 0) && (_movePitch == 0)) {
        stopMove();
        return;
    }
    _sendVelocity(_moveYaw * kYawRightSign * _speed, _movePitch * kPitchUpSign * _speed);
    _moveTimer.start();
}

void AvixGimbalController::stopMove()
{
    const bool wasMoving = _moveTimer.isActive();
    _moveTimer.stop();
    _moveYaw = _movePitch = 0;
    if (wasMoving) {
        // Twice: over UDP a lost stop would leave the gimbal turning
        _sendVelocity(0, 0);
        _sendVelocity(0, 0);
    }
}

void AvixGimbalController::_sendAngle(double yaw, double pitch)
{
    QByteArray data;
    appendFloat(data, static_cast<float>(yaw));
    appendFloat(data, static_cast<float>(pitch));
    // Both axes. As with the arrows, follow-nose stays as it is.
    data.append(static_cast<char>(kAngleYawBit | kAnglePitchBit | (_followNose ? kAngleFollowNoseBit : 0)));
    (void) _send(kMsgAngle, data);
}

void AvixGimbalController::faceFront()
{
    // An arrow still held would turn it away again
    _keyLeft = _keyRight = _keyUp = _keyDown = false;
    stopMove();
    // Twice: over UDP one may be lost, and the same angle twice does no harm
    _sendAngle(kFrontYaw, kFrontPitch);
    _sendAngle(kFrontYaw, kFrontPitch);
}

void AvixGimbalController::startZoom(int direction)
{
    if (direction == 0) {
        stopZoom();
        return;
    }
    _sendZoom(direction > 0 ? kZoomIn : kZoomOut);
}

void AvixGimbalController::stopZoom()
{
    // The gimbal zooms until told to stop. Twice, for the same reason as stopMove().
    _sendZoom(kZoomStop);
    _sendZoom(kZoomStop);
}

// ---- keyboard ---------------------------------------------------------------

bool AvixGimbalController::_keyboardMayTurn() const
{
    return _keyboardControl && _showControls && canSend() && !keyboardIsTaken();
}

bool AvixGimbalController::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (((type != QEvent::KeyPress) && (type != QEvent::KeyRelease)) || !watched->isWindowType()) {
        return false;
    }
    const QKeyEvent *const keyEvent = static_cast<const QKeyEvent *>(event);
    bool *held = nullptr;
    switch (keyEvent->key()) {
    case Qt::Key_Left:  held = &_keyLeft;   break;
    case Qt::Key_Right: held = &_keyRight;  break;
    case Qt::Key_Up:    held = &_keyUp;     break;
    case Qt::Key_Down:  held = &_keyDown;   break;
    default:            return false;
    }

    if (type == QEvent::KeyRelease) {
        if (!*held) {
            return false;   // not a key we took
        }
        if (!keyEvent->isAutoRepeat()) {
            *held = false;
            _applyHeldKeys();
        }
        return true;
    }

    if (*held) {
        return true;        // auto-repeat of a key that is already turning the gimbal
    }
    if (keyEvent->isAutoRepeat() || !_keyboardMayTurn()
            || (keyEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier | Qt::ShiftModifier))) {
        return false;
    }
    *held = true;
    _applyHeldKeys();
    return true;
}

void AvixGimbalController::_applyHeldKeys()
{
    // Opposite keys cancel; startMove(0, 0) stops
    startMove((_keyRight ? 1 : 0) - (_keyLeft ? 1 : 0), (_keyUp ? 1 : 0) - (_keyDown ? 1 : 0));
}

void AvixGimbalController::_releaseKeys()
{
    if (_keyLeft || _keyRight || _keyUp || _keyDown) {
        _keyLeft = _keyRight = _keyUp = _keyDown = false;
        stopMove();
    }
}

// ---- receiving --------------------------------------------------------------

void AvixGimbalController::_readyRead()
{
    if (!_socket) {
        return;
    }
    QByteArray bytes;
    if (QUdpSocket *const udp = qobject_cast<QUdpSocket *>(_socket)) {
        // One read returns one datagram: take all that are waiting
        while (udp->hasPendingDatagrams()) {
            QByteArray datagram(static_cast<int>(udp->pendingDatagramSize()), Qt::Uninitialized);
            const qint64 size = udp->readDatagram(datagram.data(), datagram.size());
            if (size > 0) {
                bytes.append(datagram.constData(), size);
            }
        }
    } else {
        bytes = _socket->readAll();
    }
    if (bytes.isEmpty()) {
        return;
    }
    _rxBuffer.append(bytes);
    _parse();
    if (_rxBuffer.size() > 4096) {
        _rxBuffer.clear();  // nothing but noise
    }
    _tick();
}

void AvixGimbalController::_parse()
{
    while (true) {
        // Find the header
        int start = -1;
        for (int i = 0; i + 1 < _rxBuffer.size(); i++) {
            if ((static_cast<quint8>(_rxBuffer[i]) == kHeader0) && (static_cast<quint8>(_rxBuffer[i + 1]) == kHeader1)) {
                start = i;
                break;
            }
        }
        if (start < 0) {
            // Keep a trailing AB: its CD may be in the next read
            const bool keepLast = !_rxBuffer.isEmpty() && (static_cast<quint8>(_rxBuffer.back()) == kHeader0);
            _rxBuffer = keepLast ? _rxBuffer.right(1) : QByteArray();
            return;
        }
        if (start > 0) {
            _rxBuffer.remove(0, start);
        }
        if (_rxBuffer.size() < kFrameOverhead) {
            return;
        }
        const int length = static_cast<quint8>(_rxBuffer[6]);
        const int frameSize = kFrameOverhead + length;
        if (_rxBuffer.size() < frameSize) {
            return;
        }
        if (checksum(_rxBuffer, frameSize - 1) == static_cast<quint8>(_rxBuffer[frameSize - 1])) {
            _handleFrame(static_cast<quint8>(_rxBuffer[7]), _rxBuffer.mid(8, length));
            _rxBuffer.remove(0, frameSize);
        } else {
            // Not a frame after all: look for the next header
            _rxBuffer.remove(0, 2);
        }
    }
}

void AvixGimbalController::_handleFrame(quint8 messageId, const QByteArray &data)
{
    if ((messageId != kMsgStatus) || (data.size() <= kStatusFlagsOffset)) {
        return;
    }
    const uchar *const d = reinterpret_cast<const uchar *>(data.constData());
    _roll = readFloat(d + 0);
    _pitch = readFloat(d + 4);
    _yaw = readFloat(d + 8);
    _zoom = qFromLittleEndian<qint16>(d + 12) / 10.0;
    _thermalZoom = qFromLittleEndian<qint16>(d + 14) / 10.0;
    _targetDistance = readFloat(d + 16);
    _targetAltitude = readFloat(d + 20);
    _targetLongitude = qFromLittleEndian<qint32>(d + 24) / 1e7;
    _targetLatitude = qFromLittleEndian<qint32>(d + 28) / 1e7;
    _receiveRate = d[32];
    _statusFlags = d[kStatusFlagsOffset];

    // Rate over the last second
    _heartbeatCount++;
    if (!_rateWindow.isValid()) {
        _rateWindow.start();
    } else if (_rateWindow.elapsed() >= 1000) {
        _heartbeatRate = _heartbeatCount * 1000.0 / _rateWindow.elapsed();
        _heartbeatCount = 0;
        _rateWindow.start();
    }
    _lastHeartbeat.start();
    _lastHeartbeatAlive = true;
    emit heartbeatChanged();

    // Just after a command the status may still show the old mode
    if (!_followCommanded.isValid() || (_followCommanded.elapsed() > kCommandHoldMs)) {
        _setFollowNose(_statusFlags & kStatusFollowNoseBit);
    }
}
