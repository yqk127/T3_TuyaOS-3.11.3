/*
wav_encode.h
Copyright(C),2018-2020, 涂鸦科技 www.tuya.comm
*/

#ifndef WAV_ENCODE_H
#define WAV_ENCODE_H

#include "speaker_upload.h"
#include "tuya_cloud_types.h"
#include "tuya_cloud_error_code.h"

#define WAV_ENCODE_BUFFER_LEN   (0)

#ifdef __cplusplus
extern "C" {
#endif

OPERATE_RET wav_encode_init(VOID *p_wav_encoder);

extern SPEAKER_MEDIA_ENCODER_S global_tuya_wav_encoder;

#ifdef __cplusplus
}
#endif

#endif /** !WAV_ENCODE_H */

