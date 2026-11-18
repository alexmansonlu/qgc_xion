#pragma once
// MESSAGE ECM_OBJECT_DETECTIONS PACKING

#define MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS 45000


typedef struct __mavlink_ecm_object_detections_t {
 uint64_t time_usec; /*< [us] Frame timestamp (UNIX epoch or time since boot).*/
 uint16_t frame_id; /*<  Frame counter, wraps at 65535. Lets the GCS drop late or duplicated packets.*/
 uint16_t track_id[20]; /*<  Tracker id. This is the id the GCS sends back with MAV_CMD_USER_2 (set target id). 65535 = no id yet.*/
 uint16_t x[20]; /*<  Box top-left x, normalized 0-65535.*/
 uint16_t y[20]; /*<  Box top-left y, normalized 0-65535.*/
 uint16_t w[20]; /*<  Box width, normalized 0-65535.*/
 uint16_t h[20]; /*<  Box height, normalized 0-65535.*/
 uint8_t count; /*<  Number of valid entries (0-20).*/
 uint8_t target_index; /*<  Index (0-19) of the locked target in the arrays below, or 255 if no target is locked or it is not in this frame.*/
 uint8_t class_id[20]; /*<  Object class, COCO ids (0 = person, 2 = car, 8 = boat). 255 = unknown (e.g. a visual-tracker box).*/
 uint8_t confidence[20]; /*< [%] Detection confidence, 0-100.*/
} mavlink_ecm_object_detections_t;

#define MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN 252
#define MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN 252
#define MAVLINK_MSG_ID_45000_LEN 252
#define MAVLINK_MSG_ID_45000_MIN_LEN 252

#define MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC 12
#define MAVLINK_MSG_ID_45000_CRC 12

