/* Probe the legacy Samsung primary audio HAL the way AudioFlinger does. */
#include <dlfcn.h>
#include <link.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>
#include <stdint.h>
#include <hardware/hardware.h>
#include <hardware/audio.h>

static int phdr_cb(struct dl_phdr_info *info, size_t sz, void *data) {
    (void)sz; (void)data;
    if (info->dlpi_name && (strstr(info->dlpi_name, "audio") ||
                            strstr(info->dlpi_name, "alsa") ||
                            strstr(info->dlpi_name, "hardware"))) {
        fprintf(stderr, "obj %s base=%p\n", info->dlpi_name, (void *)info->dlpi_addr);
    }
    return 0;
}

static void handler(int sig, siginfo_t *si, void *uctx) {
    ucontext_t *uc = (ucontext_t *)uctx;
    fprintf(stderr, "CAUGHT sig=%d addr=%p pc=%p lr=%p\n", sig, si->si_addr,
            (void *)uc->uc_mcontext.arm_pc, (void *)uc->uc_mcontext.arm_lr);
    dl_iterate_phdr(phdr_cb, NULL);
    _exit(3);
}

int main(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);

    const char *path = "/system/lib/hw/audio.primary.java.so";
    fprintf(stderr, "--- dlopen RTLD_NOW ---\n");
    void *h = dlopen(path, RTLD_NOW);
    if (!h) {
        fprintf(stderr, "dlopen(NOW) failed: %s\n", dlerror());
        fprintf(stderr, "--- dlopen RTLD_LAZY ---\n");
        h = dlopen(path, RTLD_LAZY);
        if (!h) { fprintf(stderr, "dlopen(LAZY) failed: %s\n", dlerror()); return 1; }
    }
    fprintf(stderr, "handle=%p\n", h);
    dl_iterate_phdr(phdr_cb, NULL);

    struct hw_module_t *mod = (struct hw_module_t *)dlsym(h, HAL_MODULE_INFO_SYM_AS_STR);
    fprintf(stderr, "module=%p\n", (void *)mod);
    if (!mod) { fprintf(stderr, "no HAL_MODULE_INFO_SYM: %s\n", dlerror()); return 2; }
    fprintf(stderr, "module name=%s id=%s api=0x%x hal=0x%x\n",
            mod->name, mod->id, mod->module_api_version, mod->hal_api_version);
    fprintf(stderr, "methods=%p open=%p\n", (void *)mod->methods,
            mod->methods ? (void *)mod->methods->open : NULL);
    if (!mod->methods || !mod->methods->open) return 3;

    fprintf(stderr, "--- calling module open ---\n");
    struct hw_device_t *dev = NULL;
    int rc = mod->methods->open(mod, AUDIO_HARDWARE_MODULE_ID, &dev);
    fprintf(stderr, "open rc=%d dev=%p\n", rc, (void *)dev);
    if (rc != 0 || !dev) return 4;
    fprintf(stderr, "device version=0x%x tag=0x%x\n", dev->version, dev->tag);

    audio_hw_device_t *adev = (audio_hw_device_t *)dev;
    fprintf(stderr, "--- init_check ---\n");
    fprintf(stderr, "init_check=%d\n", adev->init_check(adev));
    fprintf(stderr, "--- get_supported_devices ---\n");
    fprintf(stderr, "devs=0x%x\n", adev->get_supported_devices(adev));
    fprintf(stderr, "ALL-OK\n");
    return 0;
}
