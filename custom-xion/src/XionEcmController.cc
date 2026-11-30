#include "XionEcmController.h"

#include "LinkInterface.h"
#include "LinkManager.h"
#include "MAVLinkProtocol.h"
#include "QGCLoggingCategory.h"

#include <QtCore/QApplicationStatic>
#include <QtCore/QSettings>

#include <algorithm>

QGC_LOGGING_CATEGORY(XionEcmLog, "gcs.xion.ecm")

Q_APPLICATION_STATIC(XionEcmController, _xionEcmControllerInstance)

namespace {

constexpr const char *kSettingsGroup = "XionEcm";
constexpr const char *kShowDetectionsKey = "ShowDetections";
constexpr const char *kReconnectingKey = "ReconnectingTime";
constexpr const char *kDisconnectedKey = "DisconnectedTime";
constexpr const char *kDetectionsStaleKey = "DetectionsStaleTime";
constexpr const char *kErrorShownKey = "ErrorShownTime";

QString commandName(uint16_t command)
{
    switch (command) {
    case MAV_CMD_USER_1:                    return QObject::tr("Mode change");
    case MAV_CMD_USER_2:                    return QObject::tr("Target selection");
    case MAV_CMD_USER_3:                    return QObject::tr("Follow / recover");
    case MAV_CMD_CAMERA_TRACK_RECTANGLE:    return QObject::tr("Tracking box");
    default:                                return QString();
    }
}

QString resultName(uint8_t result)
{
    switch (result) {
    case MAV_RESULT_TEMPORARILY_REJECTED:   return QObject::tr("temporarily rejected");
    case MAV_RESULT_DENIED:                 return QObject::tr("denied");
    case MAV_RESULT_UNSUPPORTED:            return QObject::tr("not supported");
    case MAV_RESULT_FAILED:                 return QObject::tr("failed");
    case MAV_RESULT_CANCELLED:              return QObject::tr("cancelled");
    default:                                return QObject::tr("rejected (%1)").arg(result);
    }
}

} // namespace

XionEcmController::XionEcmController(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    settings.beginGroup(kSettingsGroup);
    _showDetections = settings.value(kShowDetectionsKey, true).toBool();
    const auto readMs = [&settings](const char *key, double defaultSeconds) {
        bool ok = false;
        const double seconds = settings.value(key, defaultSeconds).toDouble(&ok);
        return qRound(std::clamp(ok ? seconds : defaultSeconds, kMinTimeS, kMaxTimeS) * 1000);
    };
    _reconnectingMs = readMs(kReconnectingKey, kDefaultReconnectingS);
    _disconnectedMs = std::max(readMs(kDisconnectedKey, kDefaultDisconnectedS), _reconnectingMs);
    _detectionsStaleMs = readMs(kDetectionsStaleKey, kDefaultDetectionsStaleS);
    _errorShownMs = readMs(kErrorShownKey, kDefaultErrorShownS);

    _tickTimer.setInterval(100);
    (void) connect(&_tickTimer, &QTimer::timeout, this, &XionEcmController::_tick);
}

XionEcmController::~XionEcmController() = default;

XionEcmController *XionEcmController::instance()
{
    return _xionEcmControllerInstance();
}

void XionEcmController::init()
{
    if (_tickTimer.isActive()) {
        return;
    }
    (void) connect(MAVLinkProtocol::instance(), &MAVLinkProtocol::messageReceived, this, &XionEcmController::_mavlinkMessageReceived);
    _tickTimer.start();
}

void XionEcmController::_mavlinkMessageReceived(LinkInterface *link, const mavlink_message_t &message)
{
    const bool isEcmMessage = (message.msgid == MAVLINK_MSG_ID_ECM_STATUS) || (message.msgid == MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS);

    if (isEcmMessage) {
        // Whoever sends these is the ECM
        if (!_ecmKnown || (message.sysid != _ecmSysId) || (message.compid != _ecmCompId)) {
            qCDebug(XionEcmLog) << "ECM is system" << message.sysid << "component" << message.compid;
            _ecmKnown = true;
            _ecmSysId = message.sysid;
            _ecmCompId = message.compid;
        }
    } else if (!_ecmKnown || (message.sysid != _ecmSysId) || (message.compid != _ecmCompId)) {
        return;
    }

    // Anything from the ECM (its HEARTBEAT included) counts as a sign of life
    _lastHeard.start();
    _ecmLink = LinkManager::instance()->sharedLinkInterfacePointerForLink(link);
    _setLinkState(LinkConnected);

    switch (message.msgid) {
    case MAVLINK_MSG_ID_ECM_STATUS:
        _handleStatus(message);
        break;
    case MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS:
        _handleDetections(message);
        break;
    case MAVLINK_MSG_ID_COMMAND_ACK:
        _handleCommandAck(message);
        break;
    default:
        break;
    }
}

