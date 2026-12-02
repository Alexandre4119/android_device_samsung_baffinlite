# Get non-open-source parts
$(call inherit-product-if-exists, vendor/samsung/baffinlite/baffinlite-vendor.mk)

$(call inherit-product, $(SRC_TARGET_DIR)/product/languages_full.mk)

# Overlay
DEVICE_PACKAGE_OVERLAYS += device/samsung/baffinlite/overlay

# Boot animation
TARGET_SCREEN_WIDTH := 480
TARGET_SCREEN_HEIGHT := 800

PRODUCT_LOCALES += hdpi
PRODUCT_AAPT_CONFIG := normal hdpi xhdpi
PRODUCT_AAPT_PREF_CONFIG := hdpi

# Init files
PRODUCT_COPY_FILES += \
    device/samsung/baffinlite/rootdir/fstab.java_ss_baffinlite:root/fstab.java_ss_baffinlite \
    device/samsung/baffinlite/rootdir/init.java_ss_baffinlite.rc:root/init.java_ss_baffinlite.rc \
    device/samsung/baffinlite/rootdir/init.bcm23550.usb.rc:root/init.bcm23550.usb.rc \
    device/samsung/baffinlite/rootdir/init.bt.rc:root/init.bt.rc \
    device/samsung/baffinlite/rootdir/init.log.rc:root/init.log.rc \
    device/samsung/baffinlite/rootdir/ueventd.java_ss_baffinlite.rc:root/ueventd.java_ss_baffinlite.rc \
    device/samsung/baffinlite/rootdir/libstlport.so:system/lib/libstlport.so

# Prebuilt kl keymaps
PRODUCT_COPY_FILES += \
    device/samsung/baffinlite/keylayouts/AVRCP.kl:system/usr/keylayout/AVRCP.kl \
    device/samsung/baffinlite/keylayouts/bcm_headset.kl:system/usr/keylayout/bcm_headset.kl \
    device/samsung/baffinlite/keylayouts/bcm_keypad_v2.kl:system/usr/keylayout/bcm_keypad_v2.kl \
    device/samsung/baffinlite/keylayouts/gpio-keys.kl:system/usr/keylayout/gpio-keys.kl \
    device/samsung/baffinlite/keylayouts/samsung-keypad.kl:system/usr/keylayout/samsung-keypad.kl \
    device/samsung/baffinlite/keylayouts/sec_touchscreen.kl:system/usr/keylayout/sec_touchscreen.kl

# Packages
# SamsungServiceMode has no lineage-16.0 branch upstream (it stops at cm-14.1)
PRODUCT_PACKAGES += \
    charger_res_images \
    SamsungDoze \
    Torch

# Filesystem management tools
# make_ext4fs/setup_fs/fsck.f2fs/fibmap.f2fs do not exist in Android 9
PRODUCT_PACKAGES += \
    e2fsck \
    mkfs.f2fs

# USB accessory
PRODUCT_PACKAGES += \
    com.android.future.usb.accessory

# GPS/RIL
PRODUCT_PACKAGES += \
    libglgps-compat

# Misc other modules
PRODUCT_PACKAGES += \
    android.hardware.audio@2.0-impl \
    audio.primary.java \
    audio.a2dp.default \
    audio.usb.default \
    audio.r_submix.default \
    libaudio-resampler \
    libstagefrighthw

# Android 9 legacy audio_policy.conf parser leaves mDefaultOutputDevice
# null, which segfaults AudioPolicyManager::initialize(). Build the XML
# policy loader that P actually tests instead.
USE_XML_AUDIO_POLICY_CONF := 1

# Audio policy
# Android 9 dropped the legacy AudioPolicyManager subclass this device used on
# 14.1 (CapriAudioPolicyManager); policy is now pure configuration.
PRODUCT_COPY_FILES += \
    device/samsung/baffinlite/configs/audio_policy_configuration.xml:system/etc/audio_policy_configuration.xml \
    device/samsung/baffinlite/configs/a2dp_audio_policy_configuration.xml:system/etc/a2dp_audio_policy_configuration.xml \
    device/samsung/baffinlite/configs/usb_audio_policy_configuration.xml:system/etc/usb_audio_policy_configuration.xml \
    device/samsung/baffinlite/configs/audio_policy.conf:system/etc/audio_policy.conf \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:system/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:system/etc/default_volume_tables.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:system/etc/r_submix_audio_policy_configuration.xml

# Lights module
PRODUCT_PACKAGES += \
    lights.java \
    android.hardware.light@2.0-service

# Sensors and GNSS: the board ships legacy 1.0 HAL blobs, so Android 9 needs
# the HIDL services that wrap them now that the framework talks HIDL only.
PRODUCT_PACKAGES += \
    android.hardware.sensors@1.0-service \
    android.hardware.gnss@1.0-service

# Health HAL: Android 9 replaced the static libhealthd.<board> hook with the
# health@2.0 HIDL service
PRODUCT_PACKAGES += \
    android.hardware.health@2.0-service

# IPv6 tethering
PRODUCT_PACKAGES += \
    ebtables \
    ethertypes

# Media
PRODUCT_COPY_FILES += \
    device/samsung/baffinlite/configs/media_codecs.xml:system/etc/media_codecs.xml \
    device/samsung/baffinlite/configs/media_profiles.xml:system/etc/media_profiles.xml

PRODUCT_COPY_FILES += \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:system/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:system/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video_le.xml:system/etc/media_codecs_google_video_le.xml

