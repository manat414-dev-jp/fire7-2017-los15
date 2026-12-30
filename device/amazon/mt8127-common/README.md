# Amazon MT8127 Common Device Tree (LineageOS 15.1 / Android 8.1)

Shared LineageOS 15.1 device configuration for Amazon MT8127 32-bit tablets (target: **Fire 7 7th Gen, 2017 — `austin`**), adapted from `cm14-mt8127/device_amazon_mt8127-common`, `Yanny57` Android 8.1+ bring-up notes, and local Fire OS `55.6.5.9` firmware analysis.

> **No proprietary binaries are stored in this repository.** All blobs must be extracted locally from your own Fire OS `55.6.5.9` device or stock `.bin` using `extract-files.sh`.

## Key Architecture Decisions
- **32-bit ARMv7 (`armv7-a-neon` / `cortex-a7`)**, `TARGET_USES_64_BIT_BINDER := false`.
- **Non-Treble (`PRODUCT_FULL_TREBLE := false`)**: Keeps the stock 8 GB eMMC layout (`/system` = 1,200 MiB, `/vendor` symlinked to `/system/vendor`) with no destructive repartitioning.
- **Legacy HIDL VINTF (`manifest.xml` + `compatibility_matrix.xml`)**: Passthrough `arch="32"` for Mali-450 r4p0 graphics (`allocator@2.0`, `mapper@2.0`), `audio@2.0`, `keymaster@3.0`, `light@2.0`, `memtrack@1.0`, `sensors@1.0`, `bluetooth@1.0`, `power@1.0`, `drm@1.0`, `renderscript@1.0`; `hwbinder` for `configstore@1.0`, `camera.provider@2.4` (HAL1 `legacy/0`), `graphics.composer@2.1`, `media.omx@1.0`, `wifi@1.0`, `wifi.supplicant@1.0`. No hardware gatekeeper (Oreo `gatekeeperd` software fallback).
- **SELinux**: `BOARD_SEPOLICY_VERS := 27.0` (non-Treble split-free policy). Rules start permissive (`androidboot.selinux=permissive`) and require runtime `avc: denied` auditing on a real LOS 15.1 build.
- **Kernel**: Built from `kernel/amazon/mt8127-common` with **GCC 4.8 (`arm-eabi-4.8`)** (GCC 4.9+ resets early in boot on MT8127). Stock `55.6.5.9` `boot.img` has **no** 512-byte MTK kernel/ramdisk headers.

## Flashing Warning (`amonet`)
On `amonet`-unlocked Fire 7 (`austin`), **never flash raw `boot.img` with `dd` or `fastboot`**. Always flash via TWRP zips so the unlocked bootloader shim/header is applied properly.

## Extracting Proprietary Blobs Locally
From inside a LineageOS 15.1 source tree (after cloning `device/amazon/mt8127-common` and `device/amazon/austin`):

```bash
# Option A: From connected device over adb
./device/amazon/mt8127-common/extract-files.sh
./device/amazon/austin/extract-files.sh

# Option B: From an already-extracted /system dump directory
./device/amazon/mt8127-common/extract-files.sh /path/to/system_dump
./device/amazon/austin/extract-files.sh /path/to/system_dump

# Option C: Directly from the local Fire OS 55.6.5.9 .bin (requires python3, unzip, debugfs or root loop-mount, sdat2img.py)
./device/amazon/mt8127-common/extract-files.sh "/path/to/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin"
./device/amazon/austin/extract-files.sh "/path/to/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin"
```

See `analysis/dt_delta.md` for full CM14 -> LOS 15.1 mapping, known unverified runtime items, and `/system` 1,200 MiB size budget notes.