void XionEcmController::_handleStatus(const mavlink_message_t &message)
{
    mavlink_ecm_status_t status{};
    mavlink_msg_ecm_status_decode(&message, &status);

    const int targetId = (status.target_id < 0) ? -1 : status.target_id;
    if ((status.system_mode == _systemMode) && (targetId == _targetId) && (status.engage_mode == _engageMode) && (status.tracker == _tracker)) {
        return;
    }

    _systemMode = status.system_mode;
    _targetId = targetId;
    _engageMode = status.engage_mode;
    _tracker = status.tracker;
    emit statusChanged();

    // The tracking box is only drawn in visual tracking mode
    if (_systemMode != ModeVisualTracking) {
        setDrawBoxArmed(false);
    }
    if (canEngage() != _lastCanEngage) {
        _lastCanEngage = canEngage();
        emit canEngageChanged();
    }
}

void XionEcmController::_handleDetections(const mavlink_message_t &message)
{
    mavlink_ecm_object_detections_t frame{};
    mavlink_msg_ecm_object_detections_decode(&message, &frame);

    // Drop a frame that is a duplicate of, or older than, the one on screen
    // (the same packet can arrive on two links). frame_id wraps at 65535.
    const bool fresh = _lastDetections.isValid() && (_lastDetections.elapsed() < _detectionsStaleMs);
    if (fresh) {
        const int16_t delta = static_cast<int16_t>(frame.frame_id - _lastFrameId);
        if ((delta <= 0) && (delta > -1000)) {
            return;
        }
    }
    _lastFrameId = frame.frame_id;
    _lastDetections.start();

    const int count = std::min<int>(frame.count, 20);
    const bool targetVisible = frame.target_index < count;

    QVariantList detections;
    detections.reserve(count);
    for (int i = 0; i < count; i++) {
        QVariantMap box;
        box[QStringLiteral("trackId")]    = (frame.track_id[i] == UINT16_MAX) ? -1 : static_cast<int>(frame.track_id[i]);
        box[QStringLiteral("classId")]    = frame.class_id[i];
        box[QStringLiteral("confidence")] = frame.confidence[i];
        box[QStringLiteral("isTarget")]   = (i == frame.target_index);
        box[QStringLiteral("x")]          = frame.x[i] / 65535.0;
        box[QStringLiteral("y")]          = frame.y[i] / 65535.0;
        box[QStringLiteral("w")]          = frame.w[i] / 65535.0;
        box[QStringLiteral("h")]          = frame.h[i] / 65535.0;
        detections.append(box);
    }

    if (!(detections.isEmpty() && _detections.isEmpty())) {
        _detections = detections;
        emit detectionsChanged();
    }
    _setTargetVisible(targetVisible);
}

void XionEcmController::_handleCommandAck(const mavlink_message_t &message)
{
    mavlink_command_ack_t ack{};
    mavlink_msg_command_ack_decode(&message, &ack);

    const QString name = commandName(ack.command);
    if (name.isEmpty()) {
        return;
    }
    if ((ack.target_system != 0) && (ack.target_system != MAVLinkProtocol::instance()->getSystemId())) {
        return;     // answer to another ground station
    }

    qCDebug(XionEcmLog) << "COMMAND_ACK command" << ack.command << "result" << ack.result;
    if ((ack.result == MAV_RESULT_ACCEPTED) || (ack.result == MAV_RESULT_IN_PROGRESS)) {
        _setLastError(QString());
    } else {
        _setLastError(QStringLiteral("%1: %2").arg(name, resultName(ack.result)));
    }
}

void XionEcmController::_tick()
{
    if (_lastHeard.isValid()) {
        const qint64 age = _lastHeard.elapsed();
        if (age >= _disconnectedMs) {
            _setLinkState(LinkDisconnected);
        } else if (age >= _reconnectingMs) {
            _setLinkState(LinkReconnecting);
        }
    }

    if (_lastDetections.isValid() && (_lastDetections.elapsed() >= _detectionsStaleMs)) {
        _clearDetections();
    }

    if (!_lastError.isEmpty() && (_lastErrorSet.elapsed() >= _errorShownMs)) {
        _setLastError(QString());
    }
}

void XionEcmController::_setLinkState(LinkState state)
{
    if (state == _linkState) {
        return;
    }
    _linkState = state;
    qCDebug(XionEcmLog) << "link" << state;
    emit linkStateChanged();

    if (state != LinkConnected) {
        setDrawBoxArmed(false);
    }
    if (canEngage() != _lastCanEngage) {
        _lastCanEngage = canEngage();
        emit canEngageChanged();
    }
}

void XionEcmController::_setTargetVisible(bool visible)
{
    if (visible == _targetVisible) {
        return;
    }
    _targetVisible = visible;
    emit targetVisibleChanged();
    if (canEngage() != _lastCanEngage) {
        _lastCanEngage = canEngage();
        emit canEngageChanged();
    }
}

void XionEcmController::_clearDetections()
{
    _lastDetections.invalidate();
    if (!_detections.isEmpty()) {
        _detections.clear();
        emit detectionsChanged();
    }
    _setTargetVisible(false);
}

