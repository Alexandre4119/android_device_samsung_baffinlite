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
#include <signal.h>
#include <stdint.h>
#include <ucontext.h>
#include <unistd.h>
#include <log/log.h>
#include <hardware_legacy/AudioHardwareInterface.h>

#define SAMSUNG_HAL_BLOB "/system/lib/libaudio_primary_java.so"

/* audioserver never leaves a tombstone on this device, so report crashes here. */
static void segv_reporter(int sig, siginfo_t *si, void *uctx)
{
    ucontext_t *uc = (ucontext_t *)uctx;
    void *pc = (void *)(uintptr_t)uc->uc_mcontext.arm_pc;
    Dl_info info;
    info.dli_fname = "?";
    info.dli_fbase = NULL;
    dladdr(pc, &info);
    ALOGE("HAL SEGV sig=%d fault=%p pc=%p %s+0x%lx base=%p lr=%p",
          sig, si->si_addr, pc, info.dli_fname,
          (unsigned long)((uintptr_t)pc - (uintptr_t)info.dli_fbase),
          info.dli_fbase, (void *)(uintptr_t)uc->uc_mcontext.arm_lr);
    _exit(3);
}

__attribute__((constructor)) static void hal_loaded(void)
{
    struct sigaction sa;
    sa.sa_sigaction = segv_reporter;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    ALOGE("audio.primary.java loaded (pid %d)", getpid());
}

/* P's legacy headers declare these stream virtuals but no longer define them. */
namespace android_audio_legacy {

status_t AudioStreamOut::getPresentationPosition(uint64_t *frames, struct timespec *timestamp)
{
    (void)frames;
    (void)timestamp;
    return INVALID_OPERATION;
}

} // namespace android_audio_legacy

extern "C" android_audio_legacy::AudioHardwareInterface *createAudioHardware(void)
{
    ALOGE("createAudioHardware: dlopen %s", SAMSUNG_HAL_BLOB);
    void *handle = dlopen(SAMSUNG_HAL_BLOB, RTLD_NOW | RTLD_GLOBAL);
    if (handle == NULL) {
        ALOGE("cannot load %s: %s", SAMSUNG_HAL_BLOB, dlerror());
        return NULL;
    }
    ALOGE("blob handle = %p", handle);

    typedef android_audio_legacy::AudioHardwareInterface *(*CreateFn)(void);
    CreateFn create = reinterpret_cast<CreateFn>(dlsym(handle, "createAudioHardware"));
    if (create == NULL) {
        ALOGE("no createAudioHardware in %s: %s", SAMSUNG_HAL_BLOB, dlerror());
        return NULL;
    }

    ALOGE("calling blob createAudioHardware");
    android_audio_legacy::AudioHardwareInterface *hw = create();
    ALOGE("Samsung AudioHardwareInterface = %p", hw);
    if (hw != NULL) {
        ALOGE("blob initCheck = %d", hw->initCheck());
    }
    return hw;
}
