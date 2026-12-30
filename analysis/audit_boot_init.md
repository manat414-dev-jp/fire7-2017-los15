# Fire 7 2017 (`austin`) LineageOS 15.1 — Boot / Init / Rootdir / Recovery / Kernel Audit

Read-only audit of `/home/fire7/los15/src/` (`device/amazon/{mt8127-common,austin}` and built outputs in `out/target/product/austin/`) cross-checked against Fire OS `55.6.5.9` (`extracted/boot/ramdisk/`, `analysis/stock_report.md`) and `analysis/kernel_build.md`.

---

## Executive Summary

| Severity | Count | Key Highlights |
| --- | ---: | --- |
| **CRITICAL** | 3 | `mt8127-common/system.prop` **completely omitted** from built images (breaks USB/ADB/MTP, ColorFade crash, FFS AIO, Wi-Fi/BT props); invalid `mknod` commands in Oreo 8.1 `init`; raw `boot.img` flash in OTA `updater-script` vs `amonet` microloader |
| **HIGH** | 4 | Missing `/system/bin/guiext-server`; USB gadget double-trigger conflict (`init.usb.rc` vs `init.mt8127.usb.rc`); `init.recovery.mt8127.rc` undefined `${ro.usb.*}` + TWRP absent (LOS recovery built); kernel `CONFIG_XFRM_USER=n` regression vs stock |
| **MEDIUM** | 6 | Mali `BUILD=debug` (`-DDEBUG`) & empty `API_VERSION=` banner in built `vmlinux`; redundant `ext4_resize` after `mount_all` `resize`; `CONFIG_NTFS_FS=n` & `CONFIG_ZRAM_DEBUG=y`; `enableswap.sh` / `swapon_all` overlap & dropped `thermal`; `BOARD_CACHEIMAGE_*` commented out; `TARGET_USE_CUSTOM_LUN_FILE_PATH` & `sdcard1` runtime checks |
| **LOW** | 4 | 16/17 init service binaries + `NEEDED` libs OK; `"xilog project is:ford"` confirmed benign (all `austin` camera/touch/LCM/sensor drivers **are** built in, `policydb v30` matches kernel); `ueventd.mt8127.rc` & `boot.img`/`recovery.img` headers clean; minor fingerprint/metadata/hygiene notes |

---

## CRITICAL Findings

### C1. `device/amazon/mt8127-common/system.prop` is completely omitted from the build
- **Locations**:
  - `build/make/core/Makefile:253-257`
  - `device/amazon/austin/BoardConfig.mk` (does not define `TARGET_SYSTEM_PROP`)
  - `device/amazon/mt8127-common/system.prop:1-70`
  - `out/target/product/austin/system/build.prop`
  - `out/target/product/austin/root/default.prop`
  - `out/target/product/austin/recovery/root/prop.default`
- **Evidence**:
  - `build/make/core/Makefile:253-257`:
    ```makefile
    ifdef TARGET_SYSTEM_PROP
    system_prop_file := $(TARGET_SYSTEM_PROP)
    else
    system_prop_file := $(wildcard $(TARGET_DEVICE_DIR)/system.prop)
    endif
    ```
  - Nothing in `device/amazon/` references `mt8127-common/system.prop` except a comment in `init.mt8127.usb.rc:2`.
  - Audited all 41 keys in `mt8127-common/system.prop` against `out/target/product/austin/system/build.prop`: **40 keys are completely missing**, and **1 differs** (`ro.carrier=unknown` instead of `wifi-only`).
  - Critical missing keys:
    - `ro.usb.vid=18d1`, `ro.usb.pid.{mtp,mtp.adb,ptp,ptp.adb,adb}` — `system/core/init/util.cpp:357-362` + `action.cpp:39-41` fail `expand_props()` with `-EINVAL` (`property '...' doesn't exist while expanding '...'`), so **every `idVendor`/`idProduct` write in `init.mt8127.usb.rc:6,19-20,30-31,40-41,51-52,61-62` and `init.recovery.mt8127.rc:13-14` is skipped!**
    - `ro.display.colorfade=false` — Mali-450 r4p0 crashes `system_server` on GL screen-off ColorFade animation.
    - `sys.usb.ffs.aio_compat=true`, `persist.adb.nonblocking_ffs=0` — Kernel 3.10 FunctionFS lacks AIO; `adbd` I/O breaks without blocking mode.
    - `wifi.interface=wlan0`, `wifi.direct.interface=p2p0`, `wifi.tethering.interface=ap0`, `ro.mediatek.wlan.{wsc,p2p}`, `mediatek.wlan.{ctia,chip}`, `persist.wifi.rssi.thresholds`.
    - `ro.opengles.version=131072`, `ro.btstack=default`, `mtk_in_house_tee_support=true`, `drm.service.enabled=true`, `ro.radio.noril=1`, `persist.radio.noril=1`, `ro.carrier=wifi-only`, `persist.sys.disable_rescue=true`, `ro.recovery.wl.maxstore=524288`, `ro.mediatek.{platform,chip_ver,version.release}`.
    - Also note `root/default.prop:43` has `persist.sys.usb.config=none` and `recovery/root/prop.default:43` has `persist.sys.usb.config=adb` (instead of `mtp,adb` from `mt8127-common/system.prop:56`).