void XionEcmController::_setLastError(const QString &error)
{
    if (!error.isEmpty()) {
        _lastErrorSet.start();
        qCWarning(XionEcmLog) << error;
    }
    if (error != _lastError) {
        _lastError = error;
        emit lastErrorChanged();
    }
}

void XionEcmController::setShowDetections(bool show)
{
    if (show == _showDetections) {
        return;
    }
    _showDetections = show;
    QSettings settings;
    settings.beginGroup(kSettingsGroup);
    settings.setValue(kShowDetectionsKey, show);
    emit showDetectionsChanged();
}

// ---- Application Settings > ECM Setup ------------------------------------------

bool XionEcmController::_setTime(int &member, const char *key, double seconds)
{
    if (!(seconds == seconds)) {
        return false;   // not a number
    }
    const int ms = qRound(std::clamp(seconds, kMinTimeS, kMaxTimeS) * 1000);
    if (ms == member) {
        return false;
    }
    member = ms;
    QSettings settings;
    settings.beginGroup(kSettingsGroup);
    settings.setValue(key, ms / 1000.0);
    return true;
}

void XionEcmController::setReconnectingTime(double seconds)
{
    if (!_setTime(_reconnectingMs, kReconnectingKey, seconds)) {
        return;
    }
    emit reconnectingTimeChanged();
    // Disconnected cannot come before Reconnecting
    if (_disconnectedMs < _reconnectingMs) {
        setDisconnectedTime(reconnectingTime());
    }
    _tick();
}

void XionEcmController::setDisconnectedTime(double seconds)
{
    if (seconds == seconds) {
        seconds = std::max(seconds, reconnectingTime());
    }
    if (_setTime(_disconnectedMs, kDisconnectedKey, seconds)) {
        emit disconnectedTimeChanged();
        _tick();
    }
}

void XionEcmController::setDetectionsStaleTime(double seconds)
{
    if (_setTime(_detectionsStaleMs, kDetectionsStaleKey, seconds)) {
        emit detectionsStaleTimeChanged();
        _tick();
    }
}

void XionEcmController::setErrorShownTime(double seconds)
{
    if (_setTime(_errorShownMs, kErrorShownKey, seconds)) {
        emit errorShownTimeChanged();
        _tick();
    }
}

void XionEcmController::restoreDefaults()
{
    setReconnectingTime(kDefaultReconnectingS);
    setDisconnectedTime(kDefaultDisconnectedS);
    setDetectionsStaleTime(kDefaultDetectionsStaleS);
    setErrorShownTime(kDefaultErrorShownS);
    setShowDetections(true);
}

void XionEcmController::setDrawBoxArmed(bool armed)
{
    // Only while the ECM is in visual tracking mode
    armed = armed && connected() && (_systemMode == ModeVisualTracking);
    if (armed == _drawBoxArmed) {
        return;
    }
    _drawBoxArmed = armed;
    emit drawBoxArmedChanged();
}

void XionEcmController::setMode(int mode)
{
    _sendCommand(MAV_CMD_USER_1, static_cast<float>(mode));
}

void XionEcmController::setTarget(int trackId)
{
    _sendCommand(MAV_CMD_USER_2, static_cast<float>(trackId));
}

void XionEcmController::setEngage(int engage)
{
    _sendCommand(MAV_CMD_USER_3, static_cast<float>(engage));
}

void XionEcmController::trackRectangle(double x0, double y0, double x1, double y1)
{
    const auto unit = [](double value) { return static_cast<float>(std::clamp(value, 0.0, 1.0)); };
    _sendCommand(MAV_CMD_CAMERA_TRACK_RECTANGLE,
                 unit(std::min(x0, x1)), unit(std::min(y0, y1)),
                 unit(std::max(x0, x1)), unit(std::max(y0, y1)));
}

void XionEcmController::_sendCommand(uint16_t command, float p1, float p2, float p3, float p4)
{
    const SharedLinkInterfacePtr link = _ecmLink.lock();
    if (!_ecmKnown || !link) {
        _setLastError(tr("%1: ECM is not connected").arg(commandName(command)));
        return;
    }

    mavlink_message_t message{};
    (void) mavlink_msg_command_long_pack_chan(
        static_cast<uint8_t>(MAVLinkProtocol::instance()->getSystemId()),
        static_cast<uint8_t>(MAVLinkProtocol::getComponentId()),
        link->mavlinkChannel(),
        &message,
        _ecmSysId, _ecmCompId,
        command,
        0,                          // confirmation
        p1, p2, p3, p4, 0, 0, 0);

    uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
    const uint16_t length = mavlink_msg_to_send_buffer(buffer, &message);
    link->writeBytesThreadSafe(reinterpret_cast<const char *>(buffer), length);

    qCDebug(XionEcmLog) << "sent command" << command << "p1-p4" << p1 << p2 << p3 << p4
                        << "to" << _ecmSysId << _ecmCompId;
}
