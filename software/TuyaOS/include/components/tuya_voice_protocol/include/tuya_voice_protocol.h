/**
 * @file tuya_iot_voice_protocol.h
 * @author baijue.huang@tuya.com
 * @brief mqtt protocol
 * @version 0.1
 * @date 2022-6-21
 * 
 * @copyright Copyright (c) 2021
 * 
 */

#ifndef __TUYA_VOICE_PROTOCOL_H__
#define __TUYA_VOICE_PROTOCOL_H__

/***********************************************************************
 ** INCLUDE                                                           **
 **********************************************************************/
#include "tuya_cloud_types.h"
#include "tuya_cloud_com_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ** CONSTANT ( MACRO AND ENUM )                                       **
 **********************************************************************/

#ifndef PACKED
#define PACKED __attribute__((packed))
#endif

typedef enum {
    TUYA_VOICE_HTTP_GET,
    TUYA_VOICE_HTTP_POST,
    TUYA_VOICE_HTTP_PUT,
    TUYA_VOICE_HTTP_INVALD
} TUYA_VOICE_HTTP_METHOD_E;

typedef enum {
    TUYA_VOICE_TASK_NORMAL = 0,     //music story ...
    TUYA_VOICE_TASK_CLOCK = 1,
    TUYA_VOICE_TASK_ALERT = 2,
    TUYA_VOICE_TASK_RING_TONE = 3,
    TUYA_VOICE_TASK_CALL = 4,
    TUYA_VOICE_TASK_CALL_TTS = 5,
    TUYA_VOICE_TASK_INVALD
} TUYA_VOICE_TASK_TYPE_E;

typedef enum {
    TUYA_VOICE_AUDIO_FORMAT_WAV = 0,
    TUYA_VOICE_AUDIO_FORMAT_MP3 = 1,
    TUYA_VOICE_AUDIO_FORMAT_SPEEX = 2,
    TUYA_VOICE_AUDIO_FORMAT_AAC = 3,
    TUYA_VOICE_AUDIO_FORMAT_AMR = 4,
    TUYA_VOICE_AUDIO_FORMAT_M4A = 5,
    TUYA_VOICE_AUDIO_FORMAT_PCM = 6,             //for speaker stream data play
    TUYA_VOICE_AUDIO_FORMAT_OPUS = 7,
    TUYA_VOICE_AUDIO_FORMAT_FLAC = 8,
    TUYA_VOICE_AUDIO_FORMAT_M3U8 = 9,
    TUYA_VOICE_AUDIO_FORMAT_M4B = 10,
    TUYA_VOICE_AUDIO_FORMAT_ULAW = 11,
    TUYA_VOICE_AUDIO_FORMAT_INVALD
} TUYA_VOICE_AUDIO_FORMAT_E;

typedef enum {
    TUYA_VOICE_CODE_CLOUD_SENT_COMMAND,            //云端正确下发指令，被控制设备正常返回状态
    TUYA_VOICE_CODE_CLOUD_NOT_SENT_COMMAND,        //云端识别了指令，但是没有下发指令
    TUYA_VOICE_CODE_CLOUD_NOT_IDENTIFY,            //未识别语音
    TUYA_VOICE_CODE_CLOUD_DEVICE_NOT_RESPONSE,     //云端下发了指令，被控制设备未返回状态
} TUYA_VOICE_PROCESS_CODE_E;

typedef enum {
    TUYA_VOICE_THING_CONFIG_START = 0,
    TUYA_VOICE_THING_CONFIG_STOP = 1,
    TUYA_VOICE_THING_CONFIG_INVALD
} TUYA_VOICE_THING_CONFIG_MODE_E;

typedef enum {
    TUYA_VOICE_DEV_STATUS_NORMAL = 101,
    TUYA_VOICE_DEV_STATUS_CALL = 102,
    TUYA_VOICE_DEV_STATUS_BT_PLAYING_MEDIA = 103,
    TUYA_VOICE_DEV_STATUS_LOCAL_PLAYING_MEDIA = 104,
    TUYA_VOICE_DEV_STATUS_RESTART = 105,
} TUYA_VOICE_DEV_STATUS_E;

typedef enum {
    TUYA_VOICE_NICK_NAME_OPRT_SET = 0,
    TUYA_VOICE_NICK_NAME_OPRT_DEL = 1,
    TUYA_VOICE_NICK_NAME_OPRT_SYNC = 2,
    TUYA_VOICE_NICK_NAME_OPRT_INVALD
} TUYA_VOICE_NICK_NAME_OPRT_E;

typedef enum {
    TUYA_VOICE_TEL_MODE_ANSWER = 0,
    TUYA_VOICE_TEL_MODE_REFUSE = 1,
    TUYA_VOICE_TEL_MODE_HANGUP = 2,
    TUYA_VOICE_TEL_MODE_CALL = 3,
    TUYA_VOICE_TEL_MODE_BIND = 4,
    TUYA_VOICE_TEL_MODE_UNBIND = 5,
    TUYA_VOICE_TEL_MODE_INVALD
} TUYA_VOICE_TEL_MODE_T;

#define TUYA_VOICE_SESSION_ID_MAX_LEN     (64)
#define TUYA_VOICE_CALLBACK_VAL_MAX_LEN   (32)
#define TUYA_VOICE_MESSAGE_ID_MAX_LEN     (64)
#define TUYA_VOICE_SONGNAME_MAX_LEN       (128)
#define TUYA_VOICE_ARTIST_MAX_LEN         (64)
#define TUYA_VOICE_AUDIOID_MAX_LEN        (32)

/***********************************************************************
 ** STRUCT                                                            **
 **********************************************************************/

typedef struct {
    CHAR_T                        *url;
    CHAR_T                        *req_body;
    TUYA_VOICE_AUDIO_FORMAT_E      format;
    BOOL_T                         keep_session; //指某个技能的多轮对话
    TUYA_VOICE_HTTP_METHOD_E       http_method;
    TUYA_VOICE_TASK_TYPE_E         task_type;
    BOOL_T                         pre_tts_flag; //false时,此tts可以跳过不播放
    CHAR_T                         session_id[TUYA_VOICE_SESSION_ID_MAX_LEN + 1];
    CHAR_T                         message_id[TUYA_VOICE_MESSAGE_ID_MAX_LEN + 1];
    CHAR_T                         callback_val[TUYA_VOICE_CALLBACK_VAL_MAX_LEN + 1];
} TUYA_VOICE_TTS_S;

typedef struct {
    UINT_T                         id;
    CHAR_T                        *url;
    CHAR_T                        *req_body;
    UINT_T                         length;
    UINT_T                         duration;
    TUYA_VOICE_AUDIO_FORMAT_E      format;
    TUYA_VOICE_HTTP_METHOD_E       http_method;
    CHAR_T                         artist[TUYA_VOICE_ARTIST_MAX_LEN];
    CHAR_T                         song_name[TUYA_VOICE_SONGNAME_MAX_LEN];
    CHAR_T                         audio_id[TUYA_VOICE_AUDIOID_MAX_LEN];
    CHAR_T                        *img_url;
} TUYA_VOICE_MEDIA_SRC_S;

typedef struct {
    TUYA_VOICE_TTS_S              *pre_tts;
    BOOL_T                         has_tts; //需要tts播放完后才能播放media
    INT_T                          src_cnt;
    TUYA_VOICE_MEDIA_SRC_S        *src_array;
} TUYA_VOICE_MEDIA_S;

typedef struct {
    TUYA_VOICE_TTS_S              *pre_tts;
    CHAR_T                         target_id[64];
    CHAR_T                         target_name[128];
    INT_T                          type;
} TUYA_VOICE_CALL_PHONE_INFO_S;

typedef enum {
    TUYA_VOICE_STREAM_START,
    TUYA_VOICE_STREAM_DATA,
    TUYA_VOICE_STREAM_STOP,
    TUYA_VOICE_STREAM_ABORT,
} TUYA_VOICE_STREAM_E;

typedef struct {
    CHAR_T                        *url;
    CHAR_T                        *req_body;
    TUYA_VOICE_AUDIO_FORMAT_E      format;
    TUYA_VOICE_HTTP_METHOD_E       http_method;
    INT_T                          duration_time;
    CHAR_T                         callback_val[TUYA_VOICE_CALLBACK_VAL_MAX_LEN + 1];
} TUYA_VOICE_BGM_S;

typedef struct {
    VOID (*tuya_voice_audio_sync)(VOID);
    VOID (*tuya_voice_play_tts)(TUYA_VOICE_TTS_S *tts);
    VOID (*tuya_voice_play_audio)(TUYA_VOICE_MEDIA_S *media);
    VOID (*tuya_voice_custom)(CHAR_T *type, ty_cJSON *json);
    VOID (*tuya_voice_cloud_code_process)(TUYA_VOICE_PROCESS_CODE_E code);

    VOID (*tuya_voice_thing_config)(TUYA_VOICE_THING_CONFIG_MODE_E mode, CHAR_T *token, UINT_T timeout);
    VOID (*tuya_voice_nick_name)(TUYA_VOICE_NICK_NAME_OPRT_E oprt, CHAR_T *nickname, CHAR_T *pinyin);
    VOID (*tuya_voice_dnd_mode)(BOOL_T enable, CHAR_T *start_time, CHAR_T *end_time, INT_T stamp);
    VOID (*tuya_voice_subdev_access)(INT_T count);

    VOID (*tuya_voice_call_phone_v2)(TUYA_VOICE_CALL_PHONE_INFO_S *call_info);

    VOID (*tuya_voice_tel_operate)(TUYA_VOICE_TEL_MODE_T mode);
    VOID (*tuya_voice_call_second_dial)(CHAR_T *dial);
    VOID (*tuya_voice_tts_stream)(TUYA_VOICE_STREAM_E type, UCHAR_T *data, INT_T len);
    VOID (*tuya_voice_play_bgm_audio)(TUYA_VOICE_BGM_S *bgm);

    VOID (*tuya_voice_text_stream)(TUYA_VOICE_STREAM_E type, UCHAR_T *data, INT_T len);
} TUYA_VOICE_CBS_S;

/***********************************************************************
 ** VARIABLE                                                          **
 **********************************************************************/

/***********************************************************************
 ** FUNCTON                                                           **
 **********************************************************************/

/*****************************************************************************
 * Description: mqtt 注册callback
*****************************************************************************/

OPERATE_RET tuya_voice_proto_init(TUYA_VOICE_CBS_S *cbs);

OPERATE_RET tuya_voice_proto_deinit(VOID);

OPERATE_RET tuya_voice_proto_audio_report_progress(IN UINT_T id, IN UINT_T offset, IN UINT_T total);

OPERATE_RET tuya_voice_proto_audio_request_next(IN UINT_T id, BOOL_T need_tts);

OPERATE_RET tuya_voice_proto_audio_request_prev(IN UINT_T id, BOOL_T need_tts);

OPERATE_RET tuya_voice_proto_audio_request_current(VOID);

OPERATE_RET tuya_voice_proto_audio_request_playmusic(VOID);

OPERATE_RET tuya_voice_proto_audio_collect(IN UINT_T id);

OPERATE_RET tuya_voice_proto_bell_request(IN CONST CHAR_T *bell_data_json);

OPERATE_RET tuya_voice_proto_tts_complete_report(IN CONST CHAR_T *callback_val);

OPERATE_RET tuya_voice_proto_tts_get(IN CONST CHAR_T *tts_content);

OPERATE_RET tuya_voice_proto_devinfo_report(IN CONST CHAR_T *devinfo_json);

OPERATE_RET tuya_voice_proto_common_report(IN CONST CHAR_T *p_data);

OPERATE_RET tuya_voice_proto_thing_config_stop_report(VOID);

OPERATE_RET tuya_voice_proto_thing_config_request_report(VOID);

OPERATE_RET tuya_voice_proto_thing_config_reject_report(VOID);

OPERATE_RET tuya_voice_proto_thing_config_access_count_report(INT_T count);

OPERATE_RET tuya_voice_proto_nick_name_report(TUYA_VOICE_NICK_NAME_OPRT_E mode, CHAR_T *nickname, CHAR_T *pinyin, BOOL_T set_result);

OPERATE_RET tuya_voice_proto_dndmode_report(BOOL_T set_result, INT_T stamp);

OPERATE_RET tuya_voice_proto_dev_status_report(TUYA_VOICE_DEV_STATUS_E status);

OPERATE_RET tuya_voice_proto_online_local_asr_sync(VOID);

OPERATE_RET tuya_voice_proto_trigger_scene(CHAR_T *scene_id);

OPERATE_RET tuya_voice_proto_dndmode_sync(VOID);

OPERATE_RET tuya_voice_proto_nickname_sync(VOID);

OPERATE_RET tuya_voice_proto_voice_pack_sync(VOID);

OPERATE_RET tuya_voice_proto_voice_pack_changed(VOID);
// for websocket use
OPERATE_RET tuya_voice_proto_start(VOID);
OPERATE_RET tuya_voice_proto_stop(VOID);
OPERATE_RET tuya_voice_proto_del_domain_name(VOID);
OPERATE_RET tuya_voice_proto_get_tts_text(IN CONST CHAR_T *p_tts_text);
OPERATE_RET tuya_voice_proto_get_tts_audio(IN CONST CHAR_T *p_session_id, IN CONST CHAR_T *p_tts_text, IN CONST CHAR_T *p_declaimer);
BOOL_T tuya_voice_proto_is_online(VOID);
VOID tuya_voice_proto_disconnect(VOID);
OPERATE_RET tuya_voice_proto_interrupt(VOID);

#ifdef __cplusplus
}
#endif

#endif /* __TUYA_VOICE_PROTOCOL_H__ */
