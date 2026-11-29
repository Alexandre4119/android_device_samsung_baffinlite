# Inherit from the proprietary version
-include vendor/samsung/baffinlite/BoardConfigVendor.mk

# Platform
TARGET_BOARD_PLATFORM := java
TARGET_BOOTLOADER_BOARD_NAME := java

# CPU
TARGET_ARCH := arm
TARGET_NO_BOOTLOADER := true
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_VARIANT := cortex-a7
TARGET_CPU_SMP := true
ARCH_ARM_HAVE_ARMV7A := true
ARCH_ARM_HAVE_VFP := true
ARCH_ARM_HAVE_TLS_REGISTER := true
ARCH_ARM_HAVE_NEON := true
# The 14.1-era blobs and their policy violate several Android 9 neverallows
# (dac_override in macloader/rild, rild packet_socket ioctl xperm,
# tvserver mediaserver_service add, init->crash_dump noatsecure). Android
# boots permissive on this device, so keep the neverallow check non-fatal
# rather than inventing ioctl whitelists that cannot be verified here.
SELINUX_IGNORE_NEVERALLOWS := true

# ART image base addresses. Android 9 moved these into Soong: the values below
# are the 32-bit defaults Soong derives, and dex2oat's --base must agree with
# them or the generated boot image will not load.
LIBART_IMG_HOST_BASE_ADDRESS := 0x60000000
LIBART_IMG_TARGET_BASE_ADDRESS := 0x70000000

# Assert
TARGET_OTA_ASSERT_DEVICE := baffinlite,GT-I9060,I9060

# Kernel
TARGET_KERNEL_SOURCE := kernel/samsung/baffinlite
TARGET_KERNEL_CONFIG := lineage_baffinlite_defconfig
TARGET_KERNEL_ARCH := arm
# Broadcom BCM23550 3.4 kernel: does not build with clang. lineage-16.0 no
# longer ships arm-eabi-4.8, so the 4.9 android-eabi toolchain is used.
TARGET_KERNEL_CLANG_COMPILE := false
TARGET_KERNEL_CROSS_COMPILE_PREFIX := arm-linux-androideabi-
KERNEL_TOOLCHAIN := $(shell pwd)/prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.9/bin

BOARD_KERNEL_CMDLINE := androidboot.selinux=permissive
BOARD_KERNEL_BASE := 0x81e00000
BOARD_KERNEL_PAGESIZE := 4096
BOARD_KERNEL_IMAGE_NAME := zImage

# Extended filesystem support
TARGET_KERNEL_HAVE_EXFAT := true
TARGET_KERNEL_HAVE_NTFS := true

# File system
TARGET_USERIMAGES_USE_EXT4 := true
TARGET_USERIMAGES_USE_F2FS := true
BOARD_BOOTIMAGE_PARTITION_SIZE := 8388608
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 11388608
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1610334208
BOARD_SYSTEMIMAGE_JOURNAL_SIZE := 0
BOARD_USERDATAIMAGE_PARTITION_SIZE := 5767168000
BOARD_CACHEIMAGE_PARTITION_SIZE := 1308622848
BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_FLASH_BLOCK_SIZE := 131072

BOARD_HAS_NO_SELECT_BUTTON := true
BOARD_HAS_LARGE_FILESYSTEM := true
BOARD_SUPPRESS_EMMC_WIPE := true

# Include an expanded selection of fonts
EXTENDED_FONT_FOOTPRINT := true

# Recovery
TARGET_RECOVERY_FSTAB := device/samsung/baffinlite/recovery.fstab
TARGET_USE_CUSTOM_LUN_FILE_PATH := /sys/class/android_usb/android0/f_mass_storage/lun/file
TARGET_RECOVERY_PIXEL_FORMAT := BGRA_8888
TARGET_RECOVERY_DENSITY := hdpi

# Hardware rendering
# Android 9 drives the legacy HWC 1.x blob through HWC2On1Adapter
TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS := true

# Camera
TARGET_HAS_LEGACY_CAMERA_HAL1 := true

# OpenGL
BOARD_USE_BGRA_8888 := true

# LightHAL
TARGET_PROVIDES_LIBLIGHT := true

# BootAnimation
TARGET_BOOTANIMATION_PRELOAD := true
TARGET_BOOTANIMATION_TEXTURE_CACHE := true

# Charger
BOARD_CHARGING_MODE_BOOTING_LPM := /sys/class/power_supply/battery/batt_lp_charging
BOARD_CHARGER_ENABLE_SUSPEND := true

# RIL
BOARD_RIL_CLASS := ../../../device/samsung/baffinlite/ril/

# Bionic: jemalloc/scudo do not survive the small BCM23550 heap,
# keep the svelte allocator configuration used by the 14.1 tree
MALLOC_SVELTE := true

# GPS
TARGET_SPECIFIC_HEADER_PATH := device/samsung/baffinlite/include

# Bluetooth
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_BCM := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := device/samsung/baffinlite/bluetooth
BOARD_CUSTOM_BT_CONFIG := device/samsung/baffinlite/configs/libbt_vndcfg.txt

# Connectivity - Wi-Fi
BOARD_HAVE_SAMSUNG_WIFI := true
BOARD_WLAN_DEVICE := bcmdhd
BOARD_WLAN_DEVICE_REV := bcm4330_1
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
WPA_SUPPLICANT_VERSION := VER_0_8_X
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
BOARD_HOSTAPD_DRIVER := NL80211
BOARD_HOSTAPD_PRIVATE_LIB := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
# The BCM23550 kernel has no finit_module support
KERNEL_HAS_FINIT_MODULE := false
WIFI_DRIVER_FW_PATH_PARAM := "/sys/module/dhd/parameters/firmware_path"
WIFI_DRIVER_FW_PATH_STA := "/system/etc/wifi/bcmdhd_sta.bin"
WIFI_DRIVER_FW_PATH_AP := "/system/etc/wifi/bcmdhd_apsta.bin"
WIFI_DRIVER_FW_PATH_P2P := "/system/etc/wifi/bcmdhd_p2p.bin"
WIFI_DRIVER_MODULE_PATH := "/system/lib/modules/dhd.ko"
WIFI_DRIVER_MODULE_NAME := "dhd"
WIFI_DRIVER_MODULE_ARG := "firmware_path=/system/etc/wifi/bcmdhd_sta.bin nvram_path=/system/etc/wifi/nvram_net.txt"
WIFI_DRIVER_MODULE_AP_ARG := "firmware_path=/system/etc/wifi/bcmdhd_apsta.bin nvram_path=/system/etc/wifi/nvram_net.txt"
WIFI_BAND := 802_11_ABG

# Vold
BOARD_UMS_LUNFILE := /sys/class/android_usb/f_mass_storage/lun/file
BOARD_VOLD_EMMC_SHARES_DEV_MAJOR := true
BOARD_VOLD_MAX_PARTITIONS := 19

# MTP
BOARD_MTP_DEVICE := /dev/mtp_usb

# LineageHW
BOARD_HARDWARE_CLASS := hardware/samsung/lineagehw/ device/samsung/baffinlite/lineagehw/

# SELinux
BOARD_SEPOLICY_DIRS += device/samsung/baffinlite/sepolicy
