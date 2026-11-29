# Device tree: Samsung Galaxy Grand Neo (GT-I9060) — `baffinlite`

| | |
|---|---|
| SoC | Broadcom BCM23550, quad-core Cortex-A7 @ 1.2 GHz |
| GPU | Broadcom VideoCore IV |
| RAM | 1 GB |
| Display | 480 x 800, hdpi |
| Shipped Android | 4.2.2 |
| Kernel | Linux 3.4.5 (`kernel/samsung/baffinlite`) |

## Branches

* `lineage-16.0` — LineageOS 16.0 (Android 9) port.
* `lineage-14.1` — LineageOS 14.1 tree, the working baseline (LineageOS 14.1
  builds from the `cm-14.1` manifest, which still pulls `vendor/cm`).
* `cm-14.1` — original CyanogenMod 14.1 tree.

## Changes from 14.1 to 16.0

Android 9 moved several things out from under CM-era device trees:

* Product/branding: `lineage.mk` -> `lineage_baffinlite.mk`, inheriting
  `vendor/lineage/config/common_full_phone.mk` (`vendor/cm` no longer exists).
* `cmhw` -> `lineagehw/org/lineageos/hardware` (`org.lineageos.hardware`), and
  `BOARD_HARDWARE_CLASS` now points at `hardware/samsung/lineagehw`.
* Doze app: `com.cyanogenmod.settings.device` ->
  `org.lineageos.settings.device`; `org.cyanogenmod.internal.util.ScreenType` ->
  `org.lineageos.internal.util.ScreenType`; sdk lib
  `org.lineageos.platform.internal`.
* Audio: `audio/CapriAudioPolicyManager.cpp` subclassed the legacy
  `AudioPolicyManager`, which does not exist in Android 9. It is replaced by
  `configs/audio_policy_configuration.xml` (+ A2DP/USB/r_submix snippets) with
  AOSP's volume tables, and the audio HAL is declared `halVersion="1.0"`.
* BoardConfig: `TARGET_KERNEL_CUSTOM_TOOLCHAIN` was removed from the build
  system; the kernel now uses `TARGET_KERNEL_CLANG_COMPILE := false` with
  `TARGET_KERNEL_CROSS_COMPILE_PREFIX`/`KERNEL_TOOLCHAIN`. `BOARD_SEPOLICY_UNION`
  is gone (only `BOARD_SEPOLICY_DIRS` is used). `TARGET_OTA_ASSERT_DEVICE`,
  `TARGET_HAS_LEGACY_CAMERA_HAL1` and `TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS`
  are set.
* `device_baffinlite.mk`: `make_ext4fs` and `USE_CUSTOM_AUDIO_POLICY` removed
  (both gone in Android 9), `init.bt.rc` is actually installed now (the rc
  imported it but the file was never copied on 14.1).
* `AndroidBoard.mk`: `ALL_PREBUILT` dropped.
* `recovery.fstab` added for `bootable/recovery`.

Kernel side (`lineage-16.0` branch of the kernel repo):

* `# CONFIG_ANDROID_PARANOID_NETWORK`: Android 9 removed the AID_NET_RAW /
  AID_INET gid checks that this option depends on, so app sockets break when it
  stays enabled.
* `CONFIG_TMPFS_XATTR=y`: Android 9 needs `security.*` xattrs on tmpfs
  (`/dev/__properties__`, `/dev/socket`) for SELinux labelling.

## Building

```bash
repo init -u https://github.com/LineageOS/android.git -b lineage-16.0 --depth=1
```

`.repo/local_manifests/baffinlite.xml`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<manifest>
  <project name="Alexandre4119/android_device_samsung_baffinlite"
           path="device/samsung/baffinlite" revision="lineage-16.0" />
  <project name="Alexandre4119/android_vendor_samsung_baffinlite"
           path="vendor/samsung/baffinlite" revision="lineage-16.0" />
  <project name="Alexandre4119/android_kernel_samsung_baffinlite"
           path="kernel/samsung/baffinlite" revision="lineage-16.0" />
  <project name="LineageOS/android_hardware_samsung"
           path="hardware/samsung" revision="lineage-16.0" />
  <project name="LineageOS/android_packages_apps_SamsungServiceMode"
           path="packages/apps/SamsungServiceMode" revision="lineage-16.0" />
</manifest>
```

```bash
repo sync -c -j8 --force-sync --no-clone-bundle --no-tags
source build/envsetup.sh
lunch lineage_baffinlite-userdebug
mka bacon
```

## Blobs

`proprietary-files.txt` lists everything pulled from a stock GT-I9060 system
image. `./extract-files.sh` pulls them via adb (or from `SYSTEM_DUMP=/path/to/system`)
and regenerates `vendor/samsung/baffinlite/*.mk`; both scripts work from any
directory.

## Credits

* knuxdroid — original BCM23550 device trees for `baffinlite`.
* Alexandre4119 — LineageOS bring-up, patches and blob work.
