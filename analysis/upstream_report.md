# Amazon Fire 7 (7th Gen, 2017 — `austin`) Upstream Research Report

Target: **LineageOS 15.1 (Android 8.1 Oreo, API 27)** bring-up on Amazon Fire 7 (7th Gen, 2017, codename `austin`, SoC MediaTek MT8127 / MT8127D, Mali-450 MP4, 1 GB RAM, 32-bit ARM).

> **Compliance / Hard-Rule Verification**
> - Zero LineageOS 15.1 source trees downloaded.
> - Zero `vendor_*` / `proprietary_vendor_*` repositories cloned or fetched.
> - Zero proprietary binaries (`.so`, `.bin`, `.fw`, `.img`, `.ko`, `.apk`, `.jar`) downloaded.
> - `Yanny57/device_amazon_mt8127-common` (which contains 6 prebuilt `.so` files in `sphal/`) and `chaosmaster/android_device_amazon_austin` (which contains `overlay-binaries/libjni_latinimegoogle.so` and `recovery.img`) were **NOT** cloned; only pure-text files were inspected via GitHub API/raw endpoints.
> - Automated extension audit across `ref/` confirmed **0** binary/archive files (outside `.git/`).

---

## 1. Device Lineage: `austin` vs `ford` vs `mustang`

| Codename | Model | Year | SoC | Arch | Notes |
| --- | --- | --- | --- | --- | --- |
| `ford` | Fire 7 (5th Gen) | 2015 | MT8127 | 32-bit `armv7-a-neon` (`cortex-a7`) | Shares `mt8127-common` with `austin`. LVDS display (`hx8282_a01_lvds_dpi_vdo*`), `1024x600`, `ro.sf.hwrotation=270`. |
| **`austin`** | **Fire 7 (7th Gen)** | **2017** | **MT8127** | **32-bit `armv7-a-neon` (`cortex-a7`)** | **Target device.** MIPI DSI display (`nt51021_inx_dsi_vdo_*` / `ota7290b_*`), `600x1024`, `ro.sf.hwrotation=0`. Shares `mt8127-common` with `ford`. |
| `mustang` | Fire 7 (9th Gen) | 2019 | MT8163 | 64-bit capable (32-bit userspace on Fire OS 6) | Different SoC — NOT compatible with `mt8127-common`. |

### Confirmed `austin` vs `ford` Differences
From diffing `cm14-mt8127/kernel_amazon_mt8127-common` `arch/arm/configs/austin_defconfig` vs `ford_defconfig` (only **17 lines** differ across ~89 KB) and `cm14-mt8127/device_amazon_austin` vs `device_amazon_ford`:

1. **Project flag**: `austin` sets `CONFIG_AUSTIN_PROJECT=y`.
2. **LCD / Display**:
   - `austin`: MIPI DSI (`nt51021_inx_dsi_vdo_kd`, `ota7290b_auo_dsi_vdo_kd`, `nt51021_inx_dsi_vdo_inx`, `ota7290b_auo_dsi_vdo_tpv`, `ota7290b_hsd_dsi_vdo_kd`, `nt51021_inx_dsi_vdo_txd`), `CONFIG_LCM_WIDTH="600"`, `CONFIG_LCM_HEIGHT="1024"`, `CONFIG_MTK_LCM_PHYSICAL_ROTATION="0"`, `ro.sf.hwrotation=0`.
   - `ford`: LVDS (`hx8282_a01_lvds_dpi_vdo*`), `1024x600`, `ROTATION="270"`, `ro.sf.hwrotation=270`.
3. **Camera sensors** (`CONFIG_CUSTOM_KERNEL_IMGSENSOR`):
   - `austin`: `sp2509_mipi_raw gc2355_mipi_raw_huaquan sp0a19_raw gc0312_mipi_raw`
   - `ford`: `gc2355_mipi_raw gc2355_mipi_raw_qunhui gc0312_yuv hi704_yuv`
   - `cm14-mt8127/device_amazon_austin` commit `9b61c571` (`2022-01-29`) and `mt8127-common` commit `887c8d25` specifically fixed `austin` camera module detection (cross-check against stock `.bin` sensor blobs/drivers!).
4. **Additional `austin` kernel configs**: `CONFIG_MTK_SN2871_SUPPORT=y`, `CONFIG_MTK_BATTERY_LIFETIME_DATA_SUPPORT=y`, `CONFIG_I2C_CHARDEV=y`, `CONFIG_MTK_HALL_SENSOR=y`.
5. **Security config delta**: `ford_defconfig` sets `CONFIG_SECURITY_PERF_EVENTS_RESTRICT=y`; `austin_defconfig` does not.
6. **Extra `austin`-specific proprietary file entries** (vs `ford` in `cm14-mt8127` `proprietary-files.txt` text listing — must be sourced strictly from local stock `.bin`!):
   - `lib/libasp.so`, `lib/libcjson.so`
   - `vendor/etc/audio-algorithms/{AFE,coefs_FilterBank,EQ_2048,MBCL}.cfg`
   - `vendor/smartvolume/austin/*.csv` (instead of `ford/`), with `ro.smartvolume.config=/system/vendor/smartvolume/austin/`
   - Both share `etc/.tp/thermal.policy.conf`, `lib/libcam.paramsmgr.so`, `lib/libcameracustom.so` (device-specific versions!).