- **Fix**:
  - In `device/amazon/austin/BoardConfig.mk`, add:
    ```makefile
    TARGET_SYSTEM_PROP := \
        device/amazon/mt8127-common/system.prop \
        device/amazon/austin/system.prop
    ```
  - Also place recovery-critical USB/FFS properties (`ro.usb.vid`, `ro.usb.pid.adb`, `sys.usb.ffs.aio_compat=true`, `persist.adb.nonblocking_ffs=0`) in `PRODUCT_DEFAULT_PROPERTY_OVERRIDES` (or hardcode VID/PID in `init.recovery.mt8127.rc`) so they are present in `root/default.prop` and `recovery/root/prop.default` before `/system` is mounted.
  - Rebuild and re-verify `system/build.prop` and `recovery/root/prop.default`.

### C2. Invalid `mknod` commands in `init.mt8127.rc` (not a builtin in Oreo 8.1 `init`)
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:149` (`mknod /dev/wmtWifi c 153 0`)
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:159` (`mknod /dev/ampc0 c 151 0`)
  - `system/core/init/builtins.cpp` (verified `mknod` does not exist in Oreo 8.1 `init` builtins; only used in C code at `devices.cpp:253` and `init.cpp:1031-1033`)
- **Evidence**:
  - Both lines are ignored as invalid keywords by Oreo 8.1 `init`.
  - `/dev/wmtWifi`: `kernel/.../connectivity/conn_soc/common/linux/pub/wmt_chrdev_wifi.c:689-692` calls `class_create(THIS_MODULE, "wmtWifi")` and `device_create(..., "wmtWifi")`, so the kernel + `ueventd.mt8127.rc:9` create and permission `/dev/wmtWifi` dynamically.
  - `/dev/ampc0`: `kernel/.../connectivity/conn_soc/drv_wlan/mt_wifi/wlan/os/linux/gl_bow.c:327-342` only calls `register_chrdev_region()` with no `class_create`/`device_create`, so `/dev/ampc0` will **not** appear automatically (BT 3.0 HS / BOW only).
- **Fix**:
  - Remove lines `149` and `159` from `init.mt8127.rc`.
  - Only if BT 3.0 HS (`/dev/ampc0`) is needed, add `class_create`/`device_create` in `gl_bow.c` (plus a `ueventd.mt8127.rc` rule).

### C3. OTA `updater-script` flashes raw `boot.img` directly (unsafe with `amonet` outside patched TWRP)
- **Locations**:
  - `out/target/product/austin/lineage-15.1-20261230-UNOFFICIAL-austin.zip` -> `META-INF/com/google/android/updater-script:161,168`
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:52-53`
  - `device/amazon/austin/recovery.fstab:5`
- **Evidence**:
  - `updater-script:168`: `package_extract_file("boot.img", "/dev/block/platform/mtk-msdc.0/by-name/boot");`
  - `updater-script:161`: uses Brotli-compressed `system.new.dat.br` (transfer list v4), requiring Oreo-era TWRP 3.2+.
  - As warned in `BoardConfigCommon.mk:52-53`, on `amonet`-unlocked `austin` the microloader occupies `0x0..0x3FF` and shifts `ANDROID!` to `0x400..0x7FF`. Flashing a raw `boot.img` without an `amonet`-aware TWRP that preserves/re-injects the microloader (or flashing this tree's non-TWRP LOS recovery!) **breaks boot**.
- **Fix**:
  - Clearly document that this OTA zip must **only** be flashed via `amonet`-patched TWRP 3.2+ (never `fastboot`, `dd`, or the built LOS `recovery.img`).
  - Do **not** flash `out/target/product/austin/recovery.img` onto an `amonet`-unlocked device without `amonet`'s recovery wrapper/check.

---

## HIGH Findings

### H1. Missing executable `/system/bin/guiext-server`
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:353-356`
  - `device/amazon/mt8127-common/sepolicy/file_contexts:19`
  - `device/amazon/mt8127-common/sepolicy/mt8127_daemons.te:103-108`
  - `device/amazon/mt8127-common/sepolicy/service_contexts:4`, `service.te:4`
