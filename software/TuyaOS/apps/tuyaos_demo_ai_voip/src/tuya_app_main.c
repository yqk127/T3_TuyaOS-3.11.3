/**
 * @file tuya_app_main.c
 * @author www.tuya.com
 * @brief tuya_app_main module is used to
 * @version 0.1
 * @date 2022-10-28
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "tuya_cloud_types.h"
#include "tuya_ipc_media_adapter.h"
#include "tuya_ipc_p2p.h"
#include "tuya_svc_netmgr.h"
#if defined(ENABLE_WIFI_SERVICE) && (ENABLE_WIFI_SERVICE == 1)
#include "tuya_iot_wifi_api.h"
#endif
#if defined(ENABLE_WIRED) && (ENABLE_WIRED == 1)
#include "tuya_iot_base_api.h"
#endif
#include "tuya_iot_com_api.h"
#include "tuya_ws_db.h"

#include "tal_system.h"
#include "tal_log.h"
#include "base_event.h"
#include "mf_test.h"
#include "mqc_app.h"
#if defined(ENABLE_LWIP) && (ENABLE_LWIP == 1)
#include "lwip_init.h"
#endif

#include "tkl_audio.h"
#include "uni_log.h"
#include "tuya_p2p_sdk.h"
#include "tuya_ipc_media_stream_event.h"
#include "tuya_g711_utils.h"
#include "tuya_key.h"
/***********************************************************
************************macro define************************
***********************************************************/


//app call device
// #define PID           "oknunr96nhacurod"
// #define UUID        "uuid3326413bb170b05f"
// #define AUTHKEY     "DL0HPBKn0q3tf41odpmntDa60nLbova0"
//device call app
#define PID           "aphuzr7yrsrk0bmn"
#define UUID        "uuid7b5b880b439f6199"
#define AUTHKEY     "hyC7e17NXXcOwA9omcTAQnCaCpaIoswd"
/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
********************function declaration********************
***********************************************************/
#if defined(ENABLE_TUYA_CAMERA) && ENABLE_TUYA_CAMERA == 1
extern VOID_T tuya_ai_camera_init(VOID_T);
#endif
extern size_t p2p_client_num();
extern OPERATE_RET TUYA_IPC_call_app();
extern int reset_netconfig_init(VOID);
extern void tuya_ble_enable_debug(bool enable);
extern uint64_t tuya_p2p_misc_get_current_time_ms();
/***********************************************************
***********************variable define**********************
***********************************************************/
/* app thread handle */
STATIC THREAD_HANDLE ty_app_thread = NULL;
//ipc task handle
STATIC THREAD_HANDLE ty_ipc_thread = NULL;

/***********************************************************
***********************function define**********************
***********************************************************/

OPERATE_RET tuya_ipc_app_start();
VOID TUYA_IPC_APP_rev_audio_cb(IN INT_T device, IN INT_T channel, IN CONST MEDIA_AUDIO_FRAME_T *p_audio_frame);
VOID TUYA_IPC_APP_rev_video_cb(IN INT_T device, IN INT_T channel, IN CONST MEDIA_VIDEO_FRAME_T *p_video_frame);
INT_T TUYA_IPC_p2p_event_cb(IN CONST INT_T device, IN CONST INT_T channel, IN CONST MEDIA_STREAM_EVENT_E event, IN PVOID_T args);

/**
 * @brief SOC device upgrade entry
 *
 * @param[in] fw: firmware info
 *
 * @return OPRT_OK on success. Others on error, please refer to "tuya_error_code.h".
 */
STATIC OPERATE_RET __soc_dev_rev_upgrade_info_cb(IN CONST FW_UG_S *fw)
{
    TAL_PR_DEBUG("SOC Rev Upgrade Info");
    TAL_PR_DEBUG("fw->tp:%d", fw->tp);
    TAL_PR_DEBUG("fw->fw_url:%s", fw->fw_url);
    TAL_PR_DEBUG("fw->fw_hmac:%s", fw->fw_hmac);
    TAL_PR_DEBUG("fw->sw_ver:%s", fw->sw_ver);
    TAL_PR_DEBUG("fw->file_size:%u", fw->file_size);

    return OPRT_OK;
}

