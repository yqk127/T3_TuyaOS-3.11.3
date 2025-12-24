/*
speaker_upload.h
Copyright(C),2018-2020, 涂鸦科技 www.tuya.comm
*/

#ifndef SPEAKER_UPLOAD_H
#define SPEAKER_UPLOAD_H

#include "tuya_iot_config.h"
#include "tuya_cloud_types.h"
#include "tuya_cloud_error_code.h"
#include "tuya_voice_protocol_upload.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum speaker_upload_stat {
    SPEAKER_UP_STAT_INIT    = 0,
    SPEAKER_UP_STAT_ERR     = 1,
    SPEAKER_UP_STAT_NET_ERR = 2,
    SPEAKER_UP_STAT_ENC_ERR = 3,
} SPEAKER_UPLOAD_STAT_E;

typedef struct speaker_encode_info {
    TUYA_VOICE_AUDIO_FORMAT_E   encode_type;                        /*< encode type */
    struct {
        UCHAR_T         channels;                           /*< pcm channels */
        UINT_T          rate;                               /*< pcm samplerate */
        USHORT_T        bits_per_sample;                    /*< pcm bits_per_sample */
    } info;
    CHAR_T session_id[TUYA_VOICE_MESSAGE_ID_MAX_LEN + 1];     /*< dailog session id */
} SPEAKER_ENCODE_INFO_S;

typedef struct speaker_media_encoder SPEAKER_MEDIA_ENCODER_S;

typedef VOID (*SPEAKER_UPLOAD_REPORT_STAT_CB)(SPEAKER_UPLOAD_STAT_E stat, VOID *userdata);

typedef struct speaker_upload_config {
    SPEAKER_ENCODE_INFO_S           params;
    SPEAKER_UPLOAD_REPORT_STAT_CB   report_stat_cb;
    VOID                           *userdata;
} SPEAKER_UPLOAD_CONFIG_S;

/**
 * @brief: speaker upload initialization
 * @param config    SPEAKER_UPLOAD_CONFIG_S point
 * @return OPERATE_RET - OPRT_OK: success  Other: fail
 */
OPERATE_RET speaker_intf_upload_init(IN SPEAKER_UPLOAD_CONFIG_S *config);

/**
 * @brief: encoder register
 * @param encoder   SPEAKER_MEDIA_ENCODER_S point
 * @return OPERATE_RET - OPRT_OK: success  Other: fail
 */
OPERATE_RET speaker_intf_encode_register(IN SPEAKER_MEDIA_ENCODER_S *encoder);

/**
 * @brief: upload data start
 * @param session_id    voice interactive session id
 * @return OPERATE_RET - OPRT_OK: success  Other: fail
 */
OPERATE_RET speaker_intf_upload_media_start(IN CONST CHAR_T *session_id);

/**
 * @brief: upload data send
 * @param p_buf     upload buffer point
 * @param buf_len   upload buffer length
 * @return OPERATE_RET - OPRT_OK: success  Other: fail
 */
OPERATE_RET speaker_intf_upload_media_send(IN CONST BYTE_T *p_buf, IN UINT_T buf_len);

/**
 * @brief: upload data stop
 * @param is_force_stop TRUE: force stop immediately, FALSE: send all stop automatic
 * @return OPERATE_RET - OPRT_OK: success  Other: fail
 */
OPERATE_RET speaker_intf_upload_media_stop(IN BOOL_T is_force_stop);

/**
 * @brief: get upload message id
 * @param buffer copy message id
 * @param len buffer len
 * @return OPERATE_RET - OPRT_OK: success  Other: fail
 */
OPERATE_RET speaker_intf_upload_media_get_message_id(CHAR_T *buffer, INT_T len);

/**
 * @brief: upload config default
 */
#define SPEAKER_UPLOAD_CONFIG_DEFAULT()         \
    SPEAKER_UPLOAD_CONFIG_FOR_SPEEX()

/**
 * @brief: upload config, 16KHz S16_LE 1CHS speex
 */
#define SPEAKER_UPLOAD_CONFIG_FOR_SPEEX()       \
{                                               \
    .params = {                                 \
        .encode_type            = TUYA_VOICE_AUDIO_FORMAT_SPEEX,     \
        .info = {                               \
            .channels           = 1,            \
            .rate               = 16000,        \
            .bits_per_sample    = 16,           \
        },                                      \
    },                                          \
    .report_stat_cb             = NULL,         \
    .userdata                   = NULL,         \
}

/**
 * @brief: upload config, 16KHz S16_LE 1CHS opus
 */
#define SPEAKER_UPLOAD_CONFIG_FOR_OPUS()        \
{                                               \
    .params = {                                 \
        .encode_type            = TUYA_VOICE_AUDIO_FORMAT_OPUS,      \
        .info = {                               \
            .channels           = 1,            \
            .rate               = 16000,        \
            .bits_per_sample    = 16,           \
        },                                      \
    },                                          \
    .report_stat_cb             = NULL,         \
    .userdata                   = NULL,         \
}

#ifdef __cplusplus
}
#endif

#endif /** !SPEAKER_UPLOAD_H */
