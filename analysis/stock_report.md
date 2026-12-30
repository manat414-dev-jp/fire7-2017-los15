# Amazon Fire 7 (7th Gen, 2017 / `austin`) Stock Firmware Report

Source (read-only, untouched): `C:\Users\takok\Desktop\fire7 2017\stock\update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin`
- Size: `707,301,490` bytes (674.5 MiB)
- SHA-256: `1CEC2BC0C91C435227F8A05380B14931A2A1D4F972D0C009C56DA444473BC970`
- Archive format: ZIP (`signed by SignApk`), 24 entries (`system.new.dat` = 1,181,216,768 B, `system.patch.dat` = 0 B, `system.transfer.list` = 352 B v3)

---

## 1. Device & Build Identity (`build.prop` / `target.build.prop` / `ota.prop`)

| Field | Value |
|---|---|
| `ro.product.brand` / `manufacturer` | `Amazon` |
| `ro.product.name` / `device` / `board` | `austin` |
| `ro.product.package_name` | `com.amazon.austin.android.os` |
| `ro.board.platform` / `ro.mediatek.platform` | `mt8127` / `MT8127` |
| `ro.mediatek.chip_ver` | `S01` |
| `ro.mediatek.version.release` | `ALPS.W10.24.p0` |
| `ro.build.version.release` / `sdk` | `5.1.1` / `22` (`LVY48F`) |
| `ro.build.mktg.fireos` (`ota.prop` `version_name`) | `Fire OS 5.7.1.0 (659664620)` |
| `ro.build.version.name` / `fireos` | `Fire OS 5.3.7.3 (659664620)` / `5.3.7.3` (Fire OS SDK 4) |
| `ro.build.version.incremental` | `55.6.5.9_user_659664620` |
| `ro.build.version.security_patch` | `2019-07-01` |
| `ro.build.date` / `utc` | `Tue Aug 1 23:12:09 UTC 2023` / `1690931529` |
| `ro.build.lab126.project` / `build` / `buildtype` | `austin_ship_5373` / `6646` / `Nightly` |
| `ro.build.type` / `tags` / `flavor` | `user` / `release-keys` / `austin-user` |
| `ro.build.fingerprint` | `Amazon/austin/austin:5.1.1/LVY48F/55.6.5.9_user_659664620:user/release-keys` |
| `ro.build.characteristics` | `tablet` |
| `ro.product.cpu.abi` / `abi2` | `armeabi-v7a` / `armeabi` |
| `ro.product.cpu.abilist` / `abilist32` | `armeabi-v7a,armeabi` |
| `ro.product.cpu.abilist64` | *(empty — 32-bit only userspace & kernel)* |
| `ro.zygote` | `zygote32` |
| `dalvik.vm.isa.arm.features` | `div` |
| `dalvik.vm.heap*` | start `5m`, growthlimit `96m`, max `256m` |
| `ro.sf.lcd_density` / `hwrotation` | `160` / `0` (`persist.panel.orientation=0`) |
| `ro.opengles.version` | `131072` (OpenGL ES 2.0) |
| `mtk_in_house_tee_support` | `true` |
| `ro.smartvolume.config` | `/system/vendor/smartvolume/austin/` |
| `ro.amazon.fosflags` | `1` |
| `ro.adb.secure` / `ro.secure` / `ro.debuggable` | `1` / `1` / `0` |

Note: `/system/build.prop` and `META-INF/com/amazon/android/target.build.prop` are byte-identical (`sha256: 26b04c211502d602aee4e57819bc9039e2d052c28869197be3ef950bb728a78b`).

---

## 2. Partition Layout & Bootloader Images

No `scatter` file is included in the OTA ZIP. Partition paths and image lengths come from `updater-script`, `target.blocklist`, `target.system.devicepath`, `system.transfer.list`, `fstab.mt8127`, `etc/install-recovery.sh`, and `bin/idme`.

