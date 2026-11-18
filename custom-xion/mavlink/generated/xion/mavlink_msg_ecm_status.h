#pragma once
// MESSAGE ECM_STATUS PACKING

#define MAVLINK_MSG_ID_ECM_STATUS 45001


typedef struct __mavlink_ecm_status_t {
 int32_t target_id; /*<  Locked target tracker id, -1 = none.*/
 uint8_t system_mode; /*<  Current system mode.*/
 uint8_t tracker; /*<  Running tracker (detection or visual). Not implied by system_mode: GIMBAL_TRACKING / DRONE_FOLLOWING keep whichever tracker was running.*/
 uint8_t gimbal_tracking; /*<  1 = gimbal tracking on. Stays on once GIMBAL_TRACKING was set, until IDLE.*/
 uint8_t drone_following; /*<  1 = drone following on. Stays on once DRONE_FOLLOWING was set, until IDLE.*/
 uint8_t engage_mode; /*<  Engaged platform controller.*/
} mavlink_ecm_status_t;

#define MAVLINK_MSG_ID_ECM_STATUS_LEN 9
#define MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN 9
#define MAVLINK_MSG_ID_45001_LEN 9
#define MAVLINK_MSG_ID_45001_MIN_LEN 9

#define MAVLINK_MSG_ID_ECM_STATUS_CRC 167
#define MAVLINK_MSG_ID_45001_CRC 167



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_ECM_STATUS { \
    45001, \
    "ECM_STATUS", \
    6, \
    {  { "target_id", NULL, MAVLINK_TYPE_INT32_T, 0, 0, offsetof(mavlink_ecm_status_t, target_id) }, \
         { "system_mode", NULL, MAVLINK_TYPE_UINT8_T, 0, 4, offsetof(mavlink_ecm_status_t, system_mode) }, \
         { "tracker", NULL, MAVLINK_TYPE_UINT8_T, 0, 5, offsetof(mavlink_ecm_status_t, tracker) }, \
         { "gimbal_tracking", NULL, MAVLINK_TYPE_UINT8_T, 0, 6, offsetof(mavlink_ecm_status_t, gimbal_tracking) }, \
         { "drone_following", NULL, MAVLINK_TYPE_UINT8_T, 0, 7, offsetof(mavlink_ecm_status_t, drone_following) }, \
         { "engage_mode", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_ecm_status_t, engage_mode) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_ECM_STATUS { \
    "ECM_STATUS", \
    6, \
    {  { "target_id", NULL, MAVLINK_TYPE_INT32_T, 0, 0, offsetof(mavlink_ecm_status_t, target_id) }, \
         { "system_mode", NULL, MAVLINK_TYPE_UINT8_T, 0, 4, offsetof(mavlink_ecm_status_t, system_mode) }, \
         { "tracker", NULL, MAVLINK_TYPE_UINT8_T, 0, 5, offsetof(mavlink_ecm_status_t, tracker) }, \
         { "gimbal_tracking", NULL, MAVLINK_TYPE_UINT8_T, 0, 6, offsetof(mavlink_ecm_status_t, gimbal_tracking) }, \
         { "drone_following", NULL, MAVLINK_TYPE_UINT8_T, 0, 7, offsetof(mavlink_ecm_status_t, drone_following) }, \
         { "engage_mode", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_ecm_status_t, engage_mode) }, \
         } \
}
#endif

/**
 * @brief Pack a ecm_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param target_id  Locked target tracker id, -1 = none.
 * @param system_mode  Current system mode.
 * @param tracker  Running tracker (detection or visual). Not implied by system_mode: GIMBAL_TRACKING / DRONE_FOLLOWING keep whichever tracker was running.
 * @param gimbal_tracking  1 = gimbal tracking on. Stays on once GIMBAL_TRACKING was set, until IDLE.
 * @param drone_following  1 = drone following on. Stays on once DRONE_FOLLOWING was set, until IDLE.
 * @param engage_mode  Engaged platform controller.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_ecm_status_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               int32_t target_id, uint8_t system_mode, uint8_t tracker, uint8_t gimbal_tracking, uint8_t drone_following, uint8_t engage_mode)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_STATUS_LEN];
    _mav_put_int32_t(buf, 0, target_id);
    _mav_put_uint8_t(buf, 4, system_mode);
    _mav_put_uint8_t(buf, 5, tracker);
    _mav_put_uint8_t(buf, 6, gimbal_tracking);
    _mav_put_uint8_t(buf, 7, drone_following);
    _mav_put_uint8_t(buf, 8, engage_mode);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#else
    mavlink_ecm_status_t packet;
    packet.target_id = target_id;
    packet.system_mode = system_mode;
    packet.tracker = tracker;
    packet.gimbal_tracking = gimbal_tracking;
    packet.drone_following = drone_following;
    packet.engage_mode = engage_mode;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_ECM_STATUS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
}

/**
 * @brief Pack a ecm_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param target_id  Locked target tracker id, -1 = none.
 * @param system_mode  Current system mode.
 * @param tracker  Running tracker (detection or visual). Not implied by system_mode: GIMBAL_TRACKING / DRONE_FOLLOWING keep whichever tracker was running.
 * @param gimbal_tracking  1 = gimbal tracking on. Stays on once GIMBAL_TRACKING was set, until IDLE.
 * @param drone_following  1 = drone following on. Stays on once DRONE_FOLLOWING was set, until IDLE.
 * @param engage_mode  Engaged platform controller.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_ecm_status_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               int32_t target_id, uint8_t system_mode, uint8_t tracker, uint8_t gimbal_tracking, uint8_t drone_following, uint8_t engage_mode)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_STATUS_LEN];
    _mav_put_int32_t(buf, 0, target_id);
    _mav_put_uint8_t(buf, 4, system_mode);
    _mav_put_uint8_t(buf, 5, tracker);
    _mav_put_uint8_t(buf, 6, gimbal_tracking);
    _mav_put_uint8_t(buf, 7, drone_following);
    _mav_put_uint8_t(buf, 8, engage_mode);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#else
    mavlink_ecm_status_t packet;
    packet.target_id = target_id;
    packet.system_mode = system_mode;
    packet.tracker = tracker;
    packet.gimbal_tracking = gimbal_tracking;
    packet.drone_following = drone_following;
    packet.engage_mode = engage_mode;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_ECM_STATUS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#endif
}

/**
 * @brief Pack a ecm_status message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param target_id  Locked target tracker id, -1 = none.
 * @param system_mode  Current system mode.
 * @param tracker  Running tracker (detection or visual). Not implied by system_mode: GIMBAL_TRACKING / DRONE_FOLLOWING keep whichever tracker was running.
 * @param gimbal_tracking  1 = gimbal tracking on. Stays on once GIMBAL_TRACKING was set, until IDLE.
 * @param drone_following  1 = drone following on. Stays on once DRONE_FOLLOWING was set, until IDLE.
 * @param engage_mode  Engaged platform controller.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_ecm_status_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   int32_t target_id,uint8_t system_mode,uint8_t tracker,uint8_t gimbal_tracking,uint8_t drone_following,uint8_t engage_mode)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_STATUS_LEN];
    _mav_put_int32_t(buf, 0, target_id);
    _mav_put_uint8_t(buf, 4, system_mode);
    _mav_put_uint8_t(buf, 5, tracker);
    _mav_put_uint8_t(buf, 6, gimbal_tracking);
    _mav_put_uint8_t(buf, 7, drone_following);
    _mav_put_uint8_t(buf, 8, engage_mode);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#else
    mavlink_ecm_status_t packet;
    packet.target_id = target_id;
    packet.system_mode = system_mode;
    packet.tracker = tracker;
    packet.gimbal_tracking = gimbal_tracking;
    packet.drone_following = drone_following;
    packet.engage_mode = engage_mode;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_ECM_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_ECM_STATUS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
}

/**
 * @brief Encode a ecm_status struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param ecm_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_ecm_status_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_ecm_status_t* ecm_status)
{
    return mavlink_msg_ecm_status_pack(system_id, component_id, msg, ecm_status->target_id, ecm_status->system_mode, ecm_status->tracker, ecm_status->gimbal_tracking, ecm_status->drone_following, ecm_status->engage_mode);
}

/**
 * @brief Encode a ecm_status struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param ecm_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_ecm_status_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_ecm_status_t* ecm_status)
{
    return mavlink_msg_ecm_status_pack_chan(system_id, component_id, chan, msg, ecm_status->target_id, ecm_status->system_mode, ecm_status->tracker, ecm_status->gimbal_tracking, ecm_status->drone_following, ecm_status->engage_mode);
}

/**
 * @brief Encode a ecm_status struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param ecm_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_ecm_status_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_ecm_status_t* ecm_status)
{
    return mavlink_msg_ecm_status_pack_status(system_id, component_id, _status, msg,  ecm_status->target_id, ecm_status->system_mode, ecm_status->tracker, ecm_status->gimbal_tracking, ecm_status->drone_following, ecm_status->engage_mode);
}

/**
 * @brief Send a ecm_status message
 * @param chan MAVLink channel to send the message
 *
 * @param target_id  Locked target tracker id, -1 = none.
 * @param system_mode  Current system mode.
 * @param tracker  Running tracker (detection or visual). Not implied by system_mode: GIMBAL_TRACKING / DRONE_FOLLOWING keep whichever tracker was running.
 * @param gimbal_tracking  1 = gimbal tracking on. Stays on once GIMBAL_TRACKING was set, until IDLE.
 * @param drone_following  1 = drone following on. Stays on once DRONE_FOLLOWING was set, until IDLE.
 * @param engage_mode  Engaged platform controller.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_ecm_status_send(mavlink_channel_t chan, int32_t target_id, uint8_t system_mode, uint8_t tracker, uint8_t gimbal_tracking, uint8_t drone_following, uint8_t engage_mode)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_STATUS_LEN];
    _mav_put_int32_t(buf, 0, target_id);
    _mav_put_uint8_t(buf, 4, system_mode);
    _mav_put_uint8_t(buf, 5, tracker);
    _mav_put_uint8_t(buf, 6, gimbal_tracking);
    _mav_put_uint8_t(buf, 7, drone_following);
    _mav_put_uint8_t(buf, 8, engage_mode);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_STATUS, buf, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
#else
    mavlink_ecm_status_t packet;
    packet.target_id = target_id;
    packet.system_mode = system_mode;
    packet.tracker = tracker;
    packet.gimbal_tracking = gimbal_tracking;
    packet.drone_following = drone_following;
    packet.engage_mode = engage_mode;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_STATUS, (const char *)&packet, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
#endif
}

/**
 * @brief Send a ecm_status message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_ecm_status_send_struct(mavlink_channel_t chan, const mavlink_ecm_status_t* ecm_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_ecm_status_send(chan, ecm_status->target_id, ecm_status->system_mode, ecm_status->tracker, ecm_status->gimbal_tracking, ecm_status->drone_following, ecm_status->engage_mode);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_STATUS, (const char *)ecm_status, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
#endif
}

#if MAVLINK_MSG_ID_ECM_STATUS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_ecm_status_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  int32_t target_id, uint8_t system_mode, uint8_t tracker, uint8_t gimbal_tracking, uint8_t drone_following, uint8_t engage_mode)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_int32_t(buf, 0, target_id);
    _mav_put_uint8_t(buf, 4, system_mode);
    _mav_put_uint8_t(buf, 5, tracker);
    _mav_put_uint8_t(buf, 6, gimbal_tracking);
    _mav_put_uint8_t(buf, 7, drone_following);
    _mav_put_uint8_t(buf, 8, engage_mode);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_STATUS, buf, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
#else
    mavlink_ecm_status_t *packet = (mavlink_ecm_status_t *)msgbuf;
    packet->target_id = target_id;
    packet->system_mode = system_mode;
    packet->tracker = tracker;
    packet->gimbal_tracking = gimbal_tracking;
    packet->drone_following = drone_following;
    packet->engage_mode = engage_mode;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_STATUS, (const char *)packet, MAVLINK_MSG_ID_ECM_STATUS_MIN_LEN, MAVLINK_MSG_ID_ECM_STATUS_LEN, MAVLINK_MSG_ID_ECM_STATUS_CRC);
#endif
}
#endif

#endif

// MESSAGE ECM_STATUS UNPACKING


/**
 * @brief Get field target_id from ecm_status message
 *
 * @return  Locked target tracker id, -1 = none.
 */
static inline int32_t mavlink_msg_ecm_status_get_target_id(const mavlink_message_t* msg)
{
    return _MAV_RETURN_int32_t(msg,  0);
}

/**
 * @brief Get field system_mode from ecm_status message
 *
 * @return  Current system mode.
 */
static inline uint8_t mavlink_msg_ecm_status_get_system_mode(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  4);
}

