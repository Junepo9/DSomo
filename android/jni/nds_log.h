#ifndef DSOMO_NDS_LOG_H
#define DSOMO_NDS_LOG_H

#ifdef NDEBUG
#define NDS_LOGE(...) ((void)0)
#define NDS_LOGW(...) ((void)0)
#define NDS_LOGI(...) ((void)0)
#else
#include <android/log.h>
#ifndef NDS_LOG_TAG
#define NDS_LOG_TAG "NDS-Emu"
#endif
#define NDS_LOGE(...) \
    __android_log_print(ANDROID_LOG_ERROR, NDS_LOG_TAG, __VA_ARGS__)
#define NDS_LOGW(...) \
    __android_log_print(ANDROID_LOG_WARN, NDS_LOG_TAG, __VA_ARGS__)
#define NDS_LOGI(...) \
    __android_log_print(ANDROID_LOG_INFO, NDS_LOG_TAG, __VA_ARGS__)
#endif

#endif