/**
 * @brief SOC device cloud state change callback
 *
 * @param[in] status: current status
 *
 * @return none
 */
STATIC VOID_T __soc_dev_status_changed_cb(IN CONST GW_STATUS_E status)
{
    TAL_PR_DEBUG("SOC TUYA-Cloud Status:%d", status);
    return;
}

/**
 * @brief SOC device DP query entry
 *
 * @param[in] dp_qry: DP query list
 *
 * @return none
 */
STATIC VOID_T __soc_dev_dp_query_cb(IN CONST TY_DP_QUERY_S *dp_qry)
{
    UINT32_T index = 0;

    TAL_PR_DEBUG("SOC Rev DP Query Cmd");
    if (dp_qry->cid != NULL) {
        TAL_PR_ERR("soc not have cid.%s", dp_qry->cid);
    }

    if (dp_qry->cnt == 0) {
        TAL_PR_DEBUG("soc rev all dp query");
    } else {
        TAL_PR_DEBUG("soc rev dp query cnt:%d", dp_qry->cnt);
        for (index = 0; index < dp_qry->cnt; index++) {
            TAL_PR_DEBUG("rev dp query:%d", dp_qry->dpid[index]);
            // UserTODO
        }
    }

    return;
}

/**
 * @brief SOC device format command data delivery entry
 *
 * @param[in] dp: obj dp info
 *
 * @return none
 */
STATIC VOID_T __soc_dev_obj_dp_cmd_cb(IN CONST TY_RECV_OBJ_DP_S *dp)
{

    TAL_PR_DEBUG("SOC Rev DP Obj Cmd t1:%d t2:%d CNT:%u", dp->cmd_tp, dp->dtt_tp, dp->dps_cnt);

    // invoke ai toy dp command callback
    // ty_ai_toy_dp_cmd_cb(dp);

    return;
}

/**
 * @brief SOC device transparently transmits command data delivery entry
 *
 * @param[in] dp: raw dp info
 *
 * @return none
 */
STATIC VOID_T __soc_dev_raw_dp_cmd_cb(IN CONST TY_RECV_RAW_DP_S *dp)
{
    TAL_PR_DEBUG("SOC Rev DP Raw Cmd t1:%d t2:%d dpid:%d len:%u", dp->cmd_tp, dp->dtt_tp, dp->dpid, dp->len);

    return;
}

/**
 * @brief  app process when device reset
 *
 * @param[in] type: gateway reset type
 *
 * @return none
 */
STATIC VOID_T __soc_dev_reset_inform_cb(GW_RESET_TYPE_E type)
{
    TAL_PR_DEBUG("reset type %d", type);

    return;
}

STATIC VOID_T tuya_ipc_thread(VOID_T *arg)
{
    TAL_PR_NOTICE("tuya_ipc_thread start");
    tuya_ipc_app_start();
    tal_thread_delete(ty_ipc_thread);
    ty_ipc_thread = NULL;
}
/**
 * @brief SOC external network status change callback
 *
 * @param[in/out] data
 * @return STATIC
 */
STATIC OPERATE_RET __soc_dev_net_status_cb(VOID *data)
{
    STATIC BOOL_T s_syn_all_status = FALSE;

    TAL_PR_DEBUG("network status changed!");
    if (tuya_svc_netmgr_linkage_is_up(LINKAGE_TYPE_DEFAULT)) {
        TAL_PR_DEBUG("linkage status changed, current status is up");
        if (get_mqc_conn_stat()) {
            TAL_PR_DEBUG("mqtt is connected!");

            if (FALSE == s_syn_all_status) {
                s_syn_all_status = TRUE;
            }
            // UserTODO
            TAL_PR_DEBUG("start to create ipc task");
            THREAD_CFG_T thrd_param = {8192, THREAD_PRIO_2, "tuya_ipc_thread"};
            tal_thread_create_and_start(&ty_ipc_thread, NULL, NULL, tuya_ipc_thread, NULL, &thrd_param);
        }
    } else {
        TAL_PR_DEBUG("linkage status changed, current status is down");

        // UserTODO
    }

    return OPRT_OK;
}

