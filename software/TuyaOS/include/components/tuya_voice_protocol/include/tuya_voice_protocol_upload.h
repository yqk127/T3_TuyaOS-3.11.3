/**
 * @file tuya_iot_voice_upload.h
 * @author baijue.huang@tuya.com
 * @brief voice upload
 * @version 0.1
 * @date 2022-6-21
 * 
 * @copyright Copyright (c) 2021
 * 
 */

#ifndef __TUYA_VOICE_PROTOCOL_UPLOAD_H__
#define __TUYA_VOICE_PROTOCOL_UPLOAD_H__

/***********************************************************************
 ** INCLUDE                                                           **
 **********************************************************************/
#include "tuya_cloud_types.h"
#include "tuya_cloud_com_defs.h"

#include "tuya_voice_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ** CONSTANT ( MACRO AND ENUM )                                       **
 **********************************************************************/

#define TUYA_VOICE_UPLOAD_WS_VER_MAX_LEN     (16)

typedef enum {
    TUYA_VOICE_UPLOAD_TARGET_SPEECH,
    TUYA_VOICE_UPLOAD_TARGET_WECHAT,
    TUYA_VOICE_UPLOAD_TARGET_INVALD
} TUYA_VOICE_UPLOAD_TARGET_E;

typedef enum {
    TUYA_VOICE_UPLOAD_PROTOCOL_MQTT,
    TUYA_VOICE_UPLOAD_PROTOCOL_HTTP,
    TUYA_VOICE_UPLOAD_PROTOCOL_WS,
    TUYA_VOICE_UPLOAD_PROTOCOL_END
} TUYA_VOICE_UPLOAD_PROTOCOL_E;

/***********************************************************************
 ** STRUCT                                                            **
 **********************************************************************/
typedef PVOID_T TUYA_VOICE_UPLOAD_T;

typedef struct {
    BYTE_T  ver_id;                                          //< version id
    CHAR_T  ver_string[TUYA_VOICE_UPLOAD_WS_VER_MAX_LEN];    //< version string
    BYTE_T  mode;                                            //< encode quality mode
    BYTE_T  mode_bit_stream_ver;                             //< encode quality mode bitstream version
    UINT_T  rate;                                            //< audio sample rate
    BYTE_T  channels;                                        //< audio channels
    UINT_T  bit_rate;                                        //< encode bit rate
    UINT_T  frame_size;                                      //< encode frame size
    BYTE_T  vbr;                                             //< encode vbr
    BYTE_T  encode_frame_size;                               //< encode quality frame size
} TUYA_VOICE_WS_START_PARAMS_S;

/***********************************************************************
 ** VARIABLE                                                          **
 **********************************************************************/

/***********************************************************************
 ** FUNCTON                                                           **
 **********************************************************************/

OPERATE_RET tuya_voice_upload_start(OUT TUYA_VOICE_UPLOAD_T *uploader, 
                                    IN TUYA_VOICE_AUDIO_FORMAT_E format,
                                    IN TUYA_VOICE_UPLOAD_TARGET_E target,
                                    IN CHAR_T *p_session_id,
                                    IN BYTE_T *p_params,
                                    IN UINT_T params_len);

OPERATE_RET tuya_voice_upload_send(IN TUYA_VOICE_UPLOAD_T uploader, IN BYTE_T *buf, IN UINT_T len);

OPERATE_RET tuya_voice_upload_stop(IN TUYA_VOICE_UPLOAD_T uploader, IN BOOL_T force_stop);

OPERATE_RET tuya_voice_upload_get_message_id(IN TUYA_VOICE_UPLOAD_T uploader, OUT CHAR_T *buffer, IN INT_T len);

#ifdef __cplusplus
}
#endif

#endif /* __TUYA_VOICE_PROTOCOL_UPLOAD_H__ */