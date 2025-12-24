#ifndef __TUYA_P2P_SDK_H__
#define __TUYA_P2P_SDK_H__

#include "tuya_ipc_media.h"
#include "tuya_ipc_media_stream.h"

typedef struct tagTuyaIpcSdkVar
{
    TUYA_IPC_MEDIA_ADAPTER_VAR_T media_var;
    IPC_MEDIA_INFO_T media_info;
    MEDIA_STREAM_VAR_T media_adatper_info;
}TUYA_IPC_SDK_VAR_S;

//开始P2P功能
OPERATE_RET TUYA_APP_Start(TUYA_IPC_SDK_VAR_S *pSdkVar);
//结束P2P功能
OPERATE_RET TUYA_APP_End();
//输入视频，用于发送
OPERATE_RET TUYA_APP_Put_Video_Frame(IN CONST MEDIA_FRAME_T *p_frame);
//输入音频，用于发送
OPERATE_RET TUYA_APP_Put_Audio_Frame(IN CONST MEDIA_FRAME_T *p_frame);
//在tuya_iot_init_params函数前调用ty_subscribe_event(EVENT_INIT, "iot inited", OnIotInited, 0);语句进行注册
OPERATE_RET OnIotInited(void *data);


#endif
