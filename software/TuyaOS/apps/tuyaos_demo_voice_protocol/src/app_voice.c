#include "speaker_upload.h"
#include "tuya_voice_protocol.h"
#include "wav_encode.h"
#include "base_event.h"
#include "uni_log.h"
#include "weather_pcm.h"
#include "tal_system.h"
#include "tal_thread.h"

STATIC VOID __voice_sync_audio_cb(VOID)
{
    PR_DEBUG("device recv cloud sync audio progress");
    //在播放音乐过程中被打断，上报打断前的播放进度，可实现继续播放
    //不需要此功能的可无需关心该回调
    //tuya_speaker_mqtt_sync_audio_progress();
}
STATIC VOID __voice_tts_cb(TUYA_VOICE_TTS_S *tts)
{
    PR_DEBUG("__voice_tts_cb");
    // 云端tts没有完全迁移，有部分tts通过mqtt下发url还是会走这里
    // keep_session && message_id && callback_val 还是需要在这里处理
    PR_DEBUG("tts url: %s, format %d, keep_session %d, task_type %d, session_id %s, message_id %s, callback_val %s",
            tts->url, tts->format, tts->keep_session, tts->task_type, tts->session_id, tts->message_id, tts->callback_val);

    /* 实际应用中在tts播放结束后调用 */
    if (tts->callback_val[0] != '\0') {
        tuya_voice_proto_tts_complete_report(tts->callback_val);
    }
}

STATIC VOID __voice_music_cb(TUYA_VOICE_MEDIA_S *media)
{
    PR_DEBUG("%s", __func__);

    // 云端下发的媒体资源
    INT_T i;
    for(i=0; i<media->src_cnt; i++) {
        PR_DEBUG("music id: %u, url %s", media->src_array[i].id, media->src_array[i].url);
    }
}

STATIC VOID __voice_custom_cb(CHAR_T *type, ty_cJSON *json)
{
    PR_DEBUG("%s", __func__);
    PR_DEBUG("type: %s", type);
}

STATIC VOID __voice_process_code_cb(TUYA_VOICE_PROCESS_CODE_E code)
{
    PR_DEBUG("%s", __func__);
    PR_DEBUG("%s: code %d", __func__, code);
}

STATIC VOID __voice_thing_config_cb(TUYA_VOICE_THING_CONFIG_MODE_E mode, CHAR_T *token, UINT_T timeout)
{
    PR_DEBUG("%s", __func__);
    PR_DEBUG("thing config, mode: %d, token: %s, timeout: %d", mode, token, timeout);
}

STATIC VOID __voice_nick_name_cb(TUYA_VOICE_NICK_NAME_OPRT_E mode, CHAR_T *nickname, CHAR_T *pinyin)
{
    BOOL_T set_result = FALSE;
    PR_DEBUG("%s", __func__);
    PR_DEBUG("set nick name, mode: %d, nickname: %s, pinyin: %s", mode, nickname, pinyin);

    if (TUYA_VOICE_NICK_NAME_OPRT_SET == mode) {

    } else if (TUYA_VOICE_NICK_NAME_OPRT_DEL == mode){

    }
    set_result = TRUE;
    tuya_voice_proto_nick_name_report(mode, nickname, pinyin, set_result);
}

//勿扰模式
STATIC VOID __voice_dnd_mode(BOOL_T enable, CHAR_T *start_time, CHAR_T *end_time, INT_T stamp)
{
    PR_DEBUG("%s", __func__);
    PR_DEBUG("dnd enable %d, start_time %s, end_time %s, stamp %d",
            enable, start_time, end_time, stamp);
}

//通过EZ配网入网的wifi设备个数，没有可以不用关注
STATIC VOID __voice_subdev_access_cb(INT_T count)
{
    PR_DEBUG("%s", __func__);
    PR_DEBUG("count %d", count);
}

//通过ws下发的tts二进制音频流，格式为MP3
STATIC VOID __voice_tts_stream_cb(TUYA_VOICE_STREAM_E type, UCHAR_T *data, INT_T len)
{
    PR_DEBUG("%s", __func__);
    PR_DEBUG("type %d, len %d", type, len);
}