- **Evidence**:
  - `/system/bin/guiext-server` is **absent** from `out/target/product/austin/system/bin/` and everywhere else in `out/target/product/austin/`.
  - `system/lib/libgui_ext.so` still contains string references to `GuiExtService`/`guiext-server`.
  - All other 16 service binaries in `init.mt8127.rc` (including statically linked `system/bin/thermal_manager`) and `system/bin/ext4_resize` exist and resolve every `NEEDED` shared library.
- **Fix**:
  - Either extract and install stock `guiext-server` from the user's local stock firmware (if `libgui_ext.so` requires `GuiExtService` at runtime), or remove `service guiext-server` from `init.mt8127.rc:353-356` and clean up its unused `sepolicy` definitions.

### H2. USB gadget double-trigger conflict between `root/init.usb.rc` and `init.mt8127.usb.rc`
- **Locations**:
  - `out/target/product/austin/root/init.rc:8-9` (imports both `/init.usb.rc` and `/init.mt8127.rc`, which imports `/init.mt8127.usb.rc`)
  - `out/target/product/austin/root/init.usb.rc:26-100`
  - `device/amazon/mt8127-common/rootdir/init.mt8127.usb.rc:10-130`
- **Evidence**:
  - `init.usb.rc:26` sets `sys.usb.configfs 0` and triggers on `none`, `adb` (hardcoding `18d1:4EE7`), `accessory`, `accessory,adb`, `audio_source`, `audio_source,adb`, `accessory,audio_source`, `accessory,audio_source,adb` **with** `&& property:sys.usb.configfs=0`.
  - `init.mt8127.usb.rc` defines triggers for the **exact same 8 states** **without** `&& property:sys.usb.configfs=0`. Both fire sequentially, toggling `android0/enable` `0 -> 1 -> 0 -> 1`, overwriting `idVendor`/`idProduct` (and failing on undefined `${ro.usb.*}` per C1), and calling `start adbd` twice.
- **Fix**:
  - Remove the duplicate Google-standard states (`none`, `accessory*`, `audio_source*`) from `init.mt8127.usb.rc` or add `&& property:sys.usb.configfs=0` and ensure consistent VID/PIDs (note stock `adb` is `4ee7` matching `init.usb.rc:41` once C1 is fixed; keep only `mtp`, `mtp,adb`, `ptp`, `ptp,adb`, `charging`, and `adb` if overriding `iSerial`).

### H3. `init.recovery.mt8127.rc` references undefined `${ro.usb.*}`, and TWRP is NOT built
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.recovery.mt8127.rc:10-14`
  - `out/target/product/austin/recovery/root/init.rc:61-67,141-154`
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:144-152`
  - `device/amazon/austin/BoardConfig.mk:43-44`
  - `device/amazon/austin/system.prop:14`
- **Evidence**:
  - `recovery/root/init.rc:62-63` hardcodes `idVendor 18D1`, `idProduct D001`. Then `init.recovery.mt8127.rc:13-14` attempts to write `${ro.usb.vid}` and `${ro.usb.pid.adb}`, both undefined in `recovery/root/prop.default` -> skipped with `-EINVAL`.
  - `bootable/recovery-twrp/` does **not** exist in this tree, so `BoardConfigCommon.mk:144-146` does not set `RECOVERY_VARIANT := twrp`. The built `recovery.img` (`9,777,152` B) is **LineageOS stock recovery** (`recovery/root/res/` has only `['images', 'keys']`, no `twres`), ignoring `TW_THEME`, `TW_EXCLUDE_MTP`, `TW_BRIGHTNESS_PATH`.
  - `recovery/root/init.rc:141,154` checks `lineage.service.adb.root`, while `austin/system.prop:14` sets legacy `service.adb.root=1`.
