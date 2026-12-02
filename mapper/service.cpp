/*
 * HIDL passthrough service for android.hardware.graphics.mapper@2.0.
 *
 * Android 9 has no mapper service module in hardware/interfaces (only the
 * -impl passthrough library), but libui and the composer HAL obtain the
 * mapper with IMapper::getService(). Without a registered service the
 * composer deadlocks inside createClient() and SurfaceFlinger never finishes
 * its graphics init, which is the black screen.
 *
 * This is the same binary later AOSP releases ship as
 * android.hardware.graphics.mapper@2.0-service: it dlopens
 * /vendor/lib/hw/android.hardware.graphics.mapper@2.0-impl.so, which wraps the
 * legacy gralloc.default.so module, and registers it as IMapper/default.
 */

#define LOG_TAG "android.hardware.graphics.mapper@2.0-service"

#include <android/hardware/graphics/mapper/2.0/IMapper.h>
#include <hidl/LegacySupport.h>

#ifdef ARCH_ARM_32
#include <hwbinder/ProcessState.h>
#endif

using android::hardware::defaultPassthroughServiceImplementation;
using android::hardware::graphics::mapper::V2_0::IMapper;

int main() {
#ifdef ARCH_ARM_32
    android::hardware::ProcessState::initWithMmapSize((size_t)(32768));
#endif

    return defaultPassthroughServiceImplementation<IMapper>(4);
}
