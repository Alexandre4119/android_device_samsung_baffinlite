/*
 * Android 9 legacy audio HAL for the Samsung BCM23550 audio blob.
 *
 * The stock audio.primary.java.so is an audio_hw_hal wrapper around Samsung's
 * ALSA implementation, built for Android 4.2. Two ABI mismatches stand in the
 * way of loading it directly on Android 9:
 *
 *  - the platform's own audio_hw_hal.cpp produces a correct Android 9
 *    audio_hw_device table, which is why the HAL is built from it, and
 *  - that wrapper calls openOutputStreamWithFlags, a virtual the 4.2 object does
 *    not have, so the call lands one slot further down its vtable, on
 *    closeOutputStream, with the device type as the stream argument.
 *
 * Instead of trusting any slot numbering, the blob object's vtable is scanned
 * once at open time and each method is matched by name (the blob exports them),
 * then forwarded explicitly through a P-side adapter.
 */
#define LOG_TAG "audio.primary.java"
#include <dlfcn.h>
#include <link.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>
#include <log/log.h>
#include <hardware_legacy/AudioHardwareInterface.h>

#define SAMSUNG_HAL_BLOB "/system/lib/libaudio_primary_java.so"

using android::INVALID_OPERATION;
using android::String16;
using android::String8;
using android::Vector;
using android::status_t;
using android_audio_legacy::AudioHardwareInterface;
using android_audio_legacy::AudioStreamIn;
using android_audio_legacy::AudioStreamOut;
using android_audio_legacy::AudioSystem;

/* ------------------------------------------------------------------------- */
/* the blob was linked against a libutils that still exported these padding   */
/* slots; they are never called, they only have to resolve                    */

extern "C" {
#define RESERVED_VECTOR(n)                                                                  \
    void vec_reserved_##n() __asm__("_ZN7android10VectorImpl19reservedVectorImpl" #n "Ev"); \
    void vec_reserved_##n() {}                                                              \
    void svec_reserved_##n() __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl" #n "Ev"); \
    void svec_reserved_##n() {}

RESERVED_VECTOR(1)
RESERVED_VECTOR(2)
RESERVED_VECTOR(3)
RESERVED_VECTOR(4)
RESERVED_VECTOR(5)
RESERVED_VECTOR(6)
RESERVED_VECTOR(7)
RESERVED_VECTOR(8)
}

/* ------------------------------------------------------------------------- */
/* crash reporting: audioserver never leaves a tombstone on this device       */