#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_TRACK_ID_LEN 20
#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_X_LEN 20
#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_Y_LEN 20
#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_W_LEN 20
#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_H_LEN 20
#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_CLASS_ID_LEN 20
#define MAVLINK_MSG_ECM_OBJECT_DETECTIONS_FIELD_CONFIDENCE_LEN 20

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_ECM_OBJECT_DETECTIONS { \
    45000, \
    "ECM_OBJECT_DETECTIONS", \
    11, \
    {  { "time_usec", NULL, MAVLINK_TYPE_UINT64_T, 0, 0, offsetof(mavlink_ecm_object_detections_t, time_usec) }, \
         { "frame_id", NULL, MAVLINK_TYPE_UINT16_T, 0, 8, offsetof(mavlink_ecm_object_detections_t, frame_id) }, \
         { "count", NULL, MAVLINK_TYPE_UINT8_T, 0, 210, offsetof(mavlink_ecm_object_detections_t, count) }, \
         { "target_index", NULL, MAVLINK_TYPE_UINT8_T, 0, 211, offsetof(mavlink_ecm_object_detections_t, target_index) }, \
         { "class_id", NULL, MAVLINK_TYPE_UINT8_T, 20, 212, offsetof(mavlink_ecm_object_detections_t, class_id) }, \
         { "confidence", NULL, MAVLINK_TYPE_UINT8_T, 20, 232, offsetof(mavlink_ecm_object_detections_t, confidence) }, \
         { "track_id", NULL, MAVLINK_TYPE_UINT16_T, 20, 10, offsetof(mavlink_ecm_object_detections_t, track_id) }, \
         { "x", NULL, MAVLINK_TYPE_UINT16_T, 20, 50, offsetof(mavlink_ecm_object_detections_t, x) }, \
         { "y", NULL, MAVLINK_TYPE_UINT16_T, 20, 90, offsetof(mavlink_ecm_object_detections_t, y) }, \
         { "w", NULL, MAVLINK_TYPE_UINT16_T, 20, 130, offsetof(mavlink_ecm_object_detections_t, w) }, \
         { "h", NULL, MAVLINK_TYPE_UINT16_T, 20, 170, offsetof(mavlink_ecm_object_detections_t, h) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_ECM_OBJECT_DETECTIONS { \
    "ECM_OBJECT_DETECTIONS", \
    11, \
    {  { "time_usec", NULL, MAVLINK_TYPE_UINT64_T, 0, 0, offsetof(mavlink_ecm_object_detections_t, time_usec) }, \
         { "frame_id", NULL, MAVLINK_TYPE_UINT16_T, 0, 8, offsetof(mavlink_ecm_object_detections_t, frame_id) }, \
         { "count", NULL, MAVLINK_TYPE_UINT8_T, 0, 210, offsetof(mavlink_ecm_object_detections_t, count) }, \
         { "target_index", NULL, MAVLINK_TYPE_UINT8_T, 0, 211, offsetof(mavlink_ecm_object_detections_t, target_index) }, \
         { "class_id", NULL, MAVLINK_TYPE_UINT8_T, 20, 212, offsetof(mavlink_ecm_object_detections_t, class_id) }, \
         { "confidence", NULL, MAVLINK_TYPE_UINT8_T, 20, 232, offsetof(mavlink_ecm_object_detections_t, confidence) }, \
         { "track_id", NULL, MAVLINK_TYPE_UINT16_T, 20, 10, offsetof(mavlink_ecm_object_detections_t, track_id) }, \
         { "x", NULL, MAVLINK_TYPE_UINT16_T, 20, 50, offsetof(mavlink_ecm_object_detections_t, x) }, \
         { "y", NULL, MAVLINK_TYPE_UINT16_T, 20, 90, offsetof(mavlink_ecm_object_detections_t, y) }, \
         { "w", NULL, MAVLINK_TYPE_UINT16_T, 20, 130, offsetof(mavlink_ecm_object_detections_t, w) }, \
         { "h", NULL, MAVLINK_TYPE_UINT16_T, 20, 170, offsetof(mavlink_ecm_object_detections_t, h) }, \
         } \
}
#endif

/**
 * @brief Pack a ecm_object_detections message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_usec [us] Frame timestamp (UNIX epoch or time since boot).
 * @param frame_id  Frame counter, wraps at 65535. Lets the GCS drop late or duplicated packets.
 * @param count  Number of valid entries (0-20).
 * @param target_index  Index (0-19) of the locked target in the arrays below, or 255 if no target is locked or it is not in this frame.
 * @param class_id  Object class, COCO ids (0 = person, 2 = car, 8 = boat). 255 = unknown (e.g. a visual-tracker box).
 * @param confidence [%] Detection confidence, 0-100.
 * @param track_id  Tracker id. This is the id the GCS sends back with MAV_CMD_USER_2 (set target id). 65535 = no id yet.
 * @param x  Box top-left x, normalized 0-65535.
 * @param y  Box top-left y, normalized 0-65535.
 * @param w  Box width, normalized 0-65535.
 * @param h  Box height, normalized 0-65535.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_ecm_object_detections_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint64_t time_usec, uint16_t frame_id, uint8_t count, uint8_t target_index, const uint8_t *class_id, const uint8_t *confidence, const uint16_t *track_id, const uint16_t *x, const uint16_t *y, const uint16_t *w, const uint16_t *h)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN];
    _mav_put_uint64_t(buf, 0, time_usec);
    _mav_put_uint16_t(buf, 8, frame_id);
    _mav_put_uint8_t(buf, 210, count);
    _mav_put_uint8_t(buf, 211, target_index);
    _mav_put_uint16_t_array(buf, 10, track_id, 20);
    _mav_put_uint16_t_array(buf, 50, x, 20);
    _mav_put_uint16_t_array(buf, 90, y, 20);
    _mav_put_uint16_t_array(buf, 130, w, 20);
    _mav_put_uint16_t_array(buf, 170, h, 20);
    _mav_put_uint8_t_array(buf, 212, class_id, 20);
    _mav_put_uint8_t_array(buf, 232, confidence, 20);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#else
    mavlink_ecm_object_detections_t packet;
    packet.time_usec = time_usec;
    packet.frame_id = frame_id;
    packet.count = count;
    packet.target_index = target_index;
    mav_array_assign_uint16_t(packet.track_id, track_id, 20);
    mav_array_assign_uint16_t(packet.x, x, 20);
    mav_array_assign_uint16_t(packet.y, y, 20);
    mav_array_assign_uint16_t(packet.w, w, 20);
    mav_array_assign_uint16_t(packet.h, h, 20);
    mav_array_assign_uint8_t(packet.class_id, class_id, 20);
    mav_array_assign_uint8_t(packet.confidence, confidence, 20);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
}

/**
 * @brief Pack a ecm_object_detections message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_usec [us] Frame timestamp (UNIX epoch or time since boot).
 * @param frame_id  Frame counter, wraps at 65535. Lets the GCS drop late or duplicated packets.
 * @param count  Number of valid entries (0-20).
 * @param target_index  Index (0-19) of the locked target in the arrays below, or 255 if no target is locked or it is not in this frame.
 * @param class_id  Object class, COCO ids (0 = person, 2 = car, 8 = boat). 255 = unknown (e.g. a visual-tracker box).
 * @param confidence [%] Detection confidence, 0-100.
 * @param track_id  Tracker id. This is the id the GCS sends back with MAV_CMD_USER_2 (set target id). 65535 = no id yet.
 * @param x  Box top-left x, normalized 0-65535.
 * @param y  Box top-left y, normalized 0-65535.
 * @param w  Box width, normalized 0-65535.
 * @param h  Box height, normalized 0-65535.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_ecm_object_detections_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint64_t time_usec, uint16_t frame_id, uint8_t count, uint8_t target_index, const uint8_t *class_id, const uint8_t *confidence, const uint16_t *track_id, const uint16_t *x, const uint16_t *y, const uint16_t *w, const uint16_t *h)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN];
    _mav_put_uint64_t(buf, 0, time_usec);
    _mav_put_uint16_t(buf, 8, frame_id);
    _mav_put_uint8_t(buf, 210, count);
    _mav_put_uint8_t(buf, 211, target_index);
    _mav_put_uint16_t_array(buf, 10, track_id, 20);
    _mav_put_uint16_t_array(buf, 50, x, 20);
    _mav_put_uint16_t_array(buf, 90, y, 20);
    _mav_put_uint16_t_array(buf, 130, w, 20);
    _mav_put_uint16_t_array(buf, 170, h, 20);
    _mav_put_uint8_t_array(buf, 212, class_id, 20);
    _mav_put_uint8_t_array(buf, 232, confidence, 20);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#else
    mavlink_ecm_object_detections_t packet;
    packet.time_usec = time_usec;
    packet.frame_id = frame_id;
    packet.count = count;
    packet.target_index = target_index;
    mav_array_memcpy(packet.track_id, track_id, sizeof(uint16_t)*20);
    mav_array_memcpy(packet.x, x, sizeof(uint16_t)*20);
    mav_array_memcpy(packet.y, y, sizeof(uint16_t)*20);
    mav_array_memcpy(packet.w, w, sizeof(uint16_t)*20);
    mav_array_memcpy(packet.h, h, sizeof(uint16_t)*20);
    mav_array_memcpy(packet.class_id, class_id, sizeof(uint8_t)*20);
    mav_array_memcpy(packet.confidence, confidence, sizeof(uint8_t)*20);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#endif
}

/**
 * @brief Pack a ecm_object_detections message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_usec [us] Frame timestamp (UNIX epoch or time since boot).
 * @param frame_id  Frame counter, wraps at 65535. Lets the GCS drop late or duplicated packets.
 * @param count  Number of valid entries (0-20).
 * @param target_index  Index (0-19) of the locked target in the arrays below, or 255 if no target is locked or it is not in this frame.
 * @param class_id  Object class, COCO ids (0 = person, 2 = car, 8 = boat). 255 = unknown (e.g. a visual-tracker box).
 * @param confidence [%] Detection confidence, 0-100.
 * @param track_id  Tracker id. This is the id the GCS sends back with MAV_CMD_USER_2 (set target id). 65535 = no id yet.
 * @param x  Box top-left x, normalized 0-65535.
 * @param y  Box top-left y, normalized 0-65535.
 * @param w  Box width, normalized 0-65535.
 * @param h  Box height, normalized 0-65535.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_ecm_object_detections_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint64_t time_usec,uint16_t frame_id,uint8_t count,uint8_t target_index,const uint8_t *class_id,const uint8_t *confidence,const uint16_t *track_id,const uint16_t *x,const uint16_t *y,const uint16_t *w,const uint16_t *h)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN];
    _mav_put_uint64_t(buf, 0, time_usec);
    _mav_put_uint16_t(buf, 8, frame_id);
    _mav_put_uint8_t(buf, 210, count);
    _mav_put_uint8_t(buf, 211, target_index);
    _mav_put_uint16_t_array(buf, 10, track_id, 20);
    _mav_put_uint16_t_array(buf, 50, x, 20);
    _mav_put_uint16_t_array(buf, 90, y, 20);
    _mav_put_uint16_t_array(buf, 130, w, 20);
    _mav_put_uint16_t_array(buf, 170, h, 20);
    _mav_put_uint8_t_array(buf, 212, class_id, 20);
    _mav_put_uint8_t_array(buf, 232, confidence, 20);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#else
    mavlink_ecm_object_detections_t packet;
    packet.time_usec = time_usec;
    packet.frame_id = frame_id;
    packet.count = count;
    packet.target_index = target_index;
    mav_array_assign_uint16_t(packet.track_id, track_id, 20);
    mav_array_assign_uint16_t(packet.x, x, 20);
    mav_array_assign_uint16_t(packet.y, y, 20);
    mav_array_assign_uint16_t(packet.w, w, 20);
    mav_array_assign_uint16_t(packet.h, h, 20);
    mav_array_assign_uint8_t(packet.class_id, class_id, 20);
    mav_array_assign_uint8_t(packet.confidence, confidence, 20);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
}

/**
 * @brief Encode a ecm_object_detections struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param ecm_object_detections C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_ecm_object_detections_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_ecm_object_detections_t* ecm_object_detections)
{
    return mavlink_msg_ecm_object_detections_pack(system_id, component_id, msg, ecm_object_detections->time_usec, ecm_object_detections->frame_id, ecm_object_detections->count, ecm_object_detections->target_index, ecm_object_detections->class_id, ecm_object_detections->confidence, ecm_object_detections->track_id, ecm_object_detections->x, ecm_object_detections->y, ecm_object_detections->w, ecm_object_detections->h);
}

/**
 * @brief Encode a ecm_object_detections struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param ecm_object_detections C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_ecm_object_detections_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_ecm_object_detections_t* ecm_object_detections)
{
    return mavlink_msg_ecm_object_detections_pack_chan(system_id, component_id, chan, msg, ecm_object_detections->time_usec, ecm_object_detections->frame_id, ecm_object_detections->count, ecm_object_detections->target_index, ecm_object_detections->class_id, ecm_object_detections->confidence, ecm_object_detections->track_id, ecm_object_detections->x, ecm_object_detections->y, ecm_object_detections->w, ecm_object_detections->h);
}

/**
 * @brief Encode a ecm_object_detections struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param ecm_object_detections C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_ecm_object_detections_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_ecm_object_detections_t* ecm_object_detections)
{
    return mavlink_msg_ecm_object_detections_pack_status(system_id, component_id, _status, msg,  ecm_object_detections->time_usec, ecm_object_detections->frame_id, ecm_object_detections->count, ecm_object_detections->target_index, ecm_object_detections->class_id, ecm_object_detections->confidence, ecm_object_detections->track_id, ecm_object_detections->x, ecm_object_detections->y, ecm_object_detections->w, ecm_object_detections->h);
}

/**
 * @brief Send a ecm_object_detections message
 * @param chan MAVLink channel to send the message
 *
 * @param time_usec [us] Frame timestamp (UNIX epoch or time since boot).
 * @param frame_id  Frame counter, wraps at 65535. Lets the GCS drop late or duplicated packets.
 * @param count  Number of valid entries (0-20).
 * @param target_index  Index (0-19) of the locked target in the arrays below, or 255 if no target is locked or it is not in this frame.
 * @param class_id  Object class, COCO ids (0 = person, 2 = car, 8 = boat). 255 = unknown (e.g. a visual-tracker box).
 * @param confidence [%] Detection confidence, 0-100.
 * @param track_id  Tracker id. This is the id the GCS sends back with MAV_CMD_USER_2 (set target id). 65535 = no id yet.
 * @param x  Box top-left x, normalized 0-65535.
 * @param y  Box top-left y, normalized 0-65535.
 * @param w  Box width, normalized 0-65535.
 * @param h  Box height, normalized 0-65535.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_ecm_object_detections_send(mavlink_channel_t chan, uint64_t time_usec, uint16_t frame_id, uint8_t count, uint8_t target_index, const uint8_t *class_id, const uint8_t *confidence, const uint16_t *track_id, const uint16_t *x, const uint16_t *y, const uint16_t *w, const uint16_t *h)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN];
    _mav_put_uint64_t(buf, 0, time_usec);
    _mav_put_uint16_t(buf, 8, frame_id);
    _mav_put_uint8_t(buf, 210, count);
    _mav_put_uint8_t(buf, 211, target_index);
    _mav_put_uint16_t_array(buf, 10, track_id, 20);
    _mav_put_uint16_t_array(buf, 50, x, 20);
    _mav_put_uint16_t_array(buf, 90, y, 20);
    _mav_put_uint16_t_array(buf, 130, w, 20);
    _mav_put_uint16_t_array(buf, 170, h, 20);
    _mav_put_uint8_t_array(buf, 212, class_id, 20);
    _mav_put_uint8_t_array(buf, 232, confidence, 20);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS, buf, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
#else
    mavlink_ecm_object_detections_t packet;
    packet.time_usec = time_usec;
    packet.frame_id = frame_id;
    packet.count = count;
    packet.target_index = target_index;
    mav_array_assign_uint16_t(packet.track_id, track_id, 20);
    mav_array_assign_uint16_t(packet.x, x, 20);
    mav_array_assign_uint16_t(packet.y, y, 20);
    mav_array_assign_uint16_t(packet.w, w, 20);
    mav_array_assign_uint16_t(packet.h, h, 20);
    mav_array_assign_uint8_t(packet.class_id, class_id, 20);
    mav_array_assign_uint8_t(packet.confidence, confidence, 20);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS, (const char *)&packet, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
#endif
}

/**
 * @brief Send a ecm_object_detections message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_ecm_object_detections_send_struct(mavlink_channel_t chan, const mavlink_ecm_object_detections_t* ecm_object_detections)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_ecm_object_detections_send(chan, ecm_object_detections->time_usec, ecm_object_detections->frame_id, ecm_object_detections->count, ecm_object_detections->target_index, ecm_object_detections->class_id, ecm_object_detections->confidence, ecm_object_detections->track_id, ecm_object_detections->x, ecm_object_detections->y, ecm_object_detections->w, ecm_object_detections->h);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS, (const char *)ecm_object_detections, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
#endif
}

#if MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_ecm_object_detections_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint64_t time_usec, uint16_t frame_id, uint8_t count, uint8_t target_index, const uint8_t *class_id, const uint8_t *confidence, const uint16_t *track_id, const uint16_t *x, const uint16_t *y, const uint16_t *w, const uint16_t *h)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint64_t(buf, 0, time_usec);
    _mav_put_uint16_t(buf, 8, frame_id);
    _mav_put_uint8_t(buf, 210, count);
    _mav_put_uint8_t(buf, 211, target_index);
    _mav_put_uint16_t_array(buf, 10, track_id, 20);
    _mav_put_uint16_t_array(buf, 50, x, 20);
    _mav_put_uint16_t_array(buf, 90, y, 20);
    _mav_put_uint16_t_array(buf, 130, w, 20);
    _mav_put_uint16_t_array(buf, 170, h, 20);
    _mav_put_uint8_t_array(buf, 212, class_id, 20);
    _mav_put_uint8_t_array(buf, 232, confidence, 20);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS, buf, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
#else
    mavlink_ecm_object_detections_t *packet = (mavlink_ecm_object_detections_t *)msgbuf;
    packet->time_usec = time_usec;
    packet->frame_id = frame_id;
    packet->count = count;
    packet->target_index = target_index;
    mav_array_assign_uint16_t(packet->track_id, track_id, 20);
    mav_array_assign_uint16_t(packet->x, x, 20);
    mav_array_assign_uint16_t(packet->y, y, 20);
    mav_array_assign_uint16_t(packet->w, w, 20);
    mav_array_assign_uint16_t(packet->h, h, 20);
    mav_array_assign_uint8_t(packet->class_id, class_id, 20);
    mav_array_assign_uint8_t(packet->confidence, confidence, 20);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS, (const char *)packet, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_MIN_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_CRC);
#endif
}
#endif

#endif

// MESSAGE ECM_OBJECT_DETECTIONS UNPACKING


/**
 * @brief Get field time_usec from ecm_object_detections message
 *
 * @return [us] Frame timestamp (UNIX epoch or time since boot).
 */
static inline uint64_t mavlink_msg_ecm_object_detections_get_time_usec(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint64_t(msg,  0);
}

/**
 * @brief Get field frame_id from ecm_object_detections message
 *
 * @return  Frame counter, wraps at 65535. Lets the GCS drop late or duplicated packets.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_frame_id(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  8);
}

/**
 * @brief Get field count from ecm_object_detections message
 *
 * @return  Number of valid entries (0-20).
 */
static inline uint8_t mavlink_msg_ecm_object_detections_get_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  210);
}

/**
 * @brief Get field target_index from ecm_object_detections message
 *
 * @return  Index (0-19) of the locked target in the arrays below, or 255 if no target is locked or it is not in this frame.
 */
static inline uint8_t mavlink_msg_ecm_object_detections_get_target_index(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  211);
}