STATIC INT_T __sdk_run(VOID *data)
{
    PR_DEBUG("%s", __func__);
    tuya_voice_proto_stop();
    tuya_voice_proto_start();
    return 0;
}

STATIC VOID_T app_voice_task(VOID_T *args)
{
#define PCM_100MS_LEN   (1600 * 2)
    PR_ERR("%s start", __func__);
    BOOL_T is_uploaded = FALSE;
    UCHAR_T *p_data = weather_data;
    INT_T pos = 0, len;
    while(1) {
        if (FALSE == tuya_voice_proto_is_online()) {
            tal_system_sleep(1000 * 5);
            continue;
        }

        if (is_uploaded == FALSE) {
            is_uploaded = TRUE;
            if (OPRT_OK != speaker_intf_upload_media_start("")) {
                PR_ERR("speaker_intf_upload_media_start failed");
                break;
            }

            while(pos < weather_size) {
                len = weather_size - pos > PCM_100MS_LEN? PCM_100MS_LEN: weather_size - pos;
                speaker_intf_upload_media_send(p_data + pos, len);
                pos += len;
                tal_system_sleep(100);
            }

            if (OPRT_OK != speaker_intf_upload_media_stop(FALSE)) {
                PR_ERR("speaker_intf_upload_media_stop failed");
                break;
            }
        }

        tal_system_sleep(1000);
    }
}

OPERATE_RET app_voice_init(VOID)
{
    OPERATE_RET op_ret = OPRT_OK;
    SPEAKER_UPLOAD_CONFIG_S config = SPEAKER_UPLOAD_CONFIG_FOR_SPEEX();
    config.params.encode_type = TUYA_VOICE_AUDIO_FORMAT_WAV;
    op_ret = speaker_intf_upload_init(&config);
    if (OPRT_OK != op_ret) {
        PR_ERR("speaker_intf_upload_init failed: %d", op_ret);
        return op_ret;
    }
    op_ret = speaker_intf_encode_register(&global_tuya_wav_encoder);
    if (OPRT_OK != op_ret) {
        PR_ERR("speaker_intf_encode_register failed: %d", op_ret);
        return op_ret;
    }
    
    TUYA_VOICE_CBS_S speaker_cloud_cbs;

    // 语音501协议注册
    memset(&speaker_cloud_cbs, 0x0, sizeof(TUYA_VOICE_CBS_S));
    speaker_cloud_cbs.tuya_voice_audio_sync = __voice_sync_audio_cb;
    speaker_cloud_cbs.tuya_voice_play_tts = __voice_tts_cb;
    speaker_cloud_cbs.tuya_voice_play_audio = __voice_music_cb;
    speaker_cloud_cbs.tuya_voice_custom = __voice_custom_cb;
    speaker_cloud_cbs.tuya_voice_cloud_code_process = __voice_process_code_cb;
    speaker_cloud_cbs.tuya_voice_thing_config = __voice_thing_config_cb;
    speaker_cloud_cbs.tuya_voice_nick_name = __voice_nick_name_cb;
    speaker_cloud_cbs.tuya_voice_dnd_mode = __voice_dnd_mode;
    speaker_cloud_cbs.tuya_voice_subdev_access = __voice_subdev_access_cb;
    speaker_cloud_cbs.tuya_voice_tts_stream =  __voice_tts_stream_cb;
    op_ret = tuya_voice_proto_init(&speaker_cloud_cbs);
    if (OPRT_OK != op_ret) {
        PR_ERR("tuya_voice_proto_init failed: %d", op_ret);
        return op_ret;
    }

    op_ret = ty_subscribe_event(EVENT_RUN, "app_voice", __sdk_run, 0);
    if (OPRT_OK != op_ret) {
        PR_ERR("ty_subscribe_event failed: %d", op_ret);
        return op_ret;
    }

    OPERATE_RET rt = OPRT_OK;
    THREAD_HANDLE voice_task_handle;
    THREAD_CFG_T thread_cfg = {
        .thrdname = "voice_task",
        .priority = THREAD_PRIO_6,
        .stackDepth = 4096
    };
    TUYA_CALL_ERR_LOG(tal_thread_create_and_start(&voice_task_handle, NULL, NULL, app_voice_task, NULL, &thread_cfg));
    return OPRT_OK;
}