### Active Block Paths (`platform/mtk-msdc.0/by-name/`)
| Mount / Role | Block Device | FS / Type | Size / Notes |
|---|---|---|---|
| `/system` | `/dev/block/platform/mtk-msdc.0/by-name/system` | `ext4` (ro) | **1,258,291,200 B** (1200.00 MiB; `307200 × 4096` from `transfer.list` & ext4 superblock; 288,383 blocks written, 14,102 free blocks, 76,800 inodes, 2,308 entries, 18M journal) |
| `/data` | `/dev/block/platform/mtk-msdc.0/by-name/userdata` | `ext4` | `noatime,nosuid,nodev,noauto_da_alloc` `wait,check,resize,encryptable=footer` (resized on boot by `/system/bin/ext4_resize`) |
| `/cache` | `/dev/block/platform/mtk-msdc.0/by-name/cache` | `ext4` | `noatime,nosuid,nodev,noauto_da_alloc` `wait,check` |
| `/boot` | `/dev/block/platform/mtk-msdc.0/by-name/boot` | `emmc` | OTA image length: `4,857,856` B (`sha1: 4dc6997dbbe3cc4f0f1c7c9c943f43574ab33c72`) |
| `/recovery` | `/dev/block/platform/mtk-msdc.0/by-name/recovery` | `emmc` | Not in OTA ZIP; built via `/system/recovery-from-boot.p` (`IMGDIFF2`, 195,931 B) -> target `5,316,608` B (`sha1: a38c6b9986fc120e155fe478a0764a1d802c0d11`) |
| `/misc` | `/dev/block/platform/mtk-msdc.0/by-name/MISC` | `emmc` | Present in `fstab.mt8127` |
| `/logo` | `/dev/block/platform/mtk-msdc.0/by-name/LOGO` | raw | `images/logo.bin`: `1,250,939` B (MTK header `LOGO`, payload `1,250,427` B) |
| `/UBOOT` | `/dev/block/platform/mtk-msdc.0/by-name/UBOOT` | raw | `images/lk.bin`: `497,972` B (MTK header `LK`, payload `497,460` B) |
| `/TEE1` | `/dev/block/platform/mtk-msdc.0/by-name/TEE1` | raw | `images/tz.img`: `1,181,392` B (MTK header `TEE`, payload `1,180,880` B); `init.mt8127.rc` references `/system/etc/install-tee2.sh` (absent in `/system/etc/`) |
| `PRO_INFO` | `/dev/block/platform/mtk-msdc.0/by-name/PRO_INFO` | raw | Referenced in `ueventd.mt8127.rc` (`0660 root system`) |
| `preloader` | `/dev/block/platform/mtk-msdc.0/mmcblk0boot0` | raw | `preloader.img` (unsecure/eng board IDs `0037001010000017`/`0037001020000017`) or `preloader_prod.img` (`ro.boot.secure_cpu==1`), each `126,976` B (`EMMC_BOOT`, differ in 22,894 B) |
| `idme` | `/dev/block/mmcblk0boot1` | raw | Read by `/system/bin/idme` (e.g., `idme copy sensorcal`); `mmcblk0boot0/force_ro` cleared in `init.recovery.mt8127.rc` |
| `zram0` | `/dev/block/zram0` | swap | `zramsize=268435456` (256 MiB) — typo `nome` in `fstab.mt8127` mount_point column; also started via `enableswap.sh` (`tiny_mkswap`/`tiny_swapon`) |
| Removable | `/devices/platform/mtk-msdc.0/mmc_host` (`sdcard0`), `mtk-msdc.1/mmc_host` (`sdcard1`), `mt_usb` (`usbotg`) | `vfat` | `voldmanaged=...` (`noemulatedsd` in fstab, though `init.ssd.rc` sets emulated storage `/data/media`) |

Legacy `/fstab` (unused on ext4 `by-name` boot) lists `/emmc@usrdata`, `/emmc@protect_f`, `/emmc@protect_s`. Note: partition table *total sizes* (for `BOARD_BOOTIMAGE_PARTITION_SIZE`, `BOARD_RECOVERYIMAGE_PARTITION_SIZE`, etc.) cannot be determined from the OTA ZIP alone (only *image lengths* are recorded in `target.blocklist`); actual GPT/eMMC sizes must be read from a live device or LK/reference tree (`system` IS confirmed as 1,258,291,200 B = 1,200 MiB).

### Bootloader Image Hashes (`extracted/ota_meta/images/`)
- `lk.bin`: `497,972` B, SHA-256 `ee43228488e181e12d733bc5122ce05b0a9bee8fed9a27396a8375b23777c5f4`
- `logo.bin`: `1,250,939` B, SHA-256 `b57598d622fe9aa33ea8dca1e356768efdfb2faa5e4ad723e0b3ae8e39147401`
- `preloader.img`: `126,976` B, SHA-256 `8eef5fcfac29b0c81e55b914d76fcaeb6a129df79d1a2d8e57d1ccdf8ea751c6`
- `preloader_prod.img`: `126,976` B, SHA-256 `636e00718be7f993b7d8b1e9cecb307c37711f7e26fea421b4f3b3250ca86e34`
- `tz.img`: `1,181,392` B, SHA-256 `4a0bc2343df0831a68f3a63b99f885f05ff4cab587ccb1c088f715d5ed482231`

---

## 3. `boot.img` & `mkbootimg` Parameters

Canonical file: `extracted/boot/boot.img` (`4,857,856` B, SHA-256 `009927c0a979dd964cff4bee3d5974eead5c561cae195b887dcb60ee8ca5b599`, SHA-1 `4dc6997dbbe3cc4f0f1c7c9c943f43574ab33c72`).
Parsed JSON: `extracted/boot/boot_header.json`.

- Magic: `ANDROID!` (standard v0 header; **NO** MTK 512-byte kernel/ramdisk headers)
- `kernel_size`: `3,939,024` (`0x3c1ad0`) @ file offset `0x800`
- `ramdisk_size`: `911,389` (`0xde81d`) @ file offset `0x3c2800` (gzip cpio, unpacked = `1,642,496` B / 3,208 blocks)
- `second_size`: `0`
- `page_size`: `2048` (`0x800`)
- `header_version` / `dt_size`: `0`
- `os_version`: `0x00000000` (not set in header)
- `board` (`name`): `""`
- `cmdline` / `extra_cmdline`: `""` (supplied by LK!)
- `id`: `bf65ff6e2557012e7182862176594664c3eb6d2c`
- **mkbootimg offsets**:
  - `--base 0x80000000`
  - `--kernel_offset 0x00008000` (`kernel_addr = 0x80008000`)
  - `--ramdisk_offset 0x04000000` (`ramdisk_addr = 0x84000000`)
  - `--second_offset 0x00f00000` (`second_addr = 0x80f00000`)
  - `--tags_offset 0x00000100` (`tags_addr = 0x80000100`)
  - `--pagesize 2048`
- **Trailing signature** (`boot_tail.bin`, `2,048` B @ offset `0x4a1800`): ASN.1 DER X.509/RSASSA-PSS-SHA256 Android Verified Boot signature (`OU=product:austin, OU=signer:CodeSigner`, issuer `O=Amazon Lab126, OU=Common Kernel Signing Production CA`, valid `Aug 1–31 2023`).
- **LK default cmdline fragments** (from `lk.bin`): `console=tty0 console=ttyMT3,921600n1 root=/dev/ram`, plus dynamic `androidboot.bootreason=`, `androidboot.serialno=`, `androidboot.prod=%d`, `androidboot.rpmb_state=%d`, `androidboot.secure_cpu=%s`, `androidboot.unlocked_kernel=true|false`, `androidboot.usbconfig=0|1`, `androidboot.mblogenable=0|1`, `lcm=%1d-%s`, and charger mode `androidboot.mode=charger mem=160M`.

---

## 4. Kernel Inspection

- **Exact banner**: `Linux version 3.10.54+ (build@i3-ri-14-use1a-b-11) (gcc version 4.8 (GCC) ) #1 SMP PREEMPT Tue Aug 1 23:16:17 UTC 2023`
- **Architecture**: 32-bit ARM (`ARMv7`, SMP PREEMPT), XZ-compressed `zImage` (`0x016f2818` magic @ `0x24`, XZ payload @ `0x3d2c`, decompressed `Image` = `12,685,928` B)
- **Appended DTB / Embedded FDT**: **None** (`zImage` end == `kernel_size`, zero `0xd00dfeed` FDT headers inside `Image`). Board config is compiled into legacy `arch/arm/mach-mt8127/`.
- **IKCONFIG (`/proc/config.gz`)**: **Absent** (`IKCFG_ST` / `CONFIG_ANDROID` not present in decompressed `Image`), so `analysis/stock_kernel.config` was not extracted.
- **Loadable modules (`.ko`)**: Only **1** exists in `/system/lib/modules/`:
  - `ufsd.ko` (`295,704` B, Paragon UFSD driver, `vermagic=3.10.54+ SMP preempt ARMv7 `, `depends=`)
  - Note: `init.project.rc` calls `insmod /system/lib/modules/mtk_wmt_detect.ko` and `init.mt8127.rc` calls `insmod /system/lib/modules/vcodec_kernel_driver.ko`, but both drivers are built into the kernel (neither `.ko` exists).
- **In-kernel features observed (`analysis/deep_kernel_scan.txt`)**:
  - **Present**: `ext3`, `ext4`, `vfat`, `msdos`, `iso9660`, `squashfs`, `ntfs`, `fuse`, `dm_crypt`, `seccomp`, `cpuset`, `zram` + `lzo`, `ksm`, `xt_qtaguid`, `xt_IDLETIMER`, `ipv6`, `ip6_tables`, `xfrm_user`, `esp4`, `ah4`, `SELinux`, `/proc/idme`.
  - **Absent (Oreo 8.1 impact!)**: `sdcardfs`, `f2fs`, `ecryptfs`, `overlayfs`, `hwbinder`/`vndbinder` (`binder_devices`), `xt_rpfilter`/`ip6t_rpfilter`, `xt_HARDIDLETIMER`, `bpf_jit`, `dm-verity`, `lz4`, `pstore`/`ramoops`, `memcg`/`memory.limit_in_bytes`, `blkio`, `pids.max`, `user_namespace`.
- **Kernel build tree path leak**: `kernel/mediatek/mt8127/3.10/` under `ship_5373-austin-build/PRODUCT/austin/VARIANT/user/`.

---

## 5. Hardware Components (Stock Kernel + HALs + Configs)

| Subsystem | Confirmed Components & Details |
|---|---|
| **SoC / CPU** | MediaTek `MT8127` (`S01`), quad-core ARMv7 Cortex-A7 (`ca7` codec libs), max cpufreq `1.3 GHz` (`1300000` kHz per `thermal.policy.conf`: steps `1300000 / 1196000 / 1040000 / 747500 / 598000`) |
| **GPU** | ARM **Mali-450 MP** (Utgard), kernel `drivers/misc/mediatek/gpu/mt8127/mali/`, userspace `libMali.so` **`1.4 Linux-r4p0-00rel0`** (shader compiler rev `96995`), GLES 2.0 (`131072`), `egl.cfg`: `0 0 android` / `0 1 mali`. Note: `ueventd.mt8127.rc` still lists unused `/dev/pvrsrvkm` & `init.mt8127.rc` lists `pvrsrvctl` (leftover MT8135 boilerplate). |
| **Display / LCM** | DSI video mode panels (compiled into both `lk.bin` and kernel): `nt51021_inx_dsi_vdo_kd` (1st), `nt51021_inx_dsi_vdo_inx_3rd`, `nt51021_inx_dsi_vdo_txd_4th`, `ota7290b_auo_dsi_vdo_kd`, `ota7290b_auo_dsi_vdo_tpv`, `ota7290b_hsd_dsi_vdo_kd`. `ro.sf.lcd_density=160`. Backlight: `/sys/class/leds/lcd-backlight/brightness` (PWM). |
| **Touchscreen** | Goodix **`gt91xx`** (`Goodix 967`: `goodix_967_biel`, `goodix_967_cec`, `goodix_967_oflim`), IDC `usr/idc/amazon_touch.idc` (`touchScreen`, `orientationAware=1`). |
| **WiFi / BT / FM** | MediaTek **`MT6627`** (`conn_soc`, `btif` via `hal_btif.c` / `/dev/ttyMT2`, `/dev/stpwmt`, `/dev/stpbt`, `/dev/wmtWifi`, `/dev/fm`). Firmware in `/etc/firmware/`: `ROMv2_patch_1_0_hdr.bin`, `ROMv2_patch_1_1_hdr.bin`, `WIFI_RAM_CODE_8127`, `WMT_SOC.cfg` (`coex_wmt_ant_mode=1`, `wmt_gps_lna_enable=0`, `co_clock_flag=0`). Launched by `wmt_loader` + `6620_launcher -p /system/etc/firmware/`. Interfaces: `wlan0`, `p2p0`, `ap0`. Note: `bt_vendor` loads `libbluetooth_mtk.so` reading BD addr from NVRAM (`libnvram.so`). |
| **Audio** | PMIC codec **MT6323** (`AudDrv_Kernel.c`, `accdet` headset detection), `audio.primary.mt8127.so` (`audio_policy.conf` declares `audio_hal_version 3.0`, 48 kHz stereo primary out, 8/16/48 kHz mono/stereo in, mono AAC recording in `media_profiles.xml`), Amazon `libsmartvolume.so` + `/vendor/smartvolume/austin/*.csv`, `vendor/etc/audio-algorithms/*`, `soundfx/libaudiofx.so`. |
| **Cameras** | 4 sensor drivers compiled into kernel & `libcameracustom.so` (rear/front dual-source): rear 2 MP `GC2355_MIPI_RAW_HUAQUAN` / `SP2509_MIPI_RAW` (`cameraId=0`, max 720p30 video), front VGA `GC0312_RAW` / `SP0A19_RAW` (`cameraId=1`, max 480p30 video). Legacy **Camera HAL1** (`libcam.device1.so`, no HAL3). |
| **Sensors** | Accelerometer-only tablet (`android.hardware.sensor.accelerometer.xml`; `light.xml` is empty/no features). Kernel builds `kxtj2_1009`, `bma222`/`bma250` series, `mc3410`; `sensors.mt8127.so` uses `/dev/hwmsensor` (mentions `mc3210`). Calibration via `/system/bin/idme copy sensorcal` + `gsensor_cali`. Also `akmd8963`/`akmd09911` binaries exist (unused template/legacy). |
| **PMIC / Charger / Thermal** | **MT6323** PMIC, **BQ24296** I2C charger IC (`bq24296` driver + `Custom_Charging_Mode` sysfs), **TMP103** temperature sensor (`virtual_sensor` thermal zone), `thermal.mt8127.so` ("Lab126 ThermalHAL module"), `etc/.tp/thermal.policy.conf`. |
| **USB** | MediaTek `musb` (`drivers/misc/mediatek/usb20/`), `android_usb` gadget (`mtp`, `ptp`, `adb`, `accessory`, `audio_source`, `mass_storage`, `acm`), USB Host (`android.hardware.usb.host.xml`), VID/PID from `ro.usb.*` props. |
| **Storage / Keys** | eMMC (`mtk-msdc.0`, microSD `mtk-msdc.1`), `ACCDET.kl` (headset hook/media/vol keys), `lightning-device.kl/.idc`, `generic` keylayouts. |
| **TEE / DRM** | MediaTek In-House TEE (`MTEE`, `KREE_*`/`libtz_uree.so`, `tz.img`), `keystore.mt8127.so` (`MTKMTEEKEYMASTER`), `amzn_dha.mt8127.so`, `amzn_drmprov.mt8127.so`, `rpmb_svc` (gated on `ro.boot.rpmb_state=1`), `kisd`. DRM: **Widevine L3** (`libwvdrmengine.so` etc.), **PlayReady** (MTEE), ClearKey, ForwardLock. |
| **LEDs** | `lights.mt8127.so` uses `/sys/class/leds/{lcd-backlight,red,green,blue,...}/brightness`. |

---

## 6. SELinux, Init Services & Notable Oreo 8.1 (LOS 15.1) Quirks

- **SELinux**: Compiled policy `ramdisk/sepolicy` is **policydb v26** (Android 5.1.1). `selinux_version` contains `user/test-keys` (despite `release-keys` in `build.prop`). Custom Amazon/MTK domains and contexts are present in `property_contexts` (`amazon_ota_prop`, `amzn_drm_prop`, `wmt_prop`, `audiohal_prop`, `mtk_wifi_prop`, etc.), `service_contexts` (`NvRAMAgent`, `AAL`, `GuiExtService`, `mtk.codecservice`, Amazon services), and `seapp_contexts`.
- **Init services (from `init.mt8127.rc` / `init.project.rc` / `init.base.rc` / `init.charging.rc` / `init.ssd.rc`)**:
  - Core/connectivity: `wmtLoader`, `conn_launcher` (`6620_launcher -p /system/etc/firmware/`), `NvRAMAgent` (`nvram_agent_binder`), `nvram_daemon`, `aal`, `pq`, `guiext-server`, `thermal_manager`/`thermal`/`thermald`, `MtkCodecService`, `wpa_supplicant`/`p2p_supplicant`/`ap_daemon`, `kpoc_charger`, `battery_lifetime_data`, `kisd`, `amzn_drmprov_check`, `rpmb_svc` (if `ro.boot.rpmb_state=1`), `gsensor_cali`, `idme copy sensorcal`, `enableswap`.
  - Unused/stale MTK template services in `init.mt8127.rc`: `ril-daemon`, `ril-3gddaemon`, `akmd8963`, `akmd09911`, `mnld` (GPS LNA disabled in `WMT_SOC.cfg`), `GoogleOtaAgent`, `atci*`, `pvrsrvctl` (PVR leftover), `em_svr`, `usbdongled`.
  - Mounts `/system/sqfs/container.sqfs` (75 MB) -> `/mnt/sqfs` (Fire OS container, not needed for LOS).
- **Android 5.1.1 -> LineageOS 15.1 (Android 8.1) porting risks / quirks**:
  1. **No Treble**: No `/vendor` partition (`vendor` is `/system/vendor` symlink), no HIDL/VINTF manifests or vendor HAL services; all stock HALs are 32-bit legacy `lib/hw/*.so` from API 22 (`5.1.1`).
  2. **Kernel 3.10.54 gaps**: Missing `hwbinder`/`vndbinder` (binder multi-device patch needed for Oreo 8.1!), `sdcardfs` (either backport or use FUSE), `f2fs` (ext4 only), `xt_rpfilter`/`ip6t_rpfilter`, `pstore`/`ramoops`, `memcg`/`blkio`, SELinux policydb v30 backport (Oreo 8.1 ships v30). Stock kernel lacks `IKCONFIG`, so defconfig must come from Amazon GPL / community `mt8127` kernel repo.
  3. **Graphics (`libMali.so` r4p0-00rel0)**: Old Utgard r4p0 binary built against Android 5.1 `libui`/`libgui`/`libsync`/`libgralloc_extra`/`libdpframework`/`libmtk_mali_user`. Expect API/ABI shims or wrapper adjustments for Oreo 8.1 `graphics.allocator@2.0` + `hwcomposer@2.1` (passthrough/HWC1->HWC2 adapter).
  4. **Zero `TEXTREL`**: All **487** `.so` files checked in `/system` via `readelf -d` have **zero** `TEXTREL` entries (major linker win!).
  5. **Keymaster & Gatekeeper**: `keystore.mt8127.so` is legacy `keymaster` 0.2/0.3 (`MTKMTEEKEYMASTER`) and **no hardware gatekeeper HAL** exists -> Oreo 8.1 requires legacy keymaster shim or software `keymaster@3.0` + software `gatekeeper@1.0`.
  6. **Audio**: `audio.primary.mt8127.so` is linked to `libasp`, `libaudiocustparam`, `libnvram`, `libmtk_drvb`, `libsmartvolume`, `libstlport` (needs `libstlport` / shim compat and legacy `audio@2.0` wrapper; note `audio_policy.conf` sets `audio_hal_version 3.0` — verify `audio_policy_configuration.xml` migration for Oreo 8.1).
  7. **Camera**: HAL1 only (`camera.mt8127.so` -> `libcam.device1.so`, linked against `libstlport`, `libcamera_client_mtk`, `libdpframework`, `libm4u`, `libion_mtk`). Needs `camera.provider@2.4` legacy HAL1 passthrough + `TARGET_HAS_LEGACY_CAMERA_HAL1` / shims for Oreo 8.1 `libcamera_client` / `libui` / `libgui`.
  8. **OMX Codecs**: `etc/mtk_omx_core.cfg` lists 22 entries, but only `libMtkOmxVdec.so`, `libMtkOmxVenc.so`, `libMtkOmxMp3Dec.so`, `libMtkOmxAIVPlayer.so`, and `libMtkOmxCore.so` exist in `/system/lib/` (the MTK AAC/AMR/G711/RAW/Vorbis `.so` entries are absent; Google SW codecs cover them). Video OMX libs link `lib_uree_mtk_video_secure_al.so`, `libdpframework`, `libgralloc_extra`, `libion_mtk`, `libvcodecdrv`, `libstagefright` (likely needs stagefright shims/patches for Oreo 8.1 `media.omx@1.0`).
  9. **WiFi/BT/WMT**: Proprietary `wmt_loader`, `6620_launcher`, `nvram_daemon`, `nvram_agent_binder`, `libbt-vendor.so` -> `libbluetooth_mtk.so` (`/dev/stpbt`). Android 8.1 replaces `wpa_supplicant` socket control with `android.hardware.wifi@1.0`/`supplicant@1.0` and `bluetooth@1.0` (passthrough via legacy `libbt-vendor`).
  10. **C++ STL dependency**: Many MTK blobs link `libstlport.so` (removed in newer AOSP trees unless prebuilt/built from `external/stlport` or shimmed).
  11. **SELinux / Bootloader**: `boot.img` carries an Amazon Lab126 AVB1 signature (`boot_tail.bin`); unlocked bootloader (`amonet`/custom LK) is required to boot unsigned LOS 15.1 images. Also `ro.boot.secure_cpu=1` and `ro.smartvolume` / `libmtk_drvb` DRM/NVRAM init ordering must be preserved if keeping stock blobs.

---

## 7. Extracted Workspace Artifacts & Disk Usage

| Path | Contents | Size |
|---|---|---:|
| `extracted/boot/` | `boot.img`, `boot_header.json`, `boot_tail.bin`, `kernel`, `zImage`, `Image`, `ramdisk.raw`, `ramdisk.cpio.gz`, `ramdisk.cpio`, `ramdisk/` (full init/fstab/ueventd/sepolicy/contexts/sbin) | ~29.0 MB |
| `extracted/ota_meta/` | `META-INF/...`, `images/{lk.bin,logo.bin,preloader.img,preloader_prod.img,tz.img}`, `file_contexts`, `ota.prop`, `system.transfer.list`, `system/build.prop` (`boot.img` dup removed) | ~3.9 MB |
| `extracted/system_configs/` | 210 extracted config/xml/conf/keylayout/idc/smartvolume/firmware-cfg files (`build.prop`, `vendor/etc/audio_*.conf`, `etc/media_*.xml`, `etc/mtk_omx_core.cfg`, `etc/wifi/*`, `etc/bluetooth/*`, `etc/firmware/WMT_SOC.cfg`, `etc/permissions/*`, `etc/.tp/*`, `usr/keylayout/*`, `usr/idc/*`, `etc/security/mac_permissions.xml`, etc.) | ~0.6 MB |
| `analysis/stock_blobs.txt` | Complete sorted inventory of **703** `/system` blobs/libs/bins/fw/modules with size, SHA-256, SONAME, NEEDED (`VENDOR/HW/FW`: 63, `PROP/MTK/AMZN`: 178, `MTK-LINKED`: 128, `OTHER-LIB`: 62, `BIN-OTHER`: 47, `AOSP-STD`: 146, `SYMLINK`: 79) | ~0.13 MB |
| `analysis/{kernel_strings_summary,deep_kernel_scan,lk_strings_interesting,system_ext4_superblock,system_file_list,system_details,final_sys_probes,textrel_libs}.txt` | Supporting raw analysis logs | ~0.33 MB |
| `tmp/` | Extraction/analysis Python scripts (temp `system.img` 1.2 GiB deleted!) | ~0.06 MB |
| **Total (firmware outputs)** | **`extracted/` + `analysis/` + `tmp/`** | **~34.05 MB** |
| *(Total incl. `ref/`)* | *(entire `fire7-2017-los15/` dir)* | ***34.98 MB*** |

Free space remaining: **C: 62.77 GB**, **D: 19.13 GB**.