STATIC OPERATE_RET __soc_dev_reset_cb(VOID *data)
{
    __soc_dev_reset_inform_cb((GW_RESET_TYPE_E)data);
    tal_system_reset();
    return OPRT_OK;
}
UCHAR_T tmp_pcm[1600] = {0};
static INT_T p2p_frame_put(TKL_AUDIO_FRAME_INFO_T *pframe)
{
    if(p2p_client_num() <= 0)
    {
        return ;
    }
    MEDIA_FRAME_T media_frame = {0};
    media_frame.type = E_AUDIO_FRAME;
    media_frame.p_buf = pframe->pbuf;
    media_frame.size = pframe->buf_size;
    media_frame.pts = tuya_p2p_misc_get_current_time_ms();
    media_frame.timestamp = tuya_p2p_misc_get_current_time_ms();

    size_t encode_size = 0;
    memset(tmp_pcm, 0, sizeof(tmp_pcm));
    int ret = tuya_g711_encode(TUYA_G711_MU_LAW, media_frame.p_buf, media_frame.size, tmp_pcm, &encode_size);
    if (ret != 0) {
        TAL_PR_ERR("g711 encode failed, %d", ret);
        return OPRT_COM_ERROR;
    }
    // PR_DEBUG("g711 encode success, src data size %d encode size %d", media_frame.size, encode_size);
    media_frame.p_buf = tmp_pcm;
    media_frame.size = encode_size;

    int rt = TUYA_APP_Put_Audio_Frame(&media_frame);
    if (rt != OPRT_OK) {
        TAL_PR_ERR("TUYA_APP_Put_Audio_Frame failed: %d", rt);
    }
    else{
        // TAL_PR_DEBUG("TUYA_APP_Put_Audio_Frame success: src data size %d ", pframe->buf_size);
    }
}
/**
 * @brief SOC device initialization
 *
 * @param[in] none
 *
 * @return OPRT_OK on success. Others on error, please refer to "tuya_error_code.h".
 */
OPERATE_RET __soc_device_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    ty_subscribe_event(EVENT_RESET, "quickstart", __soc_dev_reset_cb, SUBSCRIBE_TYPE_EMERGENCY);
    ty_subscribe_event(EVENT_LINK_UP, "quickstart", __soc_dev_net_status_cb, SUBSCRIBE_TYPE_NORMAL);
    ty_subscribe_event(EVENT_LINK_DOWN, "quickstart", __soc_dev_net_status_cb, SUBSCRIBE_TYPE_NORMAL);
    ty_subscribe_event(EVENT_MQTT_CONNECTED, "quickstart", __soc_dev_net_status_cb, SUBSCRIBE_TYPE_NORMAL);

#if (defined(UUID) && defined(AUTHKEY))
#ifndef ENABLE_KV_FILE
    ws_db_init_mf();
#endif
    /* Set authorization information
     * Note that if you use the default authorization information of the code, there may be problems of multiple users and conflicts,
     * so try to use all the authorizations purchased from the tuya iot platform.
     * Buying guide: https://developer.tuya.com/cn/docs/iot/lisence-management?id=Kb4qlem97idl0.
     * You can also apply for two authorization codes for free in the five-step hardware development stage of the Tuya IoT platform.
     * Authorization information can also be written through the production testing tool.
     * When the production testing function is started and the authorization is burned with the Tuya Cloud module tool,
     * please comment out this piece of code.
     */
#ifdef ENABLE_WIFI_SERVICE
    WF_GW_PROD_INFO_S prod_info = {UUID, AUTHKEY};
    TUYA_CALL_ERR_RETURN(tuya_iot_set_wf_gw_prod_info(&prod_info));
