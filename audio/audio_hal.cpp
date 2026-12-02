/*
 * Android 9 legacy audio HAL for the Samsung BCM23550 audio blob.
 *
 * The stock audio.primary.java.so was built for Android 4.2: it contains a
 * libhardware_legacy audio_hw_hal wrapper plus the Samsung ALSA implementation,
 * so the audio_hw_device function table it publishes follows the 4.2 layout.
 * Android 9 reads that table with its own, longer layout and calls a slot the
 * blob never filled, which killed audioserver at 0x0 while loading the primary
 * module.
 *
 * This HAL is built from the platform own audio_hw_hal.cpp, which publishes a
 * correct Android 9 table, and forwards the legacy AudioHardwareInterface entry
 * point to the blob, which is shipped next to it as a plain library.
 */
#define LOG_TAG "audio.primary.java"
#include <dlfcn.h>
#include <log/log.h>
#include <hardware_legacy/AudioHardwareInterface.h>

#define SAMSUNG_HAL_BLOB "/system/lib/libaudio_primary_java.so"

extern "C" android_audio_legacy::AudioHardwareInterface *createAudioHardware(void)
{
    void *handle = dlopen(SAMSUNG_HAL_BLOB, RTLD_NOW | RTLD_GLOBAL);
    if (handle == NULL) {
        ALOGE("cannot load %s: %s", SAMSUNG_HAL_BLOB, dlerror());
        return NULL;
    }

    typedef android_audio_legacy::AudioHardwareInterface *(*CreateFn)(void);
    CreateFn create = reinterpret_cast<CreateFn>(dlsym(handle, "createAudioHardware"));
    if (create == NULL) {
        ALOGE("no createAudioHardware in %s: %s", SAMSUNG_HAL_BLOB, dlerror());
        return NULL;
    }

    android_audio_legacy::AudioHardwareInterface *hw = create();
    ALOGI("Samsung AudioHardwareInterface = %p", hw);
    if (hw != NULL) {
        ALOGI("blob initCheck = %d", hw->initCheck());
    }
    return hw;
}