/**
 * @brief Get field class_id from ecm_object_detections message
 *
 * @return  Object class, COCO ids (0 = person, 2 = car, 8 = boat). 255 = unknown (e.g. a visual-tracker box).
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_class_id(const mavlink_message_t* msg, uint8_t *class_id)
{
    return _MAV_RETURN_uint8_t_array(msg, class_id, 20,  212);
}

/**
 * @brief Get field confidence from ecm_object_detections message
 *
 * @return [%] Detection confidence, 0-100.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_confidence(const mavlink_message_t* msg, uint8_t *confidence)
{
    return _MAV_RETURN_uint8_t_array(msg, confidence, 20,  232);
}

/**
 * @brief Get field track_id from ecm_object_detections message
 *
 * @return  Tracker id. This is the id the GCS sends back with MAV_CMD_USER_2 (set target id). 65535 = no id yet.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_track_id(const mavlink_message_t* msg, uint16_t *track_id)
{
    return _MAV_RETURN_uint16_t_array(msg, track_id, 20,  10);
}

/**
 * @brief Get field x from ecm_object_detections message
 *
 * @return  Box top-left x, normalized 0-65535.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_x(const mavlink_message_t* msg, uint16_t *x)
{
    return _MAV_RETURN_uint16_t_array(msg, x, 20,  50);
}

/**
 * @brief Get field y from ecm_object_detections message
 *
 * @return  Box top-left y, normalized 0-65535.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_y(const mavlink_message_t* msg, uint16_t *y)
{
    return _MAV_RETURN_uint16_t_array(msg, y, 20,  90);
}

/**
 * @brief Get field w from ecm_object_detections message
 *
 * @return  Box width, normalized 0-65535.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_w(const mavlink_message_t* msg, uint16_t *w)
{
    return _MAV_RETURN_uint16_t_array(msg, w, 20,  130);
}

/**
 * @brief Get field h from ecm_object_detections message
 *
 * @return  Box height, normalized 0-65535.
 */