#else
    GW_PROD_INFO_S prod_info = {UUID, AUTHKEY};
    TUYA_CALL_ERR_RETURN(tuya_iot_set_gw_prod_info(&prod_info));
#endif

#else
    /*authorization is burned with the Tuya Cloud module tool
     *If you want to get the specific details, such as GPIO TEST,
     *please refer to the tuyaos_demo_examples -> src/examples/service_mf_test.*/
    MF_IMPORT_INTF_S intf = {0};

    intf.uart_init = mf_uart_init_callback;
    intf.uart_free = mf_uart_free_callback;
    intf.uart_send = mf_uart_send_callback;
    intf.uart_recv = mf_uart_recv_callback;

    intf.mf_user_product_test = mf_user_product_test_callback;
    intf.user_callback = mf_user_callback;
    intf.user_enter_mf_callback = mf_user_enter_mf_callback;

    TUYA_CALL_ERR_RETURN(mf_init(&intf, APP_BIN_NAME, USER_SW_VER, TRUE));

    TAL_PR_NOTICE("mf_init successfully");
#endif

    // TODO: OEM firmware: need recovery para form json config

#if (defined(ENABLE_PRODUCT_AUTOTEST) && (ENABLE_PRODUCT_AUTOTEST == 1))
    if (prodtest_ssid_scan(500)) {
        TAL_PR_NOTICE("prodtest_ssid_scan");
        return;
    }
    TAL_PR_NOTICE("prodtest_ssid_scan ignored");
#endif

    // set wifi dtim 3
    tal_cpu_set_lp_mode(TRUE);
    tal_wifi_set_lps_dtim(3);
    tal_cpu_lp_disable();
    tal_wifi_lp_disable();

    /* Initialize TuyaOS product information */
    TY_IOT_CBS_S iot_cbs = {0};
    iot_cbs.gw_status_cb    = __soc_dev_status_changed_cb;
    iot_cbs.gw_ug_cb        = __soc_dev_rev_upgrade_info_cb;
    iot_cbs.gw_reset_cb     = __soc_dev_reset_inform_cb;
    iot_cbs.dev_obj_dp_cb   = __soc_dev_obj_dp_cmd_cb;
    iot_cbs.dev_raw_dp_cb   = __soc_dev_raw_dp_cmd_cb;
    iot_cbs.dev_dp_query_cb = __soc_dev_dp_query_cb;

#ifdef ENABLE_WIFI_SERVICE
#ifdef PID
    TUYA_CALL_ERR_RETURN(tuya_iot_wf_soc_dev_init(GWCM_OLD, WF_START_AP_FIRST, &iot_cbs, PID, USER_SW_VER));
#else
    tuya_iot_oem_set(TRUE);
    TUYA_CALL_ERR_RETURN(tuya_iot_wf_soc_dev_init_param(GWCM_OLD, WF_START_AP_FIRST, &iot_cbs, GFW_FIRMWARE_KEY, GFW_FIRMWARE_KEY, USER_SW_VER));
#endif
#ifdef ENABLE_WIRED
    // init wired linkage
    TUYA_CALL_ERR_RETURN(tuya_svc_wired_init());
#endif
#else
    TUYA_CALL_ERR_RETURN(tuya_iot_soc_init(&iot_cbs, PID, USER_SW_VER));
