# Amazon Fire 7 (7th Gen, 2017 — `austin`) Device Tree (LineageOS 15.1)

Device-specific LineageOS 15.1 (Android 8.1) configuration for the Amazon Fire 7 (7th Gen, 2017, codename `austin`), inheriting common MT8127 setup from `device/amazon/mt8127-common`.

- **SoC / Arch**: MediaTek MT8127 (`S01`), 32-bit ARMv7 Cortex-A7, Mali-450 MP4 (GLES 2.0), 1 GB RAM
- **Display**: `600x1024` portrait MIPI DSI (`nt51021` / `ota7290b`), `160` DPI, `ro.sf.hwrotation=0`
- **Cameras**: Rear 2 MP (`GC2355` / `SP2509`), Front VGA (`GC0312` / `SP0A19`), HAL1 only
- **Kernel**: `kernel/amazon/mt8127-common` (`lineage_austin_defconfig`, GCC 4.8 `arm-eabi-4.8`)
- **Stock base**: Fire OS `55.6.5.9_user_659664620` (`LVY48F`, Android `5.1.1` / API 22)
- **Partition layout**: Non-Treble stock GPT (`/system` = `1,258,291,200` B / 1,200 MiB)

> **Warning**: Never flash raw `boot.img` via `dd` or `fastboot` on `amonet`-unlocked Fire 7 (`austin`). Always flash TWRP zips. No proprietary binaries are stored in this repository.