### Existing Community Custom ROM Landscape
- **LineageOS 14.1 (Android 7.1.2)**: Primary stable port for `ford` + `austin` under [`cm14-mt8127`](https://github.com/cm14-mt8127) (by `ggow` & contributors; XDA thread `[ROM][unlocked][ford,austin] Lineage-14.1`).
- **LineageOS 15.1 / 16.0 for `austin`**: No established public `lineage-15.1` or `lineage-16.0` device tree for `austin` was found on GitHub.
- **LineageOS 18.1 (Android 11) for `ford` (MAJOR DISCOVERY!)**: [`Yanny57`](https://github.com/Yanny57) published an active **LineageOS 18.1** port for `ford` (pushed `2026-12-19`) built directly on top of `cm14-mt8127`! Critically, its kernel repo contains commit `a0525cff` (**`ford: Kernel updates for Android 8.1`**) and its common tree documents **every single Nougat-blob compatibility workaround** (shimming, audio HAL wrapper, EGL wrapper, camera HAL1, HWC2on1, BT packet transport, sensors timestamps, `arm-eabi-4.8` requirement, amonet boot header warning).

---

## 2. Reference Repositories Found & Cloned into `ref/`

### Cloned Clean Repositories (`--depth 1`, total `ref/` = **1.27 MB**, 0 binaries)

| Local Path | Repo & Branch | HEAD Commit & Date | Disk Size | Purpose |
| --- | --- | --- | --- | --- |
| `ref/cm14_device_amazon_austin` | [`cm14-mt8127/device_amazon_austin`](https://github.com/cm14-mt8127/device_amazon_austin) (`cm-14.1`) | `9b61c571` (`2022-01-29`) `camera: fix detection of austin camera module` | 0.07 MB | Base LOS 14.1 `austin` device tree (13 text files). |
| `ref/cm14_device_amazon_ford` | [`cm14-mt8127/device_amazon_ford`](https://github.com/cm14-mt8127/device_amazon_ford) (`cm-14.1`) | `191e6b47` (`2022-01-29`) `camera: fix detection of ford camera module` | 0.06 MB | Comparison against `austin`. |
| `ref/cm14_device_amazon_mt8127-common` | [`cm14-mt8127/device_amazon_mt8127-common`](https://github.com/cm14-mt8127/device_amazon_mt8127-common) (`cm-14.1`) | `dbc1218b` (`2023-06-26`) `toolchain: set path to linux cross compiler properly` | 0.86 MB | Base LOS 14.1 common tree (130 files: `BoardConfigCommon.mk`, `mt8127-common.mk`, `mkbootimg.mk`, `liblights`, `libshims`, `media`, `rootdir`, `seccomp`, `sepolicy`, `wifi_hal`, `wpa_supplicant_8_lib`, `patches/frameworks/av`). |
| `ref/yanny57_device_amazon_ford` | [`Yanny57/device_amazon_ford`](https://github.com/Yanny57/device_amazon_ford) (`lineage-18.1`) | `611b2d40` (`2026-11-13`) `ford: Number same-day bug-fix builds` | 0.08 MB | Modern Android 8.1+→11 bring-up notes (`README.md`, `vendor.prop`, `local_manifests/ford.xml`). |

Text-only snapshots saved under `ref/` (no binaries):
- `ref/cm14_austin_defconfig.txt` (0.09 MB) — from `cm14-mt8127/kernel_amazon_mt8127-common` (`cm-14.1`)
- `ref/cm14_ford_defconfig.txt` (0.09 MB) — from `cm14-mt8127/kernel_amazon_mt8127-common` (`cm-14.1`)
- `ref/yanny57_mt8127_common_notes.txt` (0.03 MB) — selected text files from `Yanny57/device_amazon_mt8127-common` (`lineage-18.1`), strictly excluding `sphal/*.so`.

### Notable Repos Inspected via API (NOT Cloned)

| Repo | Branch | GitHub Size | Why Not Cloned |
| --- | --- | --- | --- |
| [`Yanny57/device_amazon_mt8127-common`](https://github.com/Yanny57/device_amazon_mt8127-common) | `lineage-18.1` | ~28 MB | Contains 6 prebuilt `.so` files in `sphal/` (`libbinder.so`, `libui.so`, etc.); read text files only. |
| [`amazon-oss/android_device_amazon_mt8127-common`](https://github.com/amazon-oss/android_device_amazon_mt8127-common) | `cm-14.1` | 20 KB | Tiny skeleton (`BoardConfigCommon.mk` read via API); less complete than `cm14-mt8127`. |
| [`chaosmaster/android_device_amazon_austin`](https://github.com/chaosmaster/android_device_amazon_austin) | `master` | ~30.7 MB | TWRP/older tree containing `overlay-binaries/libjni_latinimegoogle.so` and `recovery.img`; `BoardConfig.mk` read via API (confirmed `TW_AMONET := true` + `microloader.cpp`). |
| `cm14-mt8127/vendor_*`, `Yanny57/vendor_*`, `turtleletortue/android_vendor_*`, `amazon-oss/android_vendor_*` | — | — | **Explicitly skipped/forbidden** (proprietary vendor repos). |

---

## 3. Kernel Source Candidates (Not Cloned Yet — Awaiting Coordinator Approval)

### Amazon Official GPL Releases
Amazon hosts Fire tablet kernel compliance archives on its [Source Code Notice for Kindle E-Readers and Fire Tablets](https://www.amazon.com/gp/help/customer/display.html?nodeId=201452630) page (and community mirror orgs like `fireos-archive`). For Fire 7 7th Gen (`austin`, Fire OS 5.x), Amazon's stock kernel drop is **Linux 3.10.54** (mirrored by `GjergjiFloychi/android_amazon_austin_kernel` below). No direct tarball for `55.6.5.9` was fetched; note that `firmware` will extract the exact stock kernel banner/config from the local `.bin` for diffing.

### GitHub Kernel Repo Comparison

| Repository | Branch | Linux Version | GitHub Repo Size (full history) | `austin_defconfig`? | Android 8.1 Readiness | Activity |
| --- | --- | --- | --- | --- | --- | --- |
| **[`Yanny57/kernel_amazon_mt8127-common`](https://github.com/Yanny57/kernel_amazon_mt8127-common)** | `lineage-18.1` | **3.10.108** | 695,635 KB (~679 MB) | **Yes** (inherited unchanged from `40453057`) | **Best.** Directly adds commit `a0525cff` (*"ford: Kernel updates for Android 8.1"*) + ambient caps + `O_TMPFILE` + `xt_qtaguid` + `mt_wifi` IPv6 suspend fix. | `2026-12-19` (active!) |
| [`cm14-mt8127/kernel_amazon_mt8127-common`](https://github.com/cm14-mt8127/kernel_amazon_mt8127-common) | `cm-14.1` | **3.10.108** | 684,707 KB (~669 MB) | **Yes** (`HEAD` = `40453057`: `config: austin: disable squashfs`) | Needs manual port of Android 8.1 binder/hwbinder/vndbinder + `mmap_rnd_bits` + uid/namespace fixes. | `2022-02-05` |
| [`amazon-oss/android_kernel_amazon_mt8127`](https://github.com/amazon-oss/android_kernel_amazon_mt8127) | `lineage-18.1` | **3.10.96** | 835,006 KB (~815 MB) | **Yes** (present in `arch/arm/configs/`) | Older LTS sublevel (`3.10.96` vs `.108`); larger repo; last commit `2023-08-26` (pushed `2026-11-13`). | `2026-11-13` |
| [`GjergjiFloychi/android_amazon_austin_kernel`](https://github.com/GjergjiFloychi/android_amazon_austin_kernel) | `master` | **3.10.54** | 140,205 KB (~137 MB) | Stock `austin` | Stock Fire OS 5.x drop used for postmarketOS; missing years of LTS fixes + all LOS/Oreo patches. Useful only as reference for stock `austin` driver diffs if `.bin` differs. | `2021-07-18` |
| [`f-izzo/android_kernel_amazon_mt8127d`](https://github.com/f-izzo/android_kernel_amazon_mt8127d) | `master` | **3.10.54** | 140,095 KB (~137 MB) | Fire TV Stick 2 (`tank`), not tablet | Wrong device profile (no tablet LCM/camera/battery). | `2019-09-27` |
| [`chaosmaster/android_kernel_amazon_ford`](https://github.com/chaosmaster/android_kernel_amazon_ford) | `cm-12.1` | **3.10.54** | 140,579 KB (~137 MB) | `ford` only | Old CM-12.1 base. | `2016-01-30` |

> **Recommendation**: Use **`Yanny57/kernel_amazon_mt8127-common` (`lineage-18.1`, `--depth 1`)** as the primary kernel base — wait for coordinator approval + disk-budget check before cloning (~150–250 MB estimated for `--depth 1` shallow pack, vs 679 MB full history).
>
> **Why**: It is directly descended from `cm14-mt8127/kernel_amazon_mt8127-common` HEAD (`40453057`), preserves `austin_defconfig` untouched, and already carries the exact **Android 8.1** backports in commit `a0525cff` plus critical stability fixes:
> - `a0525cff` (`ford: Kernel updates for Android 8.1`):
>   - Backports `HAVE_ARCH_MMAP_RND_BITS` (`arch/Kconfig`, `arch/arm/Kconfig`, `arch/arm/mm/mmap.c`, `kernel/sysctl.c`, `mm/mmap.c`) — required by Oreo `init`.
>   - Updates `drivers/staging/android/binder.c` & `uapi/binder.h`: adds `BINDER_TYPE_FDA`, `BINDER_TYPE_PTR`, `binder_object_header`, `binder_fd_object`, `binder_buffer_object`, `binder_fd_array_object`, `binder_transaction_data_sg`, **`BC_TRANSACTION_SG` / `BC_REPLY_SG`**, `BINDER_GET_PEER_PID`, and `CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"`.
>   - Fixes `kuid_t` / `kgid_t` (`__kuid_val`, `uid_eq`, `make_kgid`) for `CONFIG_USER_NS=y` across `fs/proc/base.c`, `kernel/sched/core.c`, `security/commoncap.c`, `net/netfilter/xt_qtaguid.c`, `xt_quota2.c`, `net/ipv4/*`, `net/ipv6/*`, and MTK drivers (`wmt_dev.c`, `gl_kal.c`, `mlog_logger.c`, `mt_storage_logger.c`, `mtk_ts_bts.c`, `mtk_thermal_monitor.c`, `idme.c`).
> - `dfd3a7fb`: `O_TMPFILE` in `include/uapi/asm-generic/fcntl.h`.
> - `2a8f7b4a`: Backport ambient capabilities (`PR_CAP_AMBIENT`).
> - `3da98981`: Binder unused fd slots fix in fd arrays.
> - `36437007`: PM synchronous `"mem"` suspend with earlysuspend (`mtkfb.c`).
> - `f82b1a3e`: `xt_qtaguid` ignore owner rules on kernel sockets.
> - `9e38cdd3`: `mt_wifi` fix suspend address filter on resume and IPv6.
> - **IMPORTANT CAVEATS when using `Yanny57` for LOS 15.1**:
>   1. **Revert/skip commit `b5feb03c`** (`connectivity: read WMT config and Wi-Fi firmware from /vendor/odm/firmware/` and `/odm/firmware/`) IF staying **non-Treble** (stock partition layout, firmware at `/system/etc/firmware/`). Keep it only if moving firmware to `/vendor/odm/firmware/`.
>   2. Port the 10 Oreo lines added to `ford_defconfig` in `a0525cff` over to **`austin_defconfig`** (they were only applied to `ford_defconfig`!).
>   3. **Toolchain MUST be GCC 4.8 (`arm-eabi-4.8`)**: `Yanny57` explicitly confirmed GCC 4.9 kernels reset seconds into boot (before ram console init).
>   4. Note that `Makefile` in `Yanny57` still says `3.10.108` (`3.18.0-` uname spoof is not needed for Android 8.1 Oreo; it was only for Android 10/11 ART JIT `memfd_create`). Also verify `d08c9e27` / `9e46e820` (`memfd_create`, cpufreq, fib) and `a0431335` (`getrandom`) don't break Oreo userspace or introduce unwanted `uname` spoofing.
>   5. **Check `55.6.5.9` stock kernel differences**: Amazon may have changed panel/touch/charger/sensor/idme drivers slightly between earlier Fire OS 5.x drops and `55.6.5.9` — compare against `firmware`'s extracted `stock_kernel.config` & driver symbols once available!

---

## 4. Bootloader / `amonet` / `boot.img` Quirks (`austin`, Fire OS 5.6.x / 5.7.x)

- **Bootloader unlock**: Fire 7 7th Gen (`austin`) requires **`amonet-austin-v1.4.1.zip`** (distinct from `amonet-ford-v1.4.1`!). On Fire OS 5.6.x / 5.7.x preloaders (including `55.6.5.9`), software-only entry is blocked; unlocking requires opening the chassis and **shorting the hardware test point** to enter MediaTek bootrom mode via Linux (`bootrom-step.sh` + `python3-serial`, with `ModemManager` disabled). *(Documented only — no exploit binaries downloaded.)*
- **Plain `ANDROID!` `boot.img` (NO MTK 512-byte headers on kernel/ramdisk!)**:
  - `BOARD_KERNEL_BASE := 0x80000000`, `BOARD_KERNEL_PAGESIZE := 2048`
  - `--kernel_offset 0x00008000 --ramdisk_offset 0x04000000 --second_offset 0x00f00000 --tags_offset 0x00000100`
  - **Correction (verified against `cm14`, `Yanny57`, `amonet`, and stock `lk.bin`)**: `cm14_device_amazon_mt8127-common/mkbootimg.mk` (which prepends 512 B `0x58881688` MTK headers) is **dead, unincluded boilerplate** — neither `cm14` nor `Yanny57` includes it in `BoardConfigCommon.mk`. Stock `55.6.5.9` `boot.img` has **NO** MTK headers on kernel or ramdisk, and stock `lk.bin` explicitly handles plain `ANDROID!` images (`no mkimg header in kernel image` / `no mkimg header in ramdisk image`; `0x58881688` wraps `lk.bin` itself at offset 0). Do **NOT** wire `BOARD_CUSTOM_BOOTIMG_MK` to `mkbootimg.mk`.
  - **LK `cmdline` behavior**: Stock `lk.bin` starts from `console=tty0 console=ttyMT3,921600n1 root=/dev/ram`, appends `androidboot.*` (`prod`, `unlocked_kernel`, `rpmb_state`, `secure_cpu`, `usbconfig`, `mblogenable`, `serialno`, `bootreason`) + `lcm=`, and contains `APPEND KERNEL CMDLINE` in fastboot handling. Normal-boot appending of `boot_hdr.cmdline` is standard in `cm14`/`Yanny57`, though should be verified on hardware at bring-up.
- **CRITICAL `amonet` flashing rule**: Verified in [`chaosmaster/amonet`](https://github.com/chaosmaster/amonet/blob/mt8127-austin/lk-payload/main.c) (`mt8127-austin`): `amonet` stores a 1024 B (`0x400`) `microloader.bin` at offset `0x0..0x3FF` of `boot`/`recovery` and shifts the real `ANDROID!` header to `0x400..0x7FF`, then `lk-payload` demangles it back to offset 0 when LK reads it. Therefore **never flash raw `boot.img` via `dd` or `fastboot`** — always flash via **TWRP** so microloader stays intact.
- **Partition sizes (stock layout)**:
  - `boot`: 16 MiB (`16777216`, 32,768 sectors; on `ford_repart.c` `kFixed[10]`: LBA `43776..76543`, same convention across `cm14`/`chaosmaster` `austin` — note `austin` physical GPT dump is not in our local refs).
  - `recovery`: 16 MiB (`16777216`, 32,768 sectors; `ford` LBA `76544..109311`).
  - `system`: 1200 MiB (`1258291200`) — **NO `/vendor` partition on stock!**
  - `userdata`: ~5.8 GiB (`6227082752` on 8 GB SKU)
  - Block path: `/dev/block/platform/mtk-msdc.0/by-name/{system,userdata,cache,boot,recovery,MISC,UBOOT,TEE1}`
  - *Check whether LOS 15.1 fits inside 1200 MiB `/system`!* (LineageOS 15.1 minimal tablet WiFi-only without GApps typically fits in ~700–1000 MiB; confirm once built or add slimming options.)
- **USB VID/PID**: Stock `build.prop`/`default.prop`/`lk.bin` and `cm14`/`chaosmaster` `austin` do not define `ro.usb.vid` / `ro.usb.pid.*`. Amazon's VID is `1949` (exact stock `austin` PIDs unconfirmed in local refs). `Yanny57/device_amazon_ford/vendor.prop` defines standard Google IDs: `ro.usb.vid=18d1`, `ro.usb.pid.mtp=4ee1`, `ro.usb.pid.mtp.adb=4ee2`, `ro.usb.pid.ptp=4ee5`, `ro.usb.pid.ptp.adb=4ee6`, `ro.usb.pid.adb=4ee7`.

---

## 5. Exact LineageOS 15.1 (Android 8.1) Delta Checklist from LOS 14.1 (`cm-14.1`)

Verified directly against `LineageOS/android_build`, `LineageOS/android_system_sepolicy`, `LineageOS/android_vendor_lineage`, `LineageOS/android_bionic`, and `LineageOS/android_device_samsung_msm8974-common` / `klte-common` on branch **`lineage-15.1`**.

### A. Build System & Naming Renames
| Item | `cm-14.1` (`ref/cm14_*`) | `lineage-15.1` |
| --- | --- | --- |
| Product makefile | `lineage.mk` (inherits `vendor/cm/config/common_full_tablet_wifionly.mk` via `cm.mk`) | `lineage_austin.mk` inheriting **`vendor/lineage/config/common_full_tablet_wifionly.mk`** (verified exists on `lineage-15.1`!). |
| `AndroidProducts.mk` | Points to `full_austin.mk` | Point to `lineage_austin.mk` (or keep `full_austin.mk` + add `lineage_austin.mk` and `COMMON_LUNCH_CHOICES` / `vendorsetup.sh`). |
| Dependency manifest | `cm.dependencies` | `lineage.dependencies` (referencing `lineage-15.1` branches). |
| Shims variable | `LINKER_FORCED_SHIM_LIBS` | **`TARGET_LD_SHIM_LIBS`** (verified in `LineageOS/android_bionic` `lineage-15.1` commit `a6fb1155` and `klte-common`!). |
| `sepolicy` version & macros | Implicit | **`BOARD_SEPOLICY_VERS := 27.0`** (verified `sepolicy_major_vers := 27`, `sepolicy_minor_vers := 0` in `LineageOS/android_system_sepolicy/lineage-15.1/Android.mk`). Remove any `BOARD_SEPOLICY_REPLACE`/`IGNORE` (now hard error) or `BOARD_SEPOLICY_UNION` (deprecated warning). |

### B. `BoardConfig.mk` / `BoardConfigCommon.mk` Key Flags
- **Non-Treble mode (recommended for stock `austin` 8 GB layout without repartitioning)**:
  - Leave `PRODUCT_FULL_TREBLE_OVERRIDE` unset (or `false`). Verified in `LineageOS/android_build/lineage-15.1/core/config.mk`: default is `PRODUCT_FULL_TREBLE := false`, which automatically sets `PRODUCT_COMPATIBILITY_MATRIX_LEVEL := legacy`!
  - Set `DEVICE_MANIFEST_FILE := $(DEVICE_COMMON)/manifest.xml` and `DEVICE_MATRIX_FILE := $(DEVICE_COMMON)/compatibility_matrix.xml`. (Non-Treble LOS 15.1 devices such as `msm8974-common` and `hammerhead` still provide both!)
  - Keep `TARGET_COPY_OUT_VENDOR` unset (default `/system/vendor`), avoiding eMMC repartitioning. *(Contrast: `Yanny57`'s LOS 18.1 forced Treble + repartitioned eMMC to add a 256 MiB `/vendor` p14.)*
- **Binder ABI**: **`TARGET_USES_64_BIT_BINDER := false`** (CRITICAL! Do NOT copy `true` from Qualcomm `msm8974`/`hammerhead`; `austin` is 32-bit ARM with `CONFIG_ANDROID_BINDER_IPC_32BIT=y`).
- **Kernel**:
  - `BOARD_KERNEL_IMAGE_NAME := zImage`, `TARGET_KERNEL_CONFIG := austin_defconfig`, `TARGET_KERNEL_SOURCE := kernel/amazon/mt8127-common`
  - `TARGET_KERNEL_CROSS_COMPILE_PREFIX := arm-eabi-` with **`arm-eabi-4.8`** (NOT 4.9!).
  - Do **NOT** set `BOARD_CUSTOM_BOOTIMG_MK` to `mkbootimg.mk` (dead leftover boilerplate; stock `55.6.5.9` and `amonet` both use plain `ANDROID!` `boot.img` with NO 512 B MTK headers on kernel/ramdisk).
  - `BOARD_KERNEL_CMDLINE := androidboot.hardware=mt8127 androidboot.selinux=permissive` (temporarily permissive for bring-up).
- **Graphics / Display / Memory**:
  - `USE_OPENGL_RENDERER := true`, `TARGET_USES_ION := true`, `TARGET_USES_OVERLAY := true`, `TARGET_USES_HWC2 := false`, `NUM_FRAMEBUFFER_SURFACE_BUFFERS := 3`, `TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS := true`.
  - Check `MALLOC_SVELTE := true` (optional for 1 GB RAM) and `build/target/product/go_defaults.mk` / `phone-xhdpi-1024-dalvik-heap.mk` (1 GB RAM device — note `cm14` wrongly inherited `phone-xxhdpi-2048-hwui-memory.mk`, and `Yanny57` explicitly warns `go_defaults` without `heapstartsize=8m`/`heaptargetutilization=0.75`/`heapminfree=512k`/`heapmaxfree=8m` causes constant GC jank!).
  - Check **`TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := true`** if `firmware`'s ELF audit shows `DT_TEXTREL` in stock MTK `.so` blobs (LineageOS 15.1 bionic supports this via commit `7d89fe8f`).
- **Camera**: `TARGET_HAS_LEGACY_CAMERA_HAL1 := true` (and evaluate `TARGET_NEEDS_LEGACY_CAMERA_HAL1_DYN_NATIVE_HANDLE := true` as used by `msm8974-common`).
- **Wi-Fi / BT**: `BOARD_WLAN_DEVICE := MediaTek`, `WPA_SUPPLICANT_VERSION := VER_0_8_X`, `BOARD_HOSTAPD_DRIVER := NL80211`, `BOARD_WPA_SUPPLICANT_DRIVER := NL80211`, `BOARD_HOSTAPD_PRIVATE_LIB := lib_driver_cmd_mt66xx`, `BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_mt66xx`, `WIFI_DRIVER_FW_PATH_PARAM := /dev/wmtWifi`, `BOARD_HAVE_BLUETOOTH_MTK := true`, `BOARD_BLUETOOTH_DOES_NOT_USE_RFKILL := true`.
- **Audio**: `USE_XML_AUDIO_POLICY_CONF := 1` (recommended on Oreo/15.1, or legacy `audio_policy.conf` if `audio_hw_wrapper` expects it — confirm with `audio_policy_configuration.xml` from `Yanny57`).
- **Disable API check**: `WITHOUT_CHECK_API := true` (if Lineage SDK/API checks fail).
- **SELinux**: `BOARD_SEPOLICY_DIRS += $(DEVICE_COMMON)/sepolicy`, `BOARD_SEPOLICY_VERS := 27.0`, `BOARD_SECCOMP_POLICY += $(DEVICE_COMMON)/seccomp`. Note: `SELINUX_IGNORE_NEVERALLOWS := true` may be required during bring-up for legacy MTK daemons (userdebug only).
- **Orientation**: `austin` has `ro.sf.hwrotation=0` (portrait `600x1024`), unlike `ford` (`270`). Verify recovery touch flags (`RECOVERY_TOUCHSCREEN_SWAP_XY` / `FLIP_X` / `BOARD_HAS_FLIPPED_SCREEN` in `cm14` `BoardConfigCommon.mk` look like `ford` defaults — verify against `austin`'s touch/LCM in `chaosmaster` + `firmware`!).

### C. HIDL HAL `PRODUCT_PACKAGES` & `manifest.xml` (LOS 15.1 Non-Treble, Wi-Fi-Only MT8127 Tablet)

Reference baseline: `msm8974-common` (`lineage-15.1`) + `Yanny57` MT8127 (`manifest.xml` / `mt8127-common.mk`), adapted for Android 8.1 Oreo:

| HIDL Package | Version | LOS 15.1 Transport | `PRODUCT_PACKAGES` | MT8127 / `austin` Notes |
| --- | --- | --- | --- | --- |
| `audio` / `audio.effect` | `@2.0` | `passthrough` (32) or `hwbinder` | `android.hardware.audio@2.0-impl`, `android.hardware.audio.effect@2.0-impl`, `android.hardware.audio@2.0-service` (or MTK custom `service.cpp` talking to `/dev/binder` for `NvRAMAgent`!) | Check `audio.primary.mt8127` ABI vs Oreo `audio_hw_device` (note: `get_microphones` & `flags` field were added in Android **P/9**, NOT Oreo 8.1 — verify exact Oreo struct layout before wrapping!). |
| `bluetooth` | `@1.0` | `passthrough` (32) or `hwbinder` | `android.hardware.bluetooth@1.0-impl`, (`-service` if `hwbinder`) | Stock MTK BT uses packet-oriented transport / `/dev/stpbt` — verify `Yanny57` BT patches `0003`/`0004` & `system/bt` `0001`. |
| `camera.provider` / `camera.device` | `@2.4` / `@1.0` | `hwbinder` | `android.hardware.camera.provider@2.4-impl`, `android.hardware.camera.provider@2.4-service`, `camera.device@1.0-impl` | Legacy HAL1 blob; likely needs `frameworks/av` & `hardware/interfaces` MTK HAL1 patches + `libshim_libcamera`. |
| `configstore` | `@1.0` | `hwbinder` | `android.hardware.configstore@1.0-service` | **Mandatory in Oreo 8.1** for SurfaceFlinger! (`@1.1` is Pie/9). |
| `drm` | `@1.0` | `hwbinder` | `android.hardware.drm@1.0-impl`, `android.hardware.drm@1.0-service` | Widevine L3 only if present in local stock `.bin` (do NOT fetch from internet!). |
| `graphics.allocator` | `@2.0` | **`passthrough` (32)** (preferred!) or `hwbinder` | `android.hardware.graphics.allocator@2.0-impl` (omit `-service` if passthrough) | **`Yanny57` explicitly warns**: legacy MT8127 gralloc framebuffer buffers only work in the allocating process -> **use `passthrough` arch="32"**! |
| `graphics.mapper` | `@2.0` | **`passthrough` (32)** | `android.hardware.graphics.mapper@2.0-impl` | Always passthrough. |
| `graphics.composer` | `@2.1` | `hwbinder` (via hwc2on1) | `android.hardware.graphics.composer@2.1-impl`, `android.hardware.graphics.composer@2.1-service` | Legacy HWC1 blob -> `hwc2on1adapter` needs `Yanny57` patches `0002`, `0005`, `0007` (check Oreo applicability for framebuffer handles & blended layers). |
| `keymaster` | `@3.0` | `passthrough` (32) or `hwbinder` | `android.hardware.keymaster@3.0-impl` (+ `-service` if `hwbinder`) | Stock MTK `keystore.mt8127.so` is old — may need software fallback / `system/keymaster` auth token patch (`Yanny57`). |
| `gatekeeper` | `@1.0` | `hwbinder` (or omitted in 8.1) | Optional `android.hardware.gatekeeper@1.0-service.software` (or rely on Oreo `gatekeeperd` software fallback) | Check stock `.bin` for `gatekeeper.mt8127.so`. |
| `light` | `@2.0` | `passthrough` (32) or `hwbinder` | `android.hardware.light@2.0-impl`, `lights.mt8127` | Built from open-source `liblights/lights.c`. |
| `media.omx` | `@1.0` | `hwbinder` | Provided by Oreo `frameworks/av` (`android.hardware.media.omx@1.0`) | Declare `IOmx` + `IOmxStore` in `manifest.xml`; keep MTK OMX seccomp extensions. |
| `memtrack` | `@1.0` | `passthrough` (32) or `hwbinder` | `android.hardware.memtrack@1.0-impl`, `memtrack.mt8127` | Verify stock `memtrack.mt8127.so` compatibility. |
| `power` | `@1.0` | `hwbinder` | `android.hardware.power@1.0-impl`, `android.hardware.power@1.0-service`, `power.default` | Open-source default stub or custom power HAL. |
| `sensors` | `@1.0` | `passthrough` (32) or `hwbinder` | `android.hardware.sensors@1.0-impl` (+ `-service` if `hwbinder`) | Legacy pre-1.3 MTK sensors HAL; likely needs `Yanny57` patches `0001`/`0008` (CLOCK_MONOTONIC→boottime) & `/dev/input` perms. |
| `usb` | `@1.0` | `hwbinder` (optional) | `android.hardware.usb@1.0-service.basic` (check if present in LOS 15.1) | Or omit if micro-USB gadget only uses `init.mt8127.usb.rc`. |
| `wifi` / `wifi.supplicant` | `@1.0` | `hwbinder` | `android.hardware.wifi@1.0-service`, `wificond`, `hostapd`, `wpa_supplicant` | Confirm `libwifi-hal-mt66xx` + `lib_driver_cmd_mt66xx` compile against Oreo `wpa_supplicant` / `wifi_hal`. |
| `renderscript` | `@1.0` | `passthrough` (32) | Included in base system (`msm8974` declares it) | Optional declaration in `manifest.xml`. |
| `health` | `@1.0` | (not HIDL in 8.1) | `libhealthd.lineage` (auto-pulled by `vendor/lineage/config/common.mk`) | `health@2.1` is Android 11/R only; Oreo 8.1 uses `healthd`! |
| `gnss`, `vibrator`, `cas`, `ir`, `radio` | — | **Omit** | — | Fire 7 2017 is Wi-Fi-only tablet (`ro.radio.noril=1`); verify GPS/vibrator hardware presence in `firmware` report. |

`compatibility_matrix.xml` (`type="device"`): Copy the standard LOS 15.1 minimal matrix (`msm8974-common` — `schedulerservice@1.0`, `sensorservice@1.0`, `hidl.allocator@1.0`, `hidl.manager@1.0`, `hidl.memory@1.0`, `hidl.token@1.0`, `wifi.keystore@1.0`).

### D. `init` / `ueventd` / `fstab` / `seccomp` / `sepolicy` Deltas
1. **`init.mt8127.usb.rc`**: Oreo `init` **skips writes referencing undefined properties**! Explicitly define in `system.prop` (per `Yanny57/device_amazon_ford/vendor.prop`):
   - `ro.usb.vid`, `ro.usb.pid.mtp`, `ro.usb.pid.mtp.adb`, `ro.usb.pid.ptp`, `ro.usb.pid.ptp.adb`, `ro.usb.pid.adb` (cross-check exact Amazon `1949` vs Google `18d1` IDs in stock `.bin`!).
2. **Kernel 3.10 FunctionFS (no AIO)**: Set `sys.usb.ffs.aio_compat=true` and `persist.adb.nonblocking_ffs=0` so `adbd` works reliably!
3. **ColorFade / Mali crash**: Set `ro.display.colorfade=false` (legacy Mali r4p0 crashes `system_server` during GL screen-off animation).
4. **Property overrides / RescueParty**: Consider `persist.sys.disable_rescue=true` during initial bring-up (prevents RescueParty rebooting to recovery on boot loops).
5. **`fstab.mt8127`**:
   - Note typo in `cm14` `fstab.mt8127` line 12: `/dev/block/zram0 nome swap` → fix **`nome` → `none`**!
   - Keep `zramsize=536870912` (512 MiB zram; `cm14` git log commit `1461bbf3` upgraded from 64 MiB to 0.5 GB — though `fstab` still showed `67108864`, fix to `536870912` for 1 GB RAM!).
   - Omit `first_stage_mount` and `/vendor` line on non-Treble LOS 15.1 (those are Q+/Treble only).
6. **`seccomp/mediacodec-seccomp.policy`**: Expand `cm14` list with `Yanny57`'s MTK `libvcodecdrv`/`libbwc` additions: `sysinfo: 1`, `socket: arg0 == 1`, `connect: 1`, `recvfrom: 1`, `writev: 1`, `ppoll: 1`, `shutdown: 1` (and remove `getdents64` if already in base policy).
7. **`sepolicy/`**:
   - Set `BOARD_SEPOLICY_VERS := 27.0` (kernel 3.10.108 already has `POLICYDB_VERSION_XPERMS_IOCTL = 30`, matching `POLICYVERS ?= 30`).
   - Expect `cm-14.1` `sepolicy/*.te` to trigger Oreo 8.1 `neverallow` / attribute errors (e.g., `vendor_file_type` split for vendor services, `hwservice_contexts` for custom HIDL if any, `domain.te` `get_prop(domain, mtk_property_type)` restrictions, `untrusted_app` restrictions, removal of deprecated macros). Start with `androidboot.selinux=permissive` and `SELINUX_IGNORE_NEVERALLOWS := true` (userdebug) while porting rules cleanly.
   - Check `nvram_agent_binder`, `kisd`, `rpmb_svc`, `amzn_drmprov` service domains (`Yanny57/sepolicy/vendor_daemons.te`).
8. **`mt8127-common.mk` permissions**: `cm14` had a typo on line 28 (`android.hardware.compass.xml` destination missing `.sensor.`). Verify actual hardware sensors from `firmware` report instead of blindly copying barometer/gyroscope/stepcounter XMLs!

### E. Kernel Defconfig & Patch Checklist (Linux 3.10.108, `austin_defconfig`)

Audit of `ref/cm14_austin_defconfig.txt`:

| Config / Feature | Current in `cm14` `austin_defconfig` | LOS 15.1 / Oreo 8.1 Requirement | Action |
| --- | --- | --- | --- |
| `CONFIG_ANDROID_BINDER_IPC` / `_32BIT` | `y` / `y` | Required (`32BIT=y` matches 32-bit userspace) | Keep `y` |
| `CONFIG_ANDROID_BINDER_DEVICES` | Missing | **`"binder,hwbinder,vndbinder"`** + scatter-gather (`BC_TRANSACTION_SG`) | Present in `Yanny57` `a0525cff` — add to `austin_defconfig`! |
| `HAVE_ARCH_MMAP_RND_BITS` | Missing in stock 3.10 | Required by Oreo `init` | Backported in `Yanny57` `a0525cff` |
| `CONFIG_NAMESPACES`, `UTS_NS`, `IPC_NS`, `USER_NS`, `NET_NS` | `# not set` | Required by Oreo/minijail/netd + `kuid_t`/`kgid_t` fixes | Enable + keep `Yanny57` `a0525cff` uid fixes |
| `CONFIG_SECCOMP`, `CONFIG_SECCOMP_FILTER` | `y` / `y` | Required | Already enabled |
| `CONFIG_CGROUPS`, `CGROUP_SCHED`, `CGROUP_CPUACCT` | `y` | Required (`CGROUP_FREEZER` optional) | Already enabled |
| `CONFIG_IP_NF_MATCH_RPFILTER` | `# not set` | Needed by Oreo `netd` | Enable (`=y`) |
| `CONFIG_NETFILTER_XT_MATCH_QTAGUID`, `QUOTA2`, `IDLETIMER` | `y` | Required by Oreo `netd` / bandwidth | Already enabled; take `Yanny57` `a0525cff` + `f82b1a3e` |
| `CONFIG_DEVPTS_MULTIPLE_INSTANCES` | `# not set` | Recommended for Oreo `adbd`/namespaces | Enable (`=y`) if supported in 3.10 |
| `CONFIG_SYSVIPC` / `SYSVIPC_SYSCTL` | **`y`** | Android CTS forbids `SYSVIPC` | Test disabling (`# not set`) after checking MTK drivers |
| `CONFIG_FUSE_FS` / `CONFIG_SDCARD_FS` | `y` / absent | Oreo uses FUSE fallback if no `sdcardfs` | Keep `FUSE_FS=y` (no `sdcardfs` required) |
| `CONFIG_EXT4_FS`, `EXT4_FS_SECURITY` | `y` / `y` | Required | Already enabled |
| `CONFIG_SECURITY_SELINUX` + `DEVELOP` + `BOOTPARAM` | `y` | Required (`POLICYDB_VERSION_MAX=30` already in `security.h`) | Already enabled |
| `CONFIG_CRYPTO_AES`, `CONFIG_CRYPTO_GCM`, `AES_ARM` | `y` / not set / not set | FDE/crypto perf | Consider enabling `CRYPTO_GCM` |
| `CONFIG_ZRAM` | `y` | Highly recommended for 1 GB RAM | Keep `y` |
| `CONFIG_SQUASHFS` | `# not set` | Disabled in `40453057` | Keep disabled |
| `CONFIG_INET_DIAG`, `UNIX_DIAG`, `PACKET_DIAG`, `NETLINK_DIAG` | `INET_DIAG=y`, others not set | Useful for `netd`/CTS | Enable `*_DIAG=y` |
| Ambient capabilities (`PR_CAP_AMBIENT`) | Missing in stock 3.10 | Needed by Oreo `init` / `capabilities` | Present in `Yanny57` `2a8f7b4a` |
| `O_TMPFILE` uapi | Missing | Userspace header compatibility | Present in `Yanny57` `dfd3a7fb` |
| `CONFIG_MTK_COMBO_CHIP` | `"CONSYS_8127"` | Matches MT8127 integrated connectivity | Keep |

### F. Shims, Wrappers & Framework Patches Needed for MT8127 Blobs on Oreo 8.1

From `cm14_device_amazon_mt8127-common/libshims` (already 6 shims) and `Yanny57/device_amazon_mt8127-common` (expanded for Oreo→R):
- **Shims (`libshims/`)**:
  - `libshim_libbinder`: `Parcel::writeString16(const uint16_t*)`→`char16_t*`, `readParcelFileDescriptor`, `IInterface::asBinder`.
  - `libshim_libcamera` (+ `shim_omx.cpp`): `GraphicBuffer` ctor (adds `requestorName`), `GraphicBufferMapper::lock` signed/unsigned usage, `SensorManager` singleton stubs.
  - `libshim_liblog`: `lab126_log_write` (Amazon proprietary logging symbol!). Plus `Yanny57` adds `shim_atomic.c`, `shim_thread.cpp`, `shim_unicode.cpp`, `shim_stopwatch.cpp`, `shim_crypto.c` for newer bionic/OpenSSL/ICU symbols — verify exact missing symbols against the **local stock `.bin` blobs** via `readelf`!
  - `libshim_gui`: `SurfaceControl::setLayer(int32_t)`→`uint32_t` (check `DropInputMode` only for Android 11+).
  - `libshim_skia`: `SkBitmap::allocPixels`→`tryAllocPixels` (Oreo 8.1 still uses Skia legacy ABI; check if still needed).
  - `libshim_libwvm`: `MediaBufferGroup::acquire_buffer` (only if Widevine L3 blobs exist locally).
  - `libshim_audio` / `libshim_sensor`: evaluate once stock blobs are linked against LOS 15.1.
- **Wrappers**:
  - `audio.primary.mt8127` wrapper + custom `audio@2.0-service` (`/dev/binder` for `NvRAMAgent` + `SIG_IGN` on `SIGPIPE`). Note: `audio_hw_wrapper.c` struct-offset shifts (`get_microphones`, `audio_port_config.flags`) were introduced in **Android P (9)** — check if Oreo 8.1 actually needs them or only `SIGPIPE` + `/dev/binder`!
  - `egl_wrapper.c` (`EGL_CONTEXT_PRIORITY_LEVEL_IMG`): mainly for Android 10+ SystemUI `ImageWallpaper`; likely optional on Oreo 8.1, keep handy if wallpaper fails with `EGL_BAD_ATTRIBUTE`.
- **Framework/HAL Patches to Evaluate for LOS 15.1** (from `cm14` + `Yanny57`):
  - `frameworks/av`: MTK color format support (`DpBlitStream`/`ACodec` output buffers), MTK Camera HAL1 support (`MtkCameraParameters`, `CameraClient`), microphone fix (`LEGACY_AUDIO_BLOB`).
  - `hardware/interfaces`: `sensors` pre-1.3 & monotonic timestamps (`0001`, `0008`), `graphics` legacy framebuffer gralloc0 & handle import (`0002`, `0005`), `hwc2on1adapter` blended layers (`0007`), `bluetooth` MTK packet transport & feature pages (`0003`, `0004`), `camera.device@1.0` MTK HAL1 (`0006`).
  - `system/bt`: tolerate controllers rejecting last feature page (`0001`).
  - `system/keymaster`: auth token size check (`0001`, if using software keymaster + gatekeeper).

---

## 6. Confirmed Risks & Blockers (Verify Against `firmware` Stock Report!)

1. **Stock Fire OS 5 (`55.6.5.9`) = Android 5.1 (Lollipop) base blobs vs Android 8.1 (Oreo) runtime**:
   - Note that `cm14-mt8127` and `Yanny57` **already proved** Fire 7 MT8127 Lollipop blobs can be shimmed onto Nougat (14.1) and even Android 11 (18.1)! However, **exact `austin` `55.6.5.9` blob versions, `DT_NEEDED`, and `DT_TEXTREL`** (including `libasp.so`, `libcjson.so`, `libcam.paramsmgr.so`, `libcameracustom.so`, audio algorithms) MUST be verified from the local stock `.bin`!
2. **No `/vendor` partition on stock eMMC + tight 1200 MiB `/system`**:
   - Staying non-Treble avoids destructive eMMC repartitioning, but we must confirm LOS 15.1 fits inside 1200 MiB `/system` (minimal tablet WiFi-only build).
3. **Kernel 3.10.108 vs `55.6.5.9` stock kernel drivers**:
   - Verify whether `austin` `55.6.5.9` uses newer LCM/touch/camera/PMIC/charger drivers than `cm14-mt8127`'s `3.10.108` (`40453057`).
4. **GCC 4.8 hard requirement**:
   - Building the MT8127 3.10 kernel with GCC 4.9+ causes an immediate reset early in boot. Build host/container must use `arm-eabi-4.8`.
5. **`amonet` boot image flashing hazard**:
   - Writing raw `boot.img` via `dd`/`fastboot` breaks amonet boot. Always package flashable TWRP zips.
6. **Hardware limits**:
   - 1 GB RAM → apply `go_defaults`/low-RAM tuning carefully (avoid GC thrash).
   - Mali-450 MP4 = OpenGL ES 2.0 only → pin WebView/GPU compat appropriately; disable `ro.display.colorfade`.
   - Video encoding is software-only on `Yanny57` (`ford`).
   - SELinux enforcing is unproven on MT8127 Oreo+ (all community ports run `permissive`).
   - Disk budget: Do NOT clone `Yanny57/kernel_amazon_mt8127-common` (full repo ~679 MB) until coordinator approves `--depth 1` clone.
   - Hardware test note: `austin` bootloader unlock requires physical test-point short under Linux on Fire OS 5.6.x/5.7.x.

---

## 7. Disk Usage Summary (`ref/` & `analysis/`)

- `ref/cm14_device_amazon_austin`: 0.07 MB
- `ref/cm14_device_amazon_ford`: 0.06 MB
- `ref/cm14_device_amazon_mt8127-common`: 0.86 MB
- `ref/yanny57_device_amazon_ford`: 0.08 MB
- `ref/*.txt` (defconfigs + notes): 0.21 MB
- **Total `ref/`**: **1.27 MB** (verified 0 binary/archive files outside `.git/`)
- `analysis/upstream_report.md`: ~0.02 MB