#endif

    tuya_ble_enable_debug(false);

    /* AI toy initialization */
    TUYA_CALL_ERR_RETURN(log_seq_set_enable(FALSE));    // disable log sequence, 减少flash写入操作
    // TUYA_CALL_ERR_RETURN(ty_ai_toy_init(&ai_toy_cfg));
    TKL_AUDIO_CONFIG_T audio_config;
    memset(&audio_config, 0, sizeof(TKL_AUDIO_CONFIG_T));
    audio_config.enable                 = 1;      //! enable aec
    audio_config.ai_chn                 = 0;
    audio_config.sample                 = TKL_AUDIO_SAMPLE_8K;
    audio_config.spk_sample             = TKL_AUDIO_SAMPLE_8K;
    audio_config.datebits               = TKL_AUDIO_DATABITS_16;
    audio_config.channel                = TKL_AUDIO_CHANNEL_MONO;
    audio_config.codectype              = TKL_CODEC_AUDIO_PCM;
    audio_config.card                   = TKL_AUDIO_TYPE_BOARD;
    audio_config.spk_gpio               = TUYA_GPIO_NUM_28;
    audio_config.spk_gpio_polarity      = TUYA_GPIO_LEVEL_LOW;
    audio_config.put_cb                 = p2p_frame_put;
    tkl_ai_init(&audio_config, 0);
    tkl_ai_start(0, 0);

    tkl_ai_set_vol(TKL_AUDIO_TYPE_BOARD, 0, 40);

    return 0;
}

void app_key_init(void);
STATIC VOID_T user_main(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    /* Initialization, because DB initialization takes a long time,
     * which affects the startup efficiency of some devices,
     * so special processing is performed during initialization to delay initialization of DB
     */
#if OPERATING_SYSTEM == SYSTEM_LINUX
    rt= system("mkdir -p ./tuya_db_files/");
    TUYA_CALL_ERR_LOG(tuya_iot_init_params("./tuya_db_files/", NULL));
#else
    ty_subscribe_event(EVENT_INIT, "iot inited", OnIotInited, 0);
    TY_INIT_PARAMS_S init_param = {0};
    init_param.init_db = TRUE;
    strcpy(init_param.sys_env, TARGET_PLATFORM);
    TUYA_CALL_ERR_LOG(tuya_iot_init_params(NULL, &init_param));
#endif

    TAL_PR_NOTICE("sdk_info:%s", tuya_iot_get_sdk_info());                        /* print SDK information */
    // TAL_PR_NOTICE("name:%s:%s", APP_BIN_NAME, USER_SW_VER);                       /* print the firmware name and version */
    TAL_PR_NOTICE("firmware compiled at %s %s", __DATE__, __TIME__);              /* print firmware compilation time */
    TAL_PR_NOTICE("system reset reason:[%d]", tal_system_get_reset_reason(NULL)); /* print system reboot causes */

    tal_log_set_manage_attr(TAL_LOG_LEVEL_DEBUG);
    // tal_log_set_manage_attr(TAL_LOG_LEVEL_INFO);

#if defined(ENABLE_TUYA_UI) && ENABLE_TUYA_UI == 1
    tuya_ai_display_init();
#endif

    /* Initialization device */
    TAL_PR_DEBUG("device_init in");
    TUYA_CALL_ERR_LOG(__soc_device_init());

#if defined(T5AI_BOARD_EVB) && T5AI_BOARD_EVB == 1
    TUYA_CALL_ERR_LOG(tuya_ai_toy_battery_init());
#endif

#if defined(ENABLE_TUYA_CAMERA) && ENABLE_TUYA_CAMERA == 1
    tuya_ai_camera_init();
#endif
    TUYA_IPC_call_init();
    app_key_init();
    return;
}

/**
* @brief  task thread
*
* @param[in] arg:Parameters when creating a task
* @return none
*/
STATIC VOID_T tuya_app_thread(VOID_T *arg)
{
    tuya_base_utilities_init();

    /* Initialization LWIP first!!! */
#if defined(ENABLE_LWIP) && (ENABLE_LWIP == 1)
    TUYA_LwIP_Init();
#endif

    reset_netconfig_init();

    user_main();

    tal_thread_delete(ty_app_thread);
    ty_app_thread = NULL;
}

/**
 * @brief user entry function
 *
 * @param[in] none:
 *
 * @return none
 */
