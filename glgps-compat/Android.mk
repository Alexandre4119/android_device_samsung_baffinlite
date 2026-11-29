LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)

LOCAL_SRC_FILES := glgps-compat.cpp

# SensorManager lived in libgui until Android 8; in 9 it is in libsensor
LOCAL_SHARED_LIBRARIES := \
    libgui \
    libsensor \
    libutils \
    liblog

LOCAL_C_INCLUDES += \
    frameworks/native/libs/sensor/include \
    frameworks/native/include

LOCAL_MODULE := libglgps-compat
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)
