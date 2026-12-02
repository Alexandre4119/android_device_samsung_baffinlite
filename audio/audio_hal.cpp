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

/*
 * The blob was linked against Android 4.2 libutils, which still exported the
 * reserved VectorImpl padding symbols. They are plain ABI placeholders, so
 * empty definitions let the blob resolve and load.
 */
extern "C" {
void vec_reserved_1() __asm__("_ZN7android10VectorImpl19reservedVectorImpl1Ev");
void vec_reserved_1() {}
void svec_reserved_1() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl1Ev");
void svec_reserved_1() {}
void vec_reserved_2() __asm__("_ZN7android10VectorImpl19reservedVectorImpl2Ev");
void vec_reserved_2() {}
void svec_reserved_2() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl2Ev");
void svec_reserved_2() {}
void vec_reserved_3() __asm__("_ZN7android10VectorImpl19reservedVectorImpl3Ev");
void vec_reserved_3() {}
void svec_reserved_3() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl3Ev");
void svec_reserved_3() {}
void vec_reserved_4() __asm__("_ZN7android10VectorImpl19reservedVectorImpl4Ev");
void vec_reserved_4() {}
void svec_reserved_4() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl4Ev");
void svec_reserved_4() {}
void vec_reserved_5() __asm__("_ZN7android10VectorImpl19reservedVectorImpl5Ev");
void vec_reserved_5() {}
void svec_reserved_5() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl5Ev");
void svec_reserved_5() {}
void vec_reserved_6() __asm__("_ZN7android10VectorImpl19reservedVectorImpl6Ev");
void vec_reserved_6() {}
void svec_reserved_6() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl6Ev");
void svec_reserved_6() {}
void vec_reserved_7() __asm__("_ZN7android10VectorImpl19reservedVectorImpl7Ev");
void vec_reserved_7() {}
void svec_reserved_7() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl7Ev");
void svec_reserved_7() {}
void vec_reserved_8() __asm__("_ZN7android10VectorImpl19reservedVectorImpl8Ev");
void vec_reserved_8() {}
void svec_reserved_8() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl8Ev");
void svec_reserved_8() {}
}

extern "C" android_audio_legacy::AudioHardwareInterface *createAudioHardware(void)
{
    /* hw_get_module loads us RTLD_LOCAL; the blob needs our stubs in its scope. */
    dlopen("/system/lib/hw/audio.primary.java.so", RTLD_NOW | RTLD_GLOBAL);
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