#if OPERATING_SYSTEM == SYSTEM_LINUX
INT_T main(INT_T argc, CHAR_T **argv)
#else
VOID_T tuya_app_main(VOID)
#endif
{
    extern VOID_T tkl_system_psram_malloc_force_set(BOOL_T enable);
    tkl_system_psram_malloc_force_set(TRUE);

    THREAD_CFG_T thrd_param = {4096, THREAD_PRIO_2, "tuya_app_main"};
    tal_thread_create_and_start(&ty_app_thread, NULL, NULL, tuya_app_thread, NULL, &thrd_param);
#if OPERATING_SYSTEM == SYSTEM_LINUX
    while (1) {
        tal_system_sleep(1000);
    }
#endif
}

OPERATE_RET tuya_ipc_app_start()
{
    OPERATE_RET ret = OPRT_OK;

    TUYA_IPC_SDK_VAR_S sdkVar = {0};

    //初始化Adapter中间件
    sdkVar.media_var.on_recv_video_cb = TUYA_IPC_APP_rev_video_cb;
    sdkVar.media_var.on_recv_audio_cb = TUYA_IPC_APP_rev_audio_cb;

    sdkVar.media_info.stream_enable[E_IPC_STREAM_VIDEO_MAIN] = FALSE;    /* Whether to enable local HD video streaming */
    sdkVar.media_info.video_fps[E_IPC_STREAM_VIDEO_MAIN] = 25;  /* FPS */
    sdkVar.media_info.video_gop[E_IPC_STREAM_VIDEO_MAIN] = 25;  /* GOP */
    sdkVar.media_info.video_bitrate[E_IPC_STREAM_VIDEO_MAIN] = TUYA_VIDEO_BITRATE_1M; /* Rate limit */
    sdkVar.media_info.video_width[E_IPC_STREAM_VIDEO_MAIN] = 480; /* Single frame resolution of width*/
    sdkVar.media_info.video_height[E_IPC_STREAM_VIDEO_MAIN] = 480;/* Single frame resolution of height */
    sdkVar.media_info.video_freq[E_IPC_STREAM_VIDEO_MAIN] = 90000; /* Clock frequency */
    sdkVar.media_info.video_codec[E_IPC_STREAM_VIDEO_MAIN] = TUYA_CODEC_VIDEO_H264; /* Encoding format */
    /* Audio stream configuration.
    Note: The internal P2P preview, cloud storage, and local storage of the SDK are all use E_IPC_STREAM_AUDIO_MAIN data. */
    /*本地上传音频的参数*/
    sdkVar.media_info.stream_enable[E_IPC_STREAM_AUDIO_MAIN] = TRUE;         /* Whether to enable local sound collection */
    sdkVar.media_info.audio_codec[E_IPC_STREAM_AUDIO_MAIN] = TUYA_CODEC_AUDIO_G711U;/* Encoding format */
    sdkVar.media_info.audio_sample [E_IPC_STREAM_AUDIO_MAIN]= TUYA_AUDIO_SAMPLE_8K;/* Sampling Rate */
    sdkVar.media_info.audio_databits [E_IPC_STREAM_AUDIO_MAIN]= TUYA_AUDIO_DATABITS_16;/* Bit width */
    sdkVar.media_info.audio_channel[E_IPC_STREAM_AUDIO_MAIN]= TUYA_AUDIO_CHANNEL_MONO;/* channel */
    sdkVar.media_info.audio_fps[E_IPC_STREAM_AUDIO_MAIN] = 25;/* Fragments per second */

    //初始化P2P组件
    sdkVar.media_adatper_info.on_event_cb = TUYA_IPC_p2p_event_cb;
    sdkVar.media_adatper_info.on_ai_result_cb = 0;
    sdkVar.media_adatper_info.low_power = 1;
    sdkVar.media_adatper_info.max_client_num = 1;
    sdkVar.media_adatper_info.def_live_mode = TRANS_DEFAULT_STANDARD;
    sdkVar.media_adatper_info.recv_buffer_size = 16*1024;

    TUYA_APP_Start(&sdkVar);

    return 0;
}

