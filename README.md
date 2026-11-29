# Device tree: Samsung Galaxy Grand Neo (GT-I9060) — `baffinlite`

| | |
|---|---|
| SoC | Broadcom BCM23550, quad-core Cortex-A7 @ 1.2 GHz |
| GPU | Broadcom VideoCore IV |
| RAM | 1 GB |
| Display | 480 x 800, hdpi |
| Shipped Android | 4.2.2 |
| Kernel | Linux 3.4.5 (`kernel/samsung/baffinlite`) |

This tree is the LineageOS 14.1 device configuration for the GT-I9060, based on the
CyanogenMod 14.1 tree that the device ships with today.

## Branches

* `lineage-14.1` — LineageOS 14.1 (current).
* `cm-14.1` — original CyanogenMod 14.1 tree, kept for reference.

LineageOS 14.1 does not have its own manifest branch: LineageOS ships 14.1 builds from
the `cm-14.1` branches of `LineageOS/android`, which still pull `vendor/cm`
(`LineageOS/android_vendor_cm`), `vendor/cmsdk` and `packages/apps/CMParts` on
`cm-14.1`. That is why this tree still inherits `vendor/cm/config/common_full_phone.mk`
and keeps the `org.cyanogenmod.*` package names (CMHW, `SamsungDoze`, `ScreenType`).
Renaming them to `org.lineageos.*` only becomes valid from LineageOS 15.0 onwards.

## Building

```bash
mkdir lineage-14.1 && cd lineage-14.1
repo init -u https://github.com/LineageOS/android.git -b cm-14.1
```

Add `.repo/local_manifests/baffinlite.xml`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<manifest>
  <project name="Alexandre4119/android_device_samsung_baffinlite"
           path="device/samsung/baffinlite" revision="lineage-14.1" />
  <project name="Alexandre4119/android_vendor_samsung_baffinlite"
           path="vendor/samsung/baffinlite" revision="lineage-14.1" />
  <project name="Alexandre4119/android_kernel_samsung_baffinlite"
           path="kernel/samsung/baffinlite" revision="lineage-14.1" />
  <project name="LineageOS/android_hardware_samsung"
           path="hardware/samsung" revision="cm-14.1" />
  <project name="LineageOS/android_packages_apps_SamsungServiceMode"
           path="packages/apps/SamsungServiceMode" revision="cm-14.1" />
</manifest>
```

```bash
repo sync -c -j8 --force-sync --no-clone-bundle --no-tags

# Apply the platform-side patches this device needs (ICU 4.8 symbol aliases,
# Broadcom/VideoCore media and surfaceflinger fixes, legacy RIL and telephony
# adjustments, CMParts button settings). Must be run from the tree root:
patch -p1 --forward < device/samsung/baffinlite/PATCH_LINEAGE-14.1.diff

source build/envsetup.sh
lunch lineage_baffinlite-userdebug
mka bacon
```

The output zip lands in `out/target/product/baffinlite/`.

Pieces that the patches touch, for reference: `external/icu`, `frameworks/av`
(`ACodec`, `MPEG4Writer`, `ColorConverter`, `GraphicBufferSource`, audioflinger),
`frameworks/native` (binder `Parcel`, `SurfaceFlinger_hwc1`), `system/core`
(`init`, `RefBase`, `VectorImpl`), `frameworks/opt/telephony`, `packages/services/Telephony`,
`packages/apps/CMParts` and `hardware/broadcom/libbt`.

## Blobs

`proprietary-files.txt` describes everything pulled from a stock GT-I9060 system image.
`./extract-files.sh` pulls them via adb (or from `SYSTEM_DUMP=/path/to/system` when
working with a dump) and regenerates `vendor/samsung/baffinlite/*.mk`. Both scripts work
from any directory.

## Credits

* knuxdroid — original BCM23550 device trees for `baffinlite`.
* Alexandre4119 — LineageOS 14.1 bring-up, patches and blob work.