/**
 * @brief Get field tracker from ecm_status message
 *
 * @return  Running tracker (detection or visual). Not implied by system_mode: GIMBAL_TRACKING / DRONE_FOLLOWING keep whichever tracker was running.
 */
static inline uint8_t mavlink_msg_ecm_status_get_tracker(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  5);
}

/**
 * @brief Get field gimbal_tracking from ecm_status message
 *
 * @return  1 = gimbal tracking on. Stays on once GIMBAL_TRACKING was set, until IDLE.
 */
static inline uint8_t mavlink_msg_ecm_status_get_gimbal_tracking(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  6);
}

/**
 * @brief Get field drone_following from ecm_status message
 *
 * @return  1 = drone following on. Stays on once DRONE_FOLLOWING was set, until IDLE.
 */
static inline uint8_t mavlink_msg_ecm_status_get_drone_following(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  7);
}

/**
 * @brief Get field engage_mode from ecm_status message
 *
 * @return  Engaged platform controller.
 */
static inline uint8_t mavlink_msg_ecm_status_get_engage_mode(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  8);
}

/**
 * @brief Decode a ecm_status message into a struct
 *
 * @param msg The message to decode
 * @param ecm_status C-struct to decode the message contents into
 */
static inline void mavlink_msg_ecm_status_decode(const mavlink_message_t* msg, mavlink_ecm_status_t* ecm_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    ecm_status->target_id = mavlink_msg_ecm_status_get_target_id(msg);
    ecm_status->system_mode = mavlink_msg_ecm_status_get_system_mode(msg);
    ecm_status->tracker = mavlink_msg_ecm_status_get_tracker(msg);
    ecm_status->gimbal_tracking = mavlink_msg_ecm_status_get_gimbal_tracking(msg);
    ecm_status->drone_following = mavlink_msg_ecm_status_get_drone_following(msg);
    ecm_status->engage_mode = mavlink_msg_ecm_status_get_engage_mode(msg);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_ECM_STATUS_LEN? msg->len : MAVLINK_MSG_ID_ECM_STATUS_LEN;
        memset(ecm_status, 0, MAVLINK_MSG_ID_ECM_STATUS_LEN);
    memcpy(ecm_status, _MAV_PAYLOAD(msg), len);
#endif
}