# Media properties
PRODUCT_PROPERTY_OVERRIDES += \
    media.stagefright.legacyencoder=true \
    media.stagefright.less-secure=true

# Wi-Fi
PRODUCT_PACKAGES += \
    macloader \
    hostapd \
    wpa_supplicant \
    wpa_supplicant.conf

$(call inherit-product-if-exists, hardware/broadcom/wlan/bcmdhd/config/config-bcm.mk)

# Permissions
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/handheld_core_hardware.xml:system/etc/permissions/handheld_core_hardware.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:system/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml \
    frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:system/etc/permissions/android.hardware.camera.flash-autofocus.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:system/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.location.xml:system/etc/permissions/android.hardware.location.xml \
    frameworks/native/data/etc/android.hardware.location.gps.xml:system/etc/permissions/android.hardware.location.gps.xml \
    frameworks/native/data/etc/android.hardware.opengles.aep.xml:system/etc/permissions/android.hardware.opengles.aep.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:system/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.sensor.accelerometer.xml:system/etc/permissions/android.hardware.sensor.accelerometer.xml \
    frameworks/native/data/etc/android.hardware.sensor.compass.xml:system/etc/permissions/android.hardware.sensor.compass.xml \
    frameworks/native/data/etc/android.hardware.sensor.gyroscope.xml:system/etc/permissions/android.hardware.sensor.gyroscope.xml \
    frameworks/native/data/etc/android.hardware.sensor.light.xml:system/etc/permissions/android.hardware.sensor.light.xml \
    frameworks/native/data/etc/android.hardware.sensor.proximity.xml:system/etc/permissions/android.hardware.sensor.proximity.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:system/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.software.sip.voip.xml:system/etc/permissions/android.software.sip.voip.xml

# Graphics HAL
# The BCM23550 blobs are gralloc0 and HWC 1.x, which Android 9 only reaches
# through the composer 2.1 service (HWC2On1Adapter) and the allocator/mapper
# HIDL wrappers around the legacy gralloc module.
PRODUCT_PACKAGES += \
    android.hardware.graphics.composer@2.1-service \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.composer@2.1-impl \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.mapper@2.0-impl \
    libhwc2on1adapter \
    libhwc2onfbadapter

# The composer/allocator services are vendor HIDL services: unless the device
# manifest lists them, hwservicemanager answers every lookup with "Cannot find
# entry ... in either framework or device manifest" and SurfaceFlinger hangs.
DEVICE_MANIFEST_FILE := device/samsung/baffinlite/manifest.xml

# Hardware-specific settings stored in system properties
PRODUCT_PROPERTY_OVERRIDES += \
    wifi.interface=wlan0 \
    mobiledata.interfaces=rmnet0 \
    ro.telephony.ril_class=SamsungBCMRIL \
    persist.radio.multisim.config=none \
    ro.multisim.simslotcount=1 \
    ro.telephony.call_ring.multiple=0 \
    camera2.portability.force_api=1 \
    ro.telephony.call_ring=0

# Enable Google-specific location features
PRODUCT_PROPERTY_OVERRIDES += \
    ro.com.google.locationfeatures=1 \
    ro.com.google.networklocation=1

# Extended JNI checks
PRODUCT_PROPERTY_OVERRIDES += \
    ro.kernel.android.checkjni=0 \
    ro.kernel.checkjni=0 \
    dalvik.vm.checkjni=false

# Dex2Oat multi-thread
PRODUCT_PROPERTY_OVERRIDES += \
    ro.sys.fw.dex2oat_thread_count=2

# KSM
PRODUCT_PROPERTY_OVERRIDES += \
    ro.ksm.default=1

# Disable sending usage data
PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.nocheckin=1

# System properties
PRODUCT_PROPERTY_OVERRIDES += \
    rild.libpath=/system/lib/libbrcm_ril.so \
    ro.sf.lcd_density=200 \
    ro.lcd_brightness=160 \
    ro.lcd_min_brightness=20 \
    ro.product.multi_touch_enabled=true \
    ro.product.max_num_touch=2 \
    brcm.hwc.no-hdmi-trans=1 \
    brcm.graphics.async_errors=true \
    debug.hwui.render_dirty_regions=false \
    ro.opengles.version=131072 \
    ro.zygote.disable_gl_preload=true \
    gralloc.use_sync_mode=true \
    ro.cm.hardware.cabc=/sys/class/mdnie/mdnie/cabc \
    service.brcm.fm.start_snr=41 \
    service.brcm.fm.stop_snr=20 \
    persist.brcm.log=none \
    persist.brcm.ap_crash=none \
    persist.brcm.cp_crash=none \
    net.streaming.rtsp.uaprof=http://wap.samsungmobile.com/uaprof/ \
    media.enable-commonsource=true \
    ro.config.low_ram=true \
    persist.sys.force_highendgfx=true \
    persist.log.tag.java.hwcomposer=S \
    persist.log.tag.ResourcesCompat=S \
    dalvik.vm.heapgrowthlimit=56m \
    dalvik.vm.dex2oat-flags=--no-watch-dog \
    dalvik.vm.image-dex2oat-filter=verify-at-runtime \
    dalvik.vm.dex2oat-filter=verify-at-runtime \
    ro.ril.gprsclass=10 \
    ro.ril.hsxpa=1

# Dalvik heap config
$(call inherit-product, frameworks/native/build/phone-hdpi-512-dalvik-heap.mk)

$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

PRODUCT_BUILD_PROP_OVERRIDES += BUILD_UTC_DATE=0

PRODUCT_NAME := full_baffinlite
PRODUCT_DEVICE := baffinlite