static void segv_reporter(int sig, siginfo_t *si, void *uctx)
{
    ucontext_t *uc = (ucontext_t *)uctx;
    void *pc = (void *)(uintptr_t)uc->uc_mcontext.arm_pc;
    Dl_info info;
    info.dli_fname = "?";
    info.dli_fbase = NULL;
    info.dli_sname = NULL;
    dladdr(pc, &info);
    ALOGE("HAL SEGV sig=%d fault=%p pc=%p %s+0x%lx (%s) base=%p lr=%p",
          sig, si->si_addr, pc, info.dli_fname,
          (unsigned long)((uintptr_t)pc - (uintptr_t)info.dli_fbase),
          info.dli_sname ? info.dli_sname : "?", info.dli_fbase,
          (void *)(uintptr_t)uc->uc_mcontext.arm_lr);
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

/* P's legacy header declares this stream virtual but no longer defines it. */
namespace android_audio_legacy {
status_t AudioStreamOut::getPresentationPosition(uint64_t *frames, struct timespec *timestamp)
{
    (void)frames;
    (void)timestamp;
    return INVALID_OPERATION;
}
} // namespace android_audio_legacy

/* ------------------------------------------------------------------------- */
/* the 4.2 object, reached through matched vtable entries                      */

namespace {

typedef status_t (*FnInitCheck)(void *);
typedef status_t (*FnSetVoiceVolume)(void *, float);
typedef status_t (*FnSetMasterVolume)(void *, float);
typedef status_t (*FnGetMasterVolume)(void *, float *);
typedef status_t (*FnSetMode)(void *, int);
typedef status_t (*FnSetMicMute)(void *, bool);
typedef status_t (*FnGetMicMute)(void *, bool *);
typedef status_t (*FnSetParameters)(void *, const String8 &);
typedef String8 (*FnGetParameters)(void *, const String8 &);
typedef size_t (*FnGetInputBufferSize)(void *, uint32_t, int, int);
typedef AudioStreamOut *(*FnOpenOutputStream)(void *, uint32_t, int *, uint32_t *, uint32_t *,
                                              status_t *);
typedef int (*FnCloseOutputStream)(void *, AudioStreamOut *);
typedef AudioStreamIn *(*FnOpenInputStream)(void *, uint32_t, int *, uint32_t *, uint32_t *,
                                            status_t *, AudioSystem::audio_in_acoustics);
typedef int (*FnCloseInputStream)(void *, AudioStreamIn *);

struct Legacy42 {
    void *self;
    FnInitCheck initCheck;
    FnSetVoiceVolume setVoiceVolume;
    FnSetMasterVolume setMasterVolume;
    FnGetMasterVolume getMasterVolume;
    FnSetMode setMode;
    FnSetMicMute setMicMute;
    FnGetMicMute getMicMute;
    FnSetParameters setParameters;
    FnGetParameters getParameters;
    FnGetInputBufferSize getInputBufferSize;
    FnOpenOutputStream openOutputStream;
    FnCloseOutputStream closeOutputStream;
    FnOpenInputStream openInputStream;
    FnCloseInputStream closeInputStream;
};

void *findSlot(void **vtable, size_t slots, const char *name)
{
    for (size_t i = 0; i < slots; i++) {
        Dl_info info;
        info.dli_sname = NULL;
        if (vtable[i] != NULL && dladdr(vtable[i], &info) && info.dli_sname != NULL &&
            strstr(info.dli_sname, name) != NULL) {
            ALOGE("  slot %zu -> %s", i, info.dli_sname);
            return vtable[i];
        }
    }
    ALOGE("  MISSING %s", name);
    return NULL;
}

template <typename T>
T slot(void **vtable, size_t slots, const char *name)
{
    return reinterpret_cast<T>(findSlot(vtable, slots, name));
}

bool buildTable(void *object, Legacy42 *t)
{
    if (object == NULL) {
        return false;
    }
    void **vtable = *reinterpret_cast<void ***>(object);
    if (vtable == NULL) {
        ALOGE("object has no vtable");
        return false;
    }
    const size_t kSlots = 32;
    ALOGE("scanning 4.2 vtable of %p", object);
    t->self = object;
    t->initCheck = slot<FnInitCheck>(vtable, kSlots, "initCheck");
    t->setVoiceVolume = slot<FnSetVoiceVolume>(vtable, kSlots, "setVoiceVolume");
    t->setMasterVolume = slot<FnSetMasterVolume>(vtable, kSlots, "setMasterVolume");
    t->getMasterVolume = slot<FnGetMasterVolume>(vtable, kSlots, "getMasterVolume");
    t->setMode = slot<FnSetMode>(vtable, kSlots, "setMode");
    t->setMicMute = slot<FnSetMicMute>(vtable, kSlots, "setMicMute");
    t->getMicMute = slot<FnGetMicMute>(vtable, kSlots, "getMicMute");
    t->setParameters = slot<FnSetParameters>(vtable, kSlots, "setParameters");
    t->getParameters = slot<FnGetParameters>(vtable, kSlots, "getParameters");
    t->getInputBufferSize = slot<FnGetInputBufferSize>(vtable, kSlots, "getInputBufferSize");
    t->openOutputStream = slot<FnOpenOutputStream>(vtable, kSlots, "openOutputStream");
    t->closeOutputStream = slot<FnCloseOutputStream>(vtable, kSlots, "closeOutputStream");
    t->openInputStream = slot<FnOpenInputStream>(vtable, kSlots, "openInputStream");
    t->closeInputStream = slot<FnCloseInputStream>(vtable, kSlots, "closeInputStream");

    return t->initCheck != NULL && t->openOutputStream != NULL &&
           t->closeOutputStream != NULL;
}

/* P-side adapter: publishes the Android 9 interface, forwards to the 4.2 one. */
class CompatHardware : public AudioHardwareInterface {
public:
    explicit CompatHardware(const Legacy42 &legacy) : mLegacy(legacy) {}
    ~CompatHardware() override {}

    status_t initCheck() override { return mLegacy.initCheck(mLegacy.self); }
    status_t setVoiceVolume(float volume) override
    {
        return mLegacy.setVoiceVolume ? mLegacy.setVoiceVolume(mLegacy.self, volume)
                                      : INVALID_OPERATION;
    }
    status_t setMasterVolume(float volume) override
    {
        return mLegacy.setMasterVolume ? mLegacy.setMasterVolume(mLegacy.self, volume)
                                       : INVALID_OPERATION;
    }
    status_t getMasterVolume(float *volume) override
    {
        return mLegacy.getMasterVolume ? mLegacy.getMasterVolume(mLegacy.self, volume)
                                       : INVALID_OPERATION;
    }
    status_t setMode(int mode) override
    {
        return mLegacy.setMode ? mLegacy.setMode(mLegacy.self, mode) : INVALID_OPERATION;
    }
    status_t setMicMute(bool state) override
    {
        return mLegacy.setMicMute ? mLegacy.setMicMute(mLegacy.self, state) : INVALID_OPERATION;
    }
    status_t getMicMute(bool *state) override
    {
        return mLegacy.getMicMute ? mLegacy.getMicMute(mLegacy.self, state) : INVALID_OPERATION;
    }
    status_t setParameters(const String8 &keyValuePairs) override
    {
        return mLegacy.setParameters ? mLegacy.setParameters(mLegacy.self, keyValuePairs)
                                     : INVALID_OPERATION;
    }
    String8 getParameters(const String8 &keys) override
    {
        return mLegacy.getParameters ? mLegacy.getParameters(mLegacy.self, keys) : String8("");
    }
    size_t getInputBufferSize(uint32_t sampleRate, int format, int channelCount) override
    {
        return mLegacy.getInputBufferSize
                       ? mLegacy.getInputBufferSize(mLegacy.self, sampleRate, format, channelCount)
                       : 0;
    }
    AudioStreamOut *openOutputStream(uint32_t devices, int *format, uint32_t *channels,
                                     uint32_t *sampleRate, status_t *status) override
    {
        return mLegacy.openOutputStream(mLegacy.self, devices, format, channels, sampleRate,
                                        status);
    }
    AudioStreamOut *openOutputStreamWithFlags(uint32_t devices, audio_output_flags_t flags,
                                              int *format, uint32_t *channels,
                                              uint32_t *sampleRate, status_t *status) override
    {
        (void)flags; /* 4.2 has a single output entry point */
        return mLegacy.openOutputStream(mLegacy.self, devices, format, channels, sampleRate,
                                        status);
    }
    void closeOutputStream(AudioStreamOut *out) override
    {
        if (mLegacy.closeOutputStream) {
            mLegacy.closeOutputStream(mLegacy.self, out);
        }
    }
    AudioStreamIn *openInputStream(uint32_t devices, int *format, uint32_t *channels,
                                   uint32_t *sampleRate, status_t *status,
                                   AudioSystem::audio_in_acoustics acoustics) override
    {
        return mLegacy.openInputStream
                       ? mLegacy.openInputStream(mLegacy.self, devices, format, channels,
                                                 sampleRate, status, acoustics)
                       : NULL;
    }
    void closeInputStream(AudioStreamIn *in) override
    {
        if (mLegacy.closeInputStream) {
            mLegacy.closeInputStream(mLegacy.self, in);
        }
    }
    status_t dumpState(int fd, const Vector<String16> &args) override
    {
        (void)fd;
        (void)args;
        return INVALID_OPERATION;
    }
    status_t setMasterMute(bool muted) override
    {
        (void)muted;
        return INVALID_OPERATION;
    }
    int createAudioPatch(unsigned int num_sources, const struct audio_port_config *sources,
                         unsigned int num_sinks, const struct audio_port_config *sinks,
                         audio_patch_handle_t *handle) override
    {
        (void)num_sources;
        (void)sources;
        (void)num_sinks;
        (void)sinks;
        (void)handle;
        return INVALID_OPERATION;
    }
    int releaseAudioPatch(audio_patch_handle_t handle) override
    {
        (void)handle;
        return INVALID_OPERATION;
    }
    int getAudioPort(struct audio_port *port) override
    {
        (void)port;
        return INVALID_OPERATION;
    }
    int setAudioPortConfig(const struct audio_port_config *config) override
    {
        (void)config;
        return INVALID_OPERATION;
    }

protected:
    status_t dump(int fd, const Vector<String16> &args) override
    {
        (void)fd;
        (void)args;
        return INVALID_OPERATION;
    }

private:
    Legacy42 mLegacy;
};

} // namespace

extern "C" AudioHardwareInterface *createAudioHardware(void)
{
    /* hw_get_module loads us RTLD_LOCAL; the blob needs our symbols in scope. */
    dlopen("/system/lib/hw/audio.primary.java.so", RTLD_NOW | RTLD_GLOBAL);

    ALOGE("createAudioHardware: dlopen %s", SAMSUNG_HAL_BLOB);
    void *handle = dlopen(SAMSUNG_HAL_BLOB, RTLD_NOW | RTLD_GLOBAL);
    if (handle == NULL) {
        ALOGE("RTLD_NOW failed: %s", dlerror());
        handle = dlopen(SAMSUNG_HAL_BLOB, RTLD_LAZY | RTLD_GLOBAL);
        ALOGE("lazy dlopen handle = %p", handle);
        if (handle == NULL) {
            return NULL;
        }
    }
    ALOGE("blob handle = %p", handle);

    typedef void *(*CreateFn)(void);
    CreateFn create = reinterpret_cast<CreateFn>(dlsym(handle, "createAudioHardware"));
    if (create == NULL) {
        ALOGE("no createAudioHardware in %s: %s", SAMSUNG_HAL_BLOB, dlerror());
        return NULL;
    }

    ALOGE("calling blob createAudioHardware");
    void *object = create();
    ALOGE("Samsung AudioHardwareInterface = %p", object);
    if (object == NULL) {
        return NULL;
    }

    Legacy42 table;
    if (!buildTable(object, &table)) {
        ALOGE("could not match the 4.2 interface methods");
        return NULL;
    }
    ALOGE("blob initCheck = %d", table.initCheck(object));
    return new CompatHardware(table);
}