static inline uint16_t mavlink_msg_ecm_object_detections_get_h(const mavlink_message_t* msg, uint16_t *h)
{
    return _MAV_RETURN_uint16_t_array(msg, h, 20,  170);
}

/**
 * @brief Decode a ecm_object_detections message into a struct
 *
 * @param msg The message to decode
 * @param ecm_object_detections C-struct to decode the message contents into
 */
static inline void mavlink_msg_ecm_object_detections_decode(const mavlink_message_t* msg, mavlink_ecm_object_detections_t* ecm_object_detections)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    ecm_object_detections->time_usec = mavlink_msg_ecm_object_detections_get_time_usec(msg);
    ecm_object_detections->frame_id = mavlink_msg_ecm_object_detections_get_frame_id(msg);
    mavlink_msg_ecm_object_detections_get_track_id(msg, ecm_object_detections->track_id);
    mavlink_msg_ecm_object_detections_get_x(msg, ecm_object_detections->x);
    mavlink_msg_ecm_object_detections_get_y(msg, ecm_object_detections->y);
    mavlink_msg_ecm_object_detections_get_w(msg, ecm_object_detections->w);
    mavlink_msg_ecm_object_detections_get_h(msg, ecm_object_detections->h);
    ecm_object_detections->count = mavlink_msg_ecm_object_detections_get_count(msg);
    ecm_object_detections->target_index = mavlink_msg_ecm_object_detections_get_target_index(msg);
    mavlink_msg_ecm_object_detections_get_class_id(msg, ecm_object_detections->class_id);
    mavlink_msg_ecm_object_detections_get_confidence(msg, ecm_object_detections->confidence);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN? msg->len : MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN;
        memset(ecm_object_detections, 0, MAVLINK_MSG_ID_ECM_OBJECT_DETECTIONS_LEN);
    memcpy(ecm_object_detections, _MAV_PAYLOAD(msg), len);
#endif
}