// OPERATE_RET tuya_ipc_app_end()
// {
//     TUYA_APP_End();
//     return 0;
// }

UCHAR_T rev_pcm[1600] = {0};
VOID TUYA_IPC_APP_rev_audio_cb(IN INT_T device, IN INT_T channel, IN CONST MEDIA_AUDIO_FRAME_T *p_audio_frame)
{

    PR_TRACE("Rev Audio. size:[%u] audio_codec:[%d] audio_sample:[%d] audio_databits:[%d] audio_channel:[%d]\n",p_audio_frame->buf_len,
             p_audio_frame->audio_codec, p_audio_frame->audio_sample, p_audio_frame->audio_databits, p_audio_frame->audio_channel);

    size_t decode_size = 0;
    memset(rev_pcm, 0, sizeof(rev_pcm));
    int rt = tuya_g711_decode(TUYA_G711_MU_LAW, p_audio_frame->p_audio_buf, p_audio_frame->buf_len, rev_pcm, &decode_size);
    if (rt != 0) {
        PR_ERR("g711 decode failed, %d", rt);
        return ;
    }
    // PR_DEBUG("g711 decode success, src data size %d decode size %d", p_audio_frame->buf_len, decode_size);
    TKL_AUDIO_FRAME_INFO_T frame = {0};
    frame.pbuf = (CHAR_T *)rev_pcm;
    frame.used_size = decode_size;
    int ret = tkl_ao_put_frame(0, 0, NULL, &frame);
    if(ret != OPRT_OK) {
        PR_ERR("tkl_ao_put_frame failed, ret=%d", ret);
        return 0;
    }

    return;
}

VOID TUYA_IPC_APP_rev_video_cb(IN INT_T device, IN INT_T channel, IN CONST MEDIA_VIDEO_FRAME_T *p_video_frame)
{
    PR_INFO("Rev video. size:[%u] video_codec:[%d] video_frame_type:[%d]\n", p_video_frame->buf_len, p_video_frame->video_codec, p_video_frame->video_frame_type);
    return;
}

INT_T TUYA_IPC_p2p_event_cb(IN CONST INT_T device, IN CONST INT_T channel, IN CONST MEDIA_STREAM_EVENT_E event, IN PVOID_T args)
{
    int ret = 0;
    PR_DEBUG("p2p rev event cb=[%d] ", event);

    switch (event)
    {
       case MEDIA_STREAM_LIVE_VIDEO_START:
        {
            C2C_TRANS_CTRL_VIDEO_START * parm = (C2C_TRANS_CTRL_VIDEO_START *)args;
            PR_DEBUG("chn[%u] video start",parm->channel);
            break;
        }
        case MEDIA_STREAM_LIVE_VIDEO_STOP:
        {
            C2C_TRANS_CTRL_VIDEO_STOP * parm = (C2C_TRANS_CTRL_VIDEO_STOP *)args;
            PR_DEBUG("chn[%u] video stop",parm->channel);
            break;
        }
        case MEDIA_STREAM_LIVE_AUDIO_START:
        {
            C2C_TRANS_CTRL_AUDIO_START * parm = (C2C_TRANS_CTRL_AUDIO_START *)args;
            PR_DEBUG("chn[%u] audio start",parm->channel);
            break;
        }
        case MEDIA_STREAM_LIVE_AUDIO_STOP:
        {
            C2C_TRANS_CTRL_AUDIO_STOP * parm = (C2C_TRANS_CTRL_AUDIO_STOP *)args;
            PR_DEBUG("chn[%u] audio stop",parm->channel);
            break;
        }
        case MEDIA_STREAM_SPEAKER_START:
        {
            PR_DEBUG("enbale audio speaker");
            //TUYA_APP_Enable_Speaker_CB(TRUE);
            break;
        }
        case MEDIA_STREAM_SPEAKER_STOP:
        {
            PR_DEBUG("disable audio speaker");
            //TUYA_APP_Enable_Speaker_CB(FALSE);
            break;
        }
        // case MEDIA_STREAM_DISPLAY_START:
        // {
        //     PR_DEBUG("enable video display");
        //     break;
        // }
        // case MEDIA_STREAM_DISPLAY_STOP:
        // {
        //     PR_DEBUG("disable video display");
        //     break;
        // } 
    }
    return ret;
}

