LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_SRC_FILES := audio_hal.cpp \
    ../../../../frameworks/av/media/libmedia/AudioParameter.cpp
LOCAL_MODULE := audio.primary.java
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_WHOLE_STATIC_LIBRARIES := libaudiohw_legacy
LOCAL_SHARED_LIBRARIES := \
    liblog \
    libcutils \
    libutils \
    libhardware \
    libhardware_legacy \
    libmedia \
    libdl
LOCAL_C_INCLUDES := \
    $(TOPDIR)frameworks/av/include \
    $(TOPDIR)frameworks/av/media/libmedia
LOCAL_CFLAGS := -Wall -Wno-unused-parameter
include $(BUILD_SHARED_LIBRARY)