- **Fix**:
  - Either hardcode `18d1` / `4ee7` (or `d001`) in `init.recovery.mt8127.rc` or drop the redundant `on boot` block and let `recovery/root/init.rc` configure recovery ADB.
  - Note clearly in docs that `recovery.img` is LOS recovery (not TWRP); keep `init.recovery.mt8127.rc:6` (`force_ro`) commented out for preloader safety.

### H4. Kernel `CONFIG_XFRM_USER=n` (regression vs stock)
- **Locations**:
  - `out/target/product/austin/obj/KERNEL_OBJ/.config` (`# CONFIG_XFRM_USER is not set`)
  - `analysis/stock_report.md:117` (stock `55.6.5.9` had `xfrm_user` built in)
- **Evidence**:
  - `CONFIG_INET_ESP=y`, `CONFIG_INET_AH=y`, `CONFIG_INET6_ESP=y` are enabled, but `CONFIG_XFRM_USER=n` disables netlink XFRM socket control required by Oreo 8.1 `netd` / IPsec VPN.
  - *(Note on `CONFIG_USB_FUNCTIONFS=n`)*: `.config` shows `CONFIG_USB_FUNCTIONFS=n` and `drivers/usb/gadget/f_fs.o` does not exist, **but** `drivers/usb/gadget/android.c:42` directly `#include "f_fs.c"`, and `ffs_fs_type` + `f_ffs/aliases` are compiled into `vmlinux`. FunctionFS is therefore **present** (still requires C1's `sys.usb.ffs.aio_compat=true`).
- **Fix**:
  - Enable `CONFIG_XFRM_USER=y` in `lineage_austin_defconfig`.

---

## MEDIUM Findings

### M1. Mali kernel driver built with `BUILD=debug` (`-DDEBUG`) and empty `API_VERSION=` string in built `vmlinux`
- **Locations**:
  - `out/target/product/austin/obj/KERNEL_OBJ/vmlinux`
  - `out/target/product/austin/obj/KERNEL_OBJ/drivers/misc/mediatek/gpu/mt8127/mali/mali/.__malidrv_build_info.o.cmd`
  - `kernel/amazon/mt8127-common/drivers/misc/mediatek/gpu/mt8127/mali/mali/Makefile:145-147`
  - `kernel/amazon/mt8127-common/drivers/misc/mediatek/gpu/mt8127/mali/mali/Kbuild:205,211-214`
  - `kernel/amazon/mt8127-common/drivers/misc/mediatek/gpu/mt8127/mali/mali/include/linux/mali/mali_utgard_uk_types.h` (`#define _MALI_API_VERSION 401`)
- **Evidence**:
  - Built `vmlinux` contains:
    `malidrv: API_VERSION= REPO_URL= REVISION= CHANGED_REVISION= CHANGE_DATE= BUILD_DATE=Wed Dec 30 16:06:37 JST 2026 BUILD=debug TARGET_PLATFORM= MALI_PLATFORM= KDIR= OS_MEMORY_KERNEL_BUFFER_SIZE_IN_MB=16 USING_UMP= USING_PROFILING=y USING_INTERNAL_PROFILING=y USING_GPU_UTILIZATION=1 USING_POWER_PERFORMANCE_POLICY= MALI_UPPER_HALF_SCHEDULING=1`
  - Differs from the earlier standalone build (`analysis/kernel_build.md:52`, which printed `API_VERSION=401`): under the out-of-tree `O=obj/KERNEL_OBJ` LOS build, `Kbuild:205`'s `grep` against `$(FILES_PREFIX)include/...` expanded empty. The actual header still defines `_MALI_API_VERSION 401`, so the ABI **matches** stock `libMali.so` `r4p0-00rel0`.
  - `.__malidrv_build_info.o.cmd` confirms `-DDEBUG` appears *after* `-UDEBUG` (overriding it), plus `-DCONFIG_MALI400_PROFILING`, `-DMALI_STATE_TRACKING=1`, and `-DSVN_REV_STRING=\"\"`.
- **Fix**:
  - Set `BUILD=release` (or remove the default `CONFIG_MALI400_DEBUG=y` in `mali/Makefile:145-147`) to avoid debug overhead/logging on 1 GB RAM hardware, and optionally fix `Kbuild:205` to reference `$(srctree)`.

### M2. Redundant `exec /system/bin/ext4_resize` after `mount_all` with `resize` flag
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:122-123`
  - `device/amazon/mt8127-common/rootdir/fstab.mt8127:7`
  - `system/core/fs_mgr/fs_mgr.cpp:468-472`
- **Evidence**:
  - `fstab.mt8127:7` includes `resize`, so `fs_mgr` already runs `resize2fs` and `e2fsck` **before** mounting `/data`.
  - `init.mt8127.rc:123` then runs `exec /system/bin/ext4_resize` (valid in Oreo `MakeExecOneshotService()` as `uid=0, gid=0`, no `SECLABEL`/`--`) on the already-mounted `/dev/block/platform/mtk-msdc.0/by-name/userdata`. `strings ext4_resize` shows it can invoke `/system/bin/e2fsck -pDf`, which is unsafe if ever triggered on a mounted FS.
- **Fix**:
  - Remove `exec /system/bin/ext4_resize` and rely solely on `fs_mgr`'s `resize` flag.

### M3. `CONFIG_NTFS_FS=n` (regression vs stock) and `CONFIG_ZRAM_DEBUG=y`
- **Location**: `out/target/product/austin/obj/KERNEL_OBJ/.config`
- **Evidence**:
  - Stock `55.6.5.9` had kernel `ntfs` built in (plus proprietary `ufsd.ko`). `recovery/root/sbin/mount.ntfs` and `system/bin/fsck.ntfs` provide userspace NTFS in recovery, but Android `vold` will not get kernel NTFS support.
  - `CONFIG_ZRAM_DEBUG=y` is enabled on a 1 GB low-RAM target.
- **Fix**:
  - Optionally enable `CONFIG_NTFS_FS=y` if NTFS microSD/OTG read-only support is needed, and disable `CONFIG_ZRAM_DEBUG` for release builds.

### M4. `enableswap.sh` / `swapon_all` redundancy and dropped `thermal` service
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:126-129,275-278,332-345`
  - `device/amazon/mt8127-common/rootdir/enableswap.sh:1-7`
  - `device/amazon/mt8127-common/rootdir/fstab.mt8127:13`
  - `system/core/fs_mgr/fs_mgr.cpp:1240-1256`
- **Evidence**:
  - `fstab.mt8127:13` fixes stock's `nome` typo -> `none` and configures 512 MiB zram (`zramsize=536870912,max_comp_streams=-1`). Verified `fs_mgr.cpp:1240` skips `max_comp_streams` when `< 0`, and `536870912` fits cleanly in `%u`.
  - `service enableswap` (`class core`, missing explicit `user root` / `group root`, though defaults to root) re-checks `/proc/swaps` before running `mkswap`/`swapon`. Safe but redundant with `swapon_all`.
  - Stock `init.mt8127.rc:522` started `service thermal /system/bin/thermal` in addition to `thermald` and `thermal_manager`; `system/bin/thermal` is absent from LOS output (`thermal_manager`, `thermald`, `thermalserviced` are present). Verify `thermald` alone throttles CPU/BQ24296 properly on hardware.
  - Stock `service aal` had `group system graphics radio`; LOS drops `radio` (appropriate for Wi-Fi-only tablet).
- **Fix**:
  - Keep `swapon_all` as primary and optionally remove `enableswap.sh` (+ `sepolicy`) or add explicit `user root` / `group root`.

### M5. `BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE` commented out while `/cache` remains in fstabs
- **Locations**:
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:123`
  - `device/amazon/mt8127-common/rootdir/fstab.mt8127:8`
  - `device/amazon/austin/recovery.fstab:12`
  - `out/target/product/austin/root/default.prop:36` (`ro.device.cache_dir=/data/cache`)
- **Evidence**:
  - Intentional because physical GPT `/cache` size isn't dumped locally (`ota-required-cache=0` in `META-INF/com/android/metadata`). No `cache.img` is generated, while existing stock `/cache` partition is still mounted on boot/recovery.
- **Fix**:
  - Dump physical GPT layout from a real unlocked `austin` before enabling `BOARD_CACHEIMAGE_*`.

### M6. Runtime sysfs path checks (`TARGET_USE_CUSTOM_LUN_FILE_PATH`, `sdcard1` glob, `/sys/mtuart/conse`, `Custom_Charging_Mode`)
- **Locations**:
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:127`
  - `device/amazon/mt8127-common/rootdir/fstab.mt8127:10-11`
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:259,262,265,268`
  - `device/amazon/mt8127-common/rootdir/init.mt8127.usb.rc:138,141`
- **Evidence**:
  - `usb20.c:910` allocates `"musb-hdrc"` with `PLATFORM_DEVID_AUTO` (`musb-hdrc.0.auto`) and `usb20.c:507` exports `DEVICE_ATTR(cmode, 0664, ...)`. Confirm on live hardware whether the LUN path is under `/sys/devices/platform/mt_usb/musb-hdrc.0.auto/gadget/lun%d/file`.
  - `fstab.mt8127:10` uses `/devices/platform/mtk-msdc.1/mmc_host*` with `voldmanaged=sdcard1:auto,encryptable=userdata`. Verified `system/vold/main.cpp:258` handles `encryptable=userdata` (`Disk::Flags::kAdoptable`) and `CONFIG_DM_CRYPT=y` is enabled; verify `mmc_host*` glob matches live uevent devpath (stock omitted `*`).
  - `austin/recovery.fstab:14` exposes `/dev/block/mmcblk0boot0` as `/boot0`; safe while `init.recovery.mt8127.rc:6` keeps `force_ro 0` commented out.
- **Fix**: Verify all four sysfs/uevent paths on first live hardware boot.

---

## LOW Findings & Verified-OK Checks

### L1. Init service binary & shared library cross-check (16/17 OK)
- Verified all executables referenced in `init.mt8127.rc` (plus `ext4_resize` and `enableswap.sh`'s `/system/bin/{mkswap,swapon}` -> `toybox`) against `out/target/product/austin/system/{bin,xbin,vendor/bin}` and `readelf -d`:
  - **OK**: `ext4_resize` (7), `wmt_loader` (4), `6620_launcher` (4), `nvram_daemon` (10), `nvram_agent_binder` (7), `kisd` (7), `rpmb_svc` (5), `amzn_drmprov_check` (5), `idme` (3), `gsensor_cali` (3), `thermal_manager` (static ELF), `thermald` (6), `aal` (11), `pq` (5), `kpoc_charger` (13), `battery_lifetime_data` (4).
  - **Missing**: `guiext-server` (tracked as **H1**).
- All 4 MT6627 firmware files exist in `system/etc/firmware/`: `ROMv2_patch_1_0_hdr.bin`, `ROMv2_patch_1_1_hdr.bin`, `WIFI_RAM_CODE_8127`, `WMT_SOC.cfg`.
- `system/vendor/bin/hostapd` and `system/vendor/bin/hw/wpa_supplicant` match `system/vendor/etc/init/{hostapd.android.rc,android.hardware.wifi@1.0-service.rc}`.
- `system/vendor/bin/hw/android.hardware.wifi@1.0-service` and `system/bin/wificond` exist and match their `.rc` files.

### L2. Kernel `"xilog project is:ford"` verified benign — all `austin` drivers compiled into `zImage`
- `obj/KERNEL_OBJ/.config` sets `CONFIG_ARCH_MTK_PROJECT="ford"` **and** `CONFIG_AUSTIN_PROJECT=y` (intentional: `arch/arm/mach-mt8127/ford/` houses both `ford` and `austin`).
- **Camera sensors**: `drivers/misc/mediatek/imgsensor/src/mt8127/Makefile:7-13,32` compiles `sp2509mipiraw_Sensor.o`, `gc2355mipiraw_huaquan_Sensor.o`, `sp0a19raw_Sensor.o`, `gc0312mipi_Sensor.o` (`kd_sensorlist.h:316` maps `GC0312_MIPI_RAW` -> `SENSOR_DRVNAME_GC0312_RAW`, matching stock). Lines `45-47` also compile extra `gc2355mipiraw_Sensor.o` and `gc2356mipiraw_Sensor.o` (harmless unused `ford` entries).
- **Touchscreen**: Built via `arch/arm/mach-mt8127/ford/touchpanel/Makefile:12-15` under `CONFIG_AUSTIN_PROJECT=y` (`goodix_tool.o`, `gt9xx_driver.o`, `gt9xx_update.o`). All 3 stock strings confirmed in `vmlinux`: `goodix_967_biel`, `goodix_967_cec`, `goodix_967_oflim`. (`drivers/input/touchscreen/mediatek/` is not used for `austin`.)
- **LCMs (6/6)**: All 6 `.o` files built and exact `.name` strings match stock LK: `nt51021_inx_dsi_vdo_kd`, `nt51021_inx_dsi_vdo_inx_3rd`, `nt51021_inx_dsi_vdo_txd_4th`, `ota7290b_auo_dsi_vdo_kd`, `ota7290b_auo_dsi_vdo_tpv`, `ota7290b_hsd_dsi_vdo_kd`.
- **Other hardware**: `kxtj2_1009`, `bma253` (includes `bma222`/`bma250`), `mc3410` (`.o` = 157,652 B, static symbols), `bq24296`, `tmp103` all compiled in.
- **Oreo 8.1 kernel config**:
  - `CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"` (`CONFIG_ANDROID_BINDER_IPC=y`, `_32BIT=y`) — OK.
  - `CONFIG_ZRAM=y`, `CONFIG_LZO_COMPRESS=y`, `CONFIG_SWAP=y`, `CONFIG_KSM=y`, `CONFIG_DM_CRYPT=y`, `CONFIG_FUSE_FS=y`, `CONFIG_EXT4_FS=y`, `CONFIG_EXT4_FS_SECURITY=y`, `CONFIG_SECCOMP_FILTER=y`, `CONFIG_CPUSETS=y`, `CONFIG_CGROUP_CPUACCT=y`, `CONFIG_CGROUP_SCHED=y` — OK.
  - `CONFIG_SECURITY_SELINUX=y`, `CONFIG_SECURITY_SELINUX_DEVELOP=y`, `CONFIG_SECURITY_SELINUX_BOOTPARAM=y`, `POLICYDB_VERSION_MAX = 30` — matches built `root/sepolicy` & `recovery/root/sepolicy` (`policydb_version=30`) — OK.
  - `UTS_RELEASE="3.10.108+"` (stock `3.10.54+`; no external `.ko` modules bundled) — OK.
  - Firmware paths in `vmlinux`: `/system/etc/firmware/` (1), `/vendor/odm/firmware/` (0), `/odm/firmware/` (0) — OK.

### L3. `boot.img`, `recovery.img`, `ueventd.mt8127.rc`, and partition sizes
- `boot.img` (`5,056,512` B = 4.82 MiB) and `recovery.img` (`9,777,152` B = 9.32 MiB) fit well inside `16,777,216` B (16 MiB) partitions.
- Both use standard `ANDROID!` v0 headers (no 512 B MTK headers) with exact stock offsets: `kernel_addr=0x80008000`, `ramdisk_addr=0x84000000`, `second_addr=0x80f00000`, `tags_addr=0x80000100`, `page_size=2048`.
- `cmdline`: `androidboot.hardware=mt8127 androidboot.selinux=permissive buildvariant=userdebug` (checked `system/core/init/init.cpp`: `selinux_is_enforcing()` respects `androidboot.selinux=permissive` on `userdebug`).
- `out/target/product/austin/system/` = `592M` vs `1,258,291,200` B (1200 MiB) partition — ample headroom.
- `ueventd.mt8127.rc`: passed strict Oreo 8.1 syntax validation (zero malformed columns, zero duplicates).

### L4. Minor metadata & hygiene notes
- `austin/lineage.mk:40-43` spoofs `ro.build.fingerprint` and `ro.build.description` to stock `5.1.1/LVY48F/55.6.5.9`, propagating into `META-INF/com/android/metadata` (`post-build=...`) and `updater-script:2`. Intentional, just note for OTA metadata clarity.
- `init.mt8127.rc:132-134` (`/data/nvram` `2771 root system`, subdirs `0770 root system`) matches stock `init.mt8127.rc:231`; confirm runtime access for `audioserver`, `wifi`, `bluetooth`, and `nvram_agent_binder` on Oreo 8.1.
- `init.mt8127.rc:275-278` (`enableswap`) omits explicit `user root` / `group root`; `thermal_manager` (`332-335`) omits `group root` (both default to `root` and match stock).