#if defined(ENABLE_TUYA_CAMERA) && ENABLE_TUYA_CAMERA == 1
#include "tkl_video_enc.h"
static INT_T ai_toy_h264_cb(TKL_VENC_FRAME_T *pframe)
{
    int rt = 0;
    if(p2p_client_num() <= 0)
    {
        return ;
    }

    MEDIA_FRAME_T frame;
    frame.type = pframe->frametype;
    frame.p_buf = pframe->pbuf;
    frame.size = pframe->buf_size;
    frame.pts = tuya_p2p_misc_get_current_time_ms();
    frame.timestamp = tuya_p2p_misc_get_current_time_ms();
    rt = TUYA_APP_Put_Video_Frame(&frame);
    TAL_PR_TRACE("__h264_cb frame size %d, rt = %d", pframe->buf_size, rt);

    return 0;
}


VOID_T tuya_ai_camera_init(VOID_T)
{
    TKL_VENC_CONFIG_T h264_config;
    // DVP:0, UVC:1
    h264_config.enable_h264_pipeline = 0; // dvp
    h264_config.put_cb = ai_toy_h264_cb;
    tkl_venc_init(0, &h264_config, 0);

    // dvp
    TKL_VI_CONFIG_T vi_config;
    TKL_VI_EXT_CONFIG_T ext_conf;

    ext_conf.type = TKL_VI_EXT_CONF_CAMERA;
    ext_conf.camera.camera_type = TKL_VI_CAMERA_TYPE_DVP;
    ext_conf.camera.fmt = TKL_CODEC_VIDEO_MJPEG;

    ext_conf.camera.power_pin = TUYA_GPIO_NUM_51;
    ext_conf.camera.active_level = TUYA_GPIO_LEVEL_HIGH;
    ext_conf.camera.i2c.clk = TUYA_GPIO_NUM_13;
    ext_conf.camera.i2c.sda = TUYA_GPIO_NUM_15;

    vi_config.isp.width = 480;
    vi_config.isp.height = 480;
    vi_config.isp.fps = 25;

    vi_config.pdata = &ext_conf;

    tkl_vi_init(&vi_config, 0);
    TAL_PR_DEBUG("----- dvp end\r\n");
}
#endif
#define LONG_KEY_TIME 400
STATIC VOID __voip_input_key(UINT_T port, PUSH_KEY_TYPE_E type, INT_T cnt)
{
    PR_DEBUG("------key evt: %d call app", type);
    if(type == NORMAL_KEY)
    {
        TUYA_IPC_call_app();
    }
}
void app_key_init(void)
{
    int rt = 0;
    // init gpio
    TUYA_GPIO_BASE_CFG_T key_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH
    };

    int trigger_pin_io = TUYA_GPIO_NUM_12;
    KEY_USER_DEF_S trigger_pin;
    trigger_pin.port                = trigger_pin_io;
    trigger_pin.low_level_detect    = TRUE;
    trigger_pin.lp_tp               = LP_ONCE_TRIG;
    trigger_pin.long_key_time       = LONG_KEY_TIME;
    trigger_pin.seq_key_detect_time = 200;
    trigger_pin.call_back           = __voip_input_key;
    key_init(NULL, 0, 20);
    reg_proc_key(&trigger_pin);
    TUYA_CALL_ERR_LOG(tkl_gpio_init(trigger_pin_io, &key_cfg));
    TUYA_CALL_ERR_LOG(tkl_gpio_irq_enable(trigger_pin_io));

    TAL_PR_DEBUG("tkl_gpio_init %d", trigger_pin_io);
    // key init
}