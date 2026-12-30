# Device Tree Delta: Stock Fire OS `55.6.5.9` / `cm-14.1` -> LineageOS 15.1 (`austin`)

Generated trees:
- `device/amazon/mt8127-common/` (shared MT8127 32-bit non-Treble LOS 15.1 common tree)
- `device/amazon/austin/` (Fire 7 7th Gen, 2017 `austin` device tree)

Source baselines:
- Stock OTA (read-only): `Fire OS 55.6.5.9_user_659664620` (`LVY48F`, Android `5.1.1` / API 22, `analysis/stock_report.md`, `analysis/stock_blobs.txt`)
- Upstream references (`ref/`): `cm14-mt8127/device_amazon_{mt8127-common,austin,ford}` (`cm-14.1`) + `Yanny57` Android 8.1+ bring-up notes (`analysis/upstream_report.md`)
- Kernel coordination (#10): `kernel/amazon/mt8127-common` (`lineage_austin_defconfig`, non-Treble `/system/etc/firmware/`, `zImage`, GCC 4.8)
- Follow-up verification (#13): plain `ANDROID!` `boot.img` (no 512 B MTK headers), 16 MiB `boot`/`recovery` GPT layout, LK cmdline behavior, Google USB VID/PIDs

---

## 1. Key Stock / `cm-14.1` -> LineageOS 15.1 Changes

| Area | Stock `55.6.5.9` / `cm-14.1` | LineageOS 15.1 Tree | Reason |
| --- | --- | --- | --- |
| Product makefile | `lineage.mk` -> `cm.mk` (`vendor/cm/...`) | `lineage_austin.mk` -> `vendor/lineage/config/common_full_tablet_wifionly.mk` + `AndroidProducts.mk` (`COMMON_LUNCH_CHOICES`) | LOS 15.1 rename & lunch conventions |
| Dependencies | `cm.dependencies` | `lineage.dependencies` (`device/amazon/mt8127-common`, `kernel/amazon/mt8127-common`, branch `lineage-15.1`) | LOS 15.1 repo dependency format |
| Treble / Binder | Android 5.1/7.1 (no Treble) | `PRODUCT_FULL_TREBLE_OVERRIDE` unset (defaults `false` -> `legacy` matrix), `TARGET_USES_64_BIT_BINDER := false`, `/vendor` -> `/system/vendor` | Avoids destructive eMMC repartitioning on 8 GB SKU; matches 32-bit kernel binder |
| VINTF | None | `manifest.xml` (passthrough `arch="32"` for `audio@2.0`, `audio.effect@2.0`, `bluetooth@1.0`, `camera.provider@2.4` `legacy/0`, `graphics.allocator@2.0`, `graphics.mapper@2.0`, `keymaster@3.0`, `light@2.0`, `memtrack@1.0`, `power@1.0`, `renderscript@1.0`, `sensors@1.0`; `hwbinder` for `configstore@1.0`, `drm@1.0`, `graphics.composer@2.1`, `media.omx@1.0`, `wifi@1.0`, `wifi.supplicant@1.0`) + minimal `compatibility_matrix.xml` | Required by Oreo 8.1; legacy Mali-450 r4p0 gralloc requires same-process `allocator@2.0` passthrough; no HW gatekeeper in stock (`gatekeeperd` SW fallback); no RIL/GNSS/vibrator/IR/CAS |
| Health HAL | Legacy `healthd` | `libhealthd.lineage` (NOT `health@2.1`) | Android 8.1 uses `healthd`, not HIDL health 2.1 |
| Shims | `LINKER_FORCED_SHIM_LIBS` (incl. `libshim_skia.so`) | `TARGET_LD_SHIM_LIBS` (5 open-source shims: `libshim_libbinder`, `libshim_libcamera`, `libshim_liblog`, `libshim_gui`, `libshim_libwvm`; dropped `libshim_skia` unless needed) | LOS 15.1 bionic rename; fixed missing parameter signatures/includes in `shim_binder.cpp`, `shim_camera.cpp`, `shim_liblog.c` |
| Text relocations | N/A | `TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := false` | Audited all 487 stock `/system` `.so` files: **0 `DT_TEXTREL`** |
| `boot.img` & Kernel | `cm14` had unused `mkbootimg.mk` (512 B MTK headers) | Plain `ANDROID!` v0 header (`--base 0x80000000 --pagesize 2048 --kernel_offset 0x00008000 --ramdisk_offset 0x04000000 --second_offset 0x00f00000 --tags_offset 0x00000100`), **no** `BOARD_CUSTOM_BOOTIMG_MK`, `TARGET_KERNEL_CONFIG := lineage_austin_defconfig`, `KERNEL_TOOLCHAIN` pinned to GCC 4.8 (`arm-eabi-4.8`) | Verified from stock `boot_header.json` (`kernel_has_mtk_header=false`, `ramdisk_has_mtk_header=false`) and `lk.bin`; GCC 4.9+ resets early in boot |
| Partitions & `/system` budget | `/system` = `1258291200` B; `WITH_DEXPREOPT` default | Exact `BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1258291200`, `BOARD_BOOTIMAGE_PARTITION_SIZE := 16777216`, `BOARD_RECOVERYIMAGE_PARTITION_SIZE := 16777216`, `MALLOC_SVELTE := true`, `WITH_DEXPREOPT ?= false` | Keeps minimal LOS 15.1 build comfortably inside 1,200 MiB (selected proprietary blobs total only **29.1 MiB**) |
| Memory / Low-RAM | `cm14` inherited `phone-xxhdpi-2048-hwui-memory.mk`, `zram` 64 MiB (`cm14`) / 256 MiB (stock) | Dropped `2048-hwui`, added `tablet-7in-hdpi-1024-dalvik-heap.mk` + `go_defaults.mk` + tuned ART heap (`8m`/`96m`/`256m`/`0.75`/`512k`/`8m`), `zram0` = `536870912` (512 MiB) | Prevents GC thrash and OOM on 1 GB RAM Oreo 8.1 |
| `fstab.mt8127` | Typo **`nome`** on `zram0`; `sdcard0`/`sdcard1` mixed | Fixed `nome` -> `none`, added `/system`, `voldmanaged=sdcard1:auto` (`mtk-msdc.1`), `zramsize=536870912,max_comp_streams=-1` | Fixes broken swap mount; internal storage is emulated `/data/media` |
| `system.prop` | `ro.usb.*` undefined in stock `build.prop`; missing Oreo flags | Added `ro.display.colorfade=false`, `sys.usb.ffs.aio_compat=true`, `persist.adb.nonblocking_ffs=0`, `ro.usb.vid=18d1` + PIDs `4ee1`/`4ee2`/`4ee5`/`4ee6`/`4ee7`, `persist.sys.disable_rescue=true` (bring-up) | Prevents Mali r4p0 ColorFade crash, kernel 3.10 FunctionFS AIO hang, and Oreo `init` skipping undefined USB writes |
| Model / Orientation | `cm14` common hardcoded `ford` landscape flags (`landscape_mdpi`, `SWAP_XY`, `FLIP_X`, `FLIPPED_SCREEN`) | Moved TWRP theme to `austin/BoardConfig.mk` (`TW_THEME := portrait_mdpi`, `600x1024`, `ro.sf.hwrotation=0`, `persist.panel.orientation=0`), `TW_BRIGHTNESS_PATH := /sys/class/leds/lcd-backlight/brightness`, `PRODUCT_MODEL := Fire` (stock `build.prop` omits `ro.product.model`; `KFAUWI` is retail SKU, not in stock prop) | Matches actual `austin` portrait hardware & stock metadata |
| `init.mt8127.rc` / `ueventd` | Stale `pvrsrvctl`, `install-tee2.sh`, `mtk_wmt_detect.ko`, `vcodec_kernel_driver.ko`, `ril-3gddaemon`, `usbdongled`, `akmd*`, `mnld`, `em_svr`, `atci*`, `container.sqfs`, `iAmCdRom.iso`, `chomd` typo, `chmod -R 0777 /data/nvram` | Stripped all dead/absent services & typos; kept real MT8127/Fire OS services (`wmtLoader`, `conn_launcher -p /system/etc/firmware/`, `nvram_daemon`, `NvRAMAgent`, `kisd`, `rpmb_svc`, `amzn_drmprov`, `idme_sensorcal`, `gsensor_cali`, `thermal_manager`, `thermald`, `aal`, `pq`, `guiext-server`, `kpoc_charger`, `bat_logging`, `enableswap`, KSM, `Custom_Charging_Mode`); `/data/nvram` tightened to `0770`; `rootdir/Android.mk` prebuilts | Clean non-Treble Oreo boot without dead unit failures or missing `.ko` errors |
| Permissions XML | `cm14` copied barometer, compass (typo!), gyroscope, proximity, stepcounter, stepdetector, light, camera flash-autofocus | Restricted strictly to stock `55.6.5.9` features: `bluetooth`, `bluetooth_le`, `camera` (fixed-focus rear+front), `sensor.accelerometer`, `touchscreen.multitouch.jazzhand`, `usb.accessory`, `usb.host`, `wifi`, `wifi.direct`, `sip.voip`, `webview`, `tablet_core_hardware` | Matches real Fire 7 2017 hardware (stock `light.xml` is empty) |
| Media & Audio configs | `cm14` had `media_codecs_ffmpeg.xml`, `"1088h1920"` typo, 9 dead OMX entries in `mtk_omx_core.cfg`, legacy `audio_policy.conf` | Grounded `media_codecs.xml` & `media_profiles.xml` in stock `55.6.5.9`; cleaned `mtk_omx_core.cfg` to the 4 existing codec libs + Core; added Oreo XML `audio_policy_configuration.xml` (`USE_XML_AUDIO_POLICY_CONF := 1`); added clean UTF-8 `bt_did.conf` (`vendorId=0x1949`), `bt_stack.conf`, `wifi/*.conf`, `WMT_SOC.cfg`, `ACCDET.kl`, `lightning-device.kl/.idc`, `amazon_touch.idc` | Eliminates parse/missing-lib errors and enables Oreo XML audio policy |
| `sepolicy/` | `cm14` Nougat rules + modem/CCCI/fingerprint/NFC/IR/GPS-UART clutter + broad `get_prop(domain, mtk_property_type)` | `BOARD_SEPOLICY_VERS := 27.0` non-Treble rules (`exec_type, file_type`, uppercase `by-name/{MISC,LOGO,UBOOT,TEE1,PRO_INFO}`, scoped `get_prop`, removed duplicate `ro.serialno`, added `enableswap.te`, `hwservice_contexts` placeholder); starts permissive with `SELINUX_IGNORE_NEVERALLOWS := true` | Avoids Oreo `neverallow` / duplicate property errors while keeping bring-up clean |
| `proprietary-files.txt` | `cm14` had foreign `# Widevine - from crackling` SHA-1 pins, 11 missing `.so`s (`perfboost.mt8127.so`, 10 `libMtkOmx*`), 4 duplicates, `libstagefright_omx.so`, `libaudio-resampler.so`, unused bloat | **138** common + **22** `austin` = **160** verified entries from `analysis/stock_blobs.txt` (0 missing, 0 duplicates, 0 collisions with `configs/` or AOSP libs, native Fire OS `55.6.5.9` Widevine L3/PlayReady without external pins, added `lib/libshowlogo.so` caught by `DT_NEEDED` closure check) | Clean, legal local extraction directly from stock `55.6.5.9` |
| `extract-files.sh` / `setup-makefiles.sh` | Hardcoded `vendor/cm`, adb/dir only | Uses `vendor/lineage/build/tools/extract_utils.sh`; supports connected `adb`, local extracted `/system` dir, **or** direct stock `.bin`/`.zip` OTA extraction via `unzip` + `sdat2img.py` + `debugfs` with auto-cleanup `trap` | Reproducible local extraction without bundling binaries |
| `overlay/` | Generic CM14 overlay | Added `config_enableAutoPowerModes=true`, `config_automatic_brightness_available=false`, `config_multiuserMaximumUsers=3`, `config_animateScreenLights=false`, exact `thermal.policy.conf` CPU frequency steps (`598000`–`1300000` kHz) in `power_profile.xml`, `austin` portrait brightness defaults | Low-RAM & hardware-accurate Oreo defaults |

---

## 2. Automated Validation Results (No LOS 15.1 Source Tree Present)

Executed via `validate_dt.py` + `xmllint` + `bash -n` in WSL2 Ubuntu-22.04:
- **XML (`xmllint --noout`)**: 10/10 files valid (`manifest.xml`, `compatibility_matrix.xml`, `media_codecs.xml`, `media_codecs_performance.xml`, `media_profiles.xml`, `audio_policy_configuration.xml`, all 4 overlay XMLs).
- **Shell syntax (`bash -n`)**: 5/5 scripts valid (`extract-files.sh`, `setup-makefiles.sh` in both trees, `enableswap.sh`).
- **JSON**: `lineage.dependencies` valid (2 entries).
- **Blob verification**: 138 common + 22 `austin` = **160/160** uncommented paths exist verbatim in `analysis/stock_blobs.txt`; **0** invented paths, **0** duplicates, **0** `PRODUCT_COPY_FILES` collisions.
- **`DT_NEEDED` closure**: All non-AOSP dynamic dependencies of all 160 proprietary entries are satisfied (caught and added missing `lib/libshowlogo.so` needed by `bin/kpoc_charger`!).
- **Makefile hygiene**: 14 unique `LOCAL_MODULE` definitions, all local `PRODUCT_COPY_FILES` / `LOCAL_SRC_FILES` / `$(DEVICE_COMMON)/*` paths exist, all `TARGET_LD_SHIM_LIBS` targets and shim modules verified, all `mtk_omx_core.cfg` libs exist in stock & `proprietary-files.txt`, 0 forbidden/stale Android 9+/CM14 flags in active lines.
- **SELinux static check**: Every custom type referenced in `file_contexts`, `property_contexts`, and `service_contexts` is declared in `sepolicy/*.te`.
- **Cleanliness / zero binaries**: 86 files, **376,193 B (367.4 KiB; ~500 KiB on disk)**, **0** binary files (`.so`/`.bin`/`.fw`/`.img`/`.ko`/`.png`/`.zip`/etc.), **0** NUL bytes, **0** CRLF endings in `.sh`/`.rc`/`fstab*`.
- **Verifier #18 fixes applied & re-validated**:
  - `libshims/shim_gui.cpp`: declared `SurfaceControl::setLayer(uint32_t)` `extern` (no longer shadows `libgui`), added ARMv7 `void* self` (`r0`), return type `int32_t`.
  - `libshims/shim_camera.cpp`: added ARMv7 `void* self` (`r0`) on `GraphicBuffer::GraphicBuffer`, `GraphicBufferMapper::lock` (`int32_t` return), and `SensorManager::SensorManager` (returns `self`); documented `std::string` ABI TODO.
  - `libshims/shim_libwvm.cpp`: declared `MediaBufferGroup::acquire_buffer(..., bool)` `extern` (no longer shadows `libstagefright_foundation`), added ARMv7 `void* self`, proper `void*`/`bool`/`int32_t` return types (`return self` / `return false` / forwarding `false`).
  - `libshims/shim_binder.cpp`: also added ARMv7 `void* self` on `Parcel::readParcelFileDescriptor` and `IInterface::asBinder` (`nullptr`).
  - `austin/extract-files.sh` & `austin/setup-makefiles.sh`: changed `setup_vendor` 4th arg from `true` to `false` (device tree, not common tree).
  - Syntax check: `g++ -fsyntax-only -Wall -Wextra -std=c++14` passed with 0 warnings on `shim_gui.cpp`, `shim_binder.cpp`, `shim_libwvm.cpp`.
- **Note**: Wi-Fi NVRAM binary files (`nvram/WIFI`, `nvram/WIFI_CUSTOM`) and `charger/*.png` were intentionally omitted to keep zero binary files in `device/amazon/*`.

---

## 3. Open Items Requiring a Full LineageOS 15.1 Build & Runtime Testing

1. **Uncompiled build validation**: Full `lunch lineage_austin-userdebug && mka bacon` was NOT run (LOS 15.1 source tree is intentionally not downloaded). Verify exact Oreo 8.1 module/header compatibility for:
   - `wifi_hal/` and `wpa_supplicant_8_lib/` against LOS 15.1 `external/wpa_supplicant_8` / `hardware/libhardware_legacy`.
   - `libshims/` mangled symbols against LOS 15.1 `libbinder`, `libui`, `libgui`, `libmedia`, `libstagefright_foundation`.
   - `android.hardware.usb@1.0-service.basic` (commented out in `mt8127.mk`; enable only if present in your LOS 15.1 checkout).
2. **Legacy API 22 HAL runtime risks** (see `Yanny57` notes in `analysis/upstream_report.md`):
   - **Graphics (`libMali.so` r4p0-00rel0)**: Verify `hwcomposer.mt8127.so` + `hwc2on1adapter` blending and `graphics.allocator@2.0` passthrough stability.
   - **Audio (`audio.primary.mt8127.so`)**: Confirm `NvRAMAgent` binder connectivity (Oreo `audio@2.0-service` normally talks to `/dev/vndbinder` unless run passthrough or patched to `/dev/binder`), headset/speaker routing, `libsmartvolume`, and `SIGPIPE` handling on `dumpsys`.
   - **Camera (HAL1)**: Verify dual-sensor detection (`GC2355`/`SP2509`, `GC0312`/`SP0A19`) and `frameworks/av` MTK color format / HAL1 patches if needed.
   - **OMX Video**: Verify `OMX.MTK.VIDEO.DECODER.*` and `ENCODER.*` stability (`Yanny57` fell back to SW encoding on 18.1) and `seccomp/mediacodec-seccomp.policy` syscalls.
   - **Keymaster / Lockscreen**: Test `keystore.mt8127.so` under `keymaster@3.0-impl` passthrough + `gatekeeperd` software fallback (may need software keymaster fallback if MTEE blob fails Oreo API checks).
   - **Bluetooth & Wi-Fi NVRAM**: Verify `nvram_daemon` initializes `/data/nvram/APCFG/APRDEB/{WIFI,WIFI_CUSTOM}` without bundled seed files, `bt-vendor` packet transport over `/dev/stpbt`, and `ro.usb.*` switching.
   - **Sensors**: Confirm accelerometer rotation & `CLOCK_MONOTONIC` vs `CLOCK_BOOTTIME` timestamps.
   - **TWRP Touch**: Confirm `gt91xx` touch axes on portrait `600x1024` inside TWRP (`austin/BoardConfig.mk` comments).
3. **SELinux policy compilation**: `sepolicy/*.te` and `*_contexts` were NOT compiled with `checkpolicy`/`secilc` against LOS 15.1 `system/sepolicy`. Audit build-time `neverallow` / macro issues and runtime `avc: denied` logs before removing `SELINUX_IGNORE_NEVERALLOWS` and switching off `androidboot.selinux=permissive`.
4. **USB mass storage LUN path & LK cmdline**: Verify `/sys/devices/platform/mt_usb/musb-hdrc.0.auto/gadget/lun%d/file` and whether unlocked `austin` LK appends or overwrites `boot.img` cmdline during normal boot.
5. **Physical `austin` GPT check & `/system` size**: Confirm `boot`/`recovery` are 16 MiB on a live `austin` GPT dump (16 MiB matches `ford_repart.c` and `cm14`/`chaosmaster` `austin`), and measure final `system.img` size against `1,258,291,200` B (switch `languages_full.mk` to `languages_default.mk` if tight).
6. **`amonet` flashing rule**: Never flash raw `boot.img` via `dd` or `fastboot` on `amonet`-unlocked Fire 7 (`amonet` microloader lives at `0x0..0x3FF`, shifting `ANDROID!` to `0x400..0x7FF`). Always flash TWRP zips.

---

## 4. Exact Instructions to Extract Proprietary Blobs Locally

Place `device/amazon/mt8127-common` and `device/amazon/austin` inside a LineageOS 15.1 checkout, then run **one** of:

```bash
# A. Directly from your official local Fire OS 55.6.5.9 .bin (recommended; needs unzip, python3, sdat2img.py, debugfs)
./device/amazon/mt8127-common/extract-files.sh "C:/Users/takok/Desktop/fire7 2017/stock/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin"
./device/amazon/austin/extract-files.sh "C:/Users/takok/Desktop/fire7 2017/stock/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin"
# (On WSL2 use /mnt/c/Users/takok/Desktop/fire7\ 2017/stock/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin)

# B. From a pre-extracted /system dump directory
./device/amazon/mt8127-common/extract-files.sh /path/to/system_dump
./device/amazon/austin/extract-files.sh /path/to/system_dump

# C. From a live Fire OS 55.6.5.9 austin tablet connected via adb
./device/amazon/mt8127-common/extract-files.sh
./device/amazon/austin/extract-files.sh
```

Note: `lib/libstlport.so` (required by **46** stock blobs) is included in `mt8127-common/proprietary-files.txt`. All generated vendor makefiles are written to `vendor/amazon/mt8127-common/` and `vendor/amazon/austin/` and never committed to `device/`.
