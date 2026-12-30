# Fire 7 2017 (`austin`) LineageOS 15.1 — SELinux, Permissions & Packaging Audit

- **Scope**: Read-only audit of `device/amazon/{mt8127-common,austin}/`, `out/target/product/austin/`, `vendor/amazon/`, and stock Fire OS `55.6.5.9` (`extracted/`, `analysis/stock_blobs.txt`).
- **Date**: 2026-12-30
- **Result summary**:
  - **SELinux `neverallow` test (`secilc -m -M true -G -c 30`)**: **PASS (exit code 0, 0 violations)** with all 1,599 `plat` + 616 `nonplat` `neverallow` rules enforced.
  - **Key defects found**: 0 CRITICAL build/neverallow blockers, **5 HIGH**, **8 MEDIUM**, **5 LOW**.

---

## Checklist Matrix

| # | Audit Area | Status | Notes |
|---|---|---|---|
| 1 | `secilc` / `sepolicy-analyze` with `neverallow`s enabled | **PASS** | `secilc -m -M true -G -c 30` exited `0` with 1,599 plat + 616 nonplat `neverallow` rules active. `SELINUX_IGNORE_NEVERALLOWS := true` in `BoardConfigCommon.mk:166` is dead/unreferenced in LOS 15.1. |
| 2 | `file_contexts` vs executables, `init*.rc` services, `/dev`, `/data`, `/sys`, `/proc`, `by-name`, `/vendor` symlink | **ISSUES** | `guiext-server` missing binary (dead service); `enableswap` fails `shell_exec` entrypoint under enforcing; 4 AMZN/MTK binaries fall back to `system_file`; many `init`/`ueventd` nodes unlabeled; `PRO_INFO`/`LOGO` casing needs live check. |
| 3 | `property_contexts`, `service_contexts`, `hwservice_contexts`, `genfs_contexts` | **PASS / ISSUES** | All 17 `manifest.xml` HIDL interfaces match `plat_hwservice_contexts`. 5 legacy Binder services mapped in `nonplat_service_contexts`. 4 `genfscon proc` rules present. 41 device/init props fall back to `default_prop`. |
| 4 | `system/etc/permissions/` vs real `austin` hardware | **ISSUES** | Missing `android.hardware.camera.front.xml` (present in stock); false `android.hardware.sensor.compass` inherited from AOSP `tablet_core_hardware.xml` (`austin` has no magnetometer). |
| 5 | `system` space, bloat/dups, required LOS 15.1 files, `proprietary-files.txt` vs `vendor/amazon/` vs `stock_blobs.txt` | **PASS / ISSUES** | `system/` = **586.77 MiB** files (**646.27 MiB** ext4 image, 53.8% of 1200 MiB). `proprietary-files.txt` = 100% clean (0 missing blobs, 0 missing `NEEDED` libs, 0 extra files). Missing `android.hardware.usb@1.0-service` (wrong `.basic` name commented out). Wi-Fi-only build ships telephony APKs/RIL libs (~13.6 MiB). |

---

## Detailed Findings (Ranked by Severity)

### HIGH

#### H1. `enableswap` domain transition breaks under SELinux enforcing (`shell_exec` entrypoint + missing `sysfs` perms)
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:275-278`
  - `device/amazon/mt8127-common/sepolicy/file_contexts:21`
  - `device/amazon/mt8127-common/sepolicy/mt8127_daemons.te:115-122`
- **Evidence**:
  - `init.mt8127.rc:275-278` defines:
    ```rc
    service enableswap /system/bin/sh /enableswap.sh
        class core
        oneshot
        seclabel u:r:enableswap:s0
    ```
  - `nonplat_policy.conf` (compiled from `init_daemon_domain(enableswap)`) grants:
    ```text
    allow init enableswap:process transition;
    allow enableswap enableswap_exec:file { entrypoint open read execute getattr map };
    allow enableswap shell_exec:file { { getattr open read ioctl lock map } { getattr execute execute_no_trans map } };
    ```
  - Because `init` executes `/system/bin/sh` (`u:object_r:shell_exec:s0`) rather than `/enableswap.sh` (`u:object_r:enableswap_exec:s0`), SELinux enforcing checks `entrypoint` on `shell_exec`, which is **missing**.
  - Additionally, `enableswap` has **no** `sysfs` write permission for `/sys/block/zram0/*` (needed if `enableswap.sh` configures zram before `swapon`).
- **Fix**:
  1. Either invoke `/enableswap.sh` directly (`service enableswap /enableswap.sh` with a proper `#!/system/bin/sh` shebang) so `type_transition init enableswap_exec:process enableswap` matches `enableswap_exec:file entrypoint`, **or** add `allow enableswap shell_exec:file entrypoint;` (and remove redundant `seclabel` if using auto-transition). Note: verify any added `entrypoint` against `secilc -m` (AOSP only restricts `blkid`/`blkid_untrusted` on `shell_exec`).
  2. Add targeted `sysfs` write permissions for zram0 (`sysfs_zram` or specific labeled `/sys/block/zram0` nodes) and verify `enableswap.sh` via `avc: denied` logs.

---

#### H2. Dead service `guiext-server` references a nonexistent binary
- **Locations**:
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:353-356`
  - `device/amazon/mt8127-common/sepolicy/file_contexts:19`
  - `device/amazon/mt8127-common/sepolicy/mt8127_daemons.te:103-108`
  - `device/amazon/mt8127-common/sepolicy/service_contexts:4`
  - `device/amazon/mt8127-common/sepolicy/service.te:4`
- **Evidence**:
  - `out/target/product/austin/system/bin/guiext-server` **does not exist**.
  - `guiext-server` does **not** exist in stock `55.6.5.9` (`analysis/stock_blobs.txt` has `lib/libgui_ext.so`, but **no** `bin/guiext-server`; stock `extracted/boot/ramdisk/init.mt8127.rc:632` had a leftover dead service definition and `extracted/boot/ramdisk/file_contexts:679` had a dead label).
  - At boot, `init` will repeatedly fail trying to exec `/system/bin/guiext-server` (and restart it on every failure because it is NOT `oneshot`).
- **Fix**: Remove `service guiext-server` from `init.mt8127.rc:353-356` (and remove the unused `guiext_server` domain/exec/service definitions in `sepolicy/`), or mark `disabled` if keeping only for reference.

---

#### H3. Missing `android.hardware.camera.front.xml` feature permission
- **Locations**:
  - `device/amazon/mt8127-common/mt8127.mk:37`
  - Built output: `out/target/product/austin/system/etc/permissions/android.hardware.camera.xml`
  - Stock reference: `extracted/system_configs/etc/permissions/android.hardware.camera.xml`
- **Evidence**:
  - Stock `55.6.5.9` `extracted/system_configs/etc/permissions/android.hardware.camera.xml` declares all three features:
    ```xml
    <feature name="android.hardware.camera" />
    <feature name="android.hardware.camera.front" />
    <feature name="android.hardware.camera.any" />
    ```
  - LOS 15.1 copies `frameworks/native/data/etc/android.hardware.camera.xml`, which only contains `android.hardware.camera.any` and `android.hardware.camera`. `android.hardware.camera.front.xml` is **not** installed in `out/target/product/austin/system/etc/permissions/`.
  - Apps checking `FEATURE_CAMERA_FRONT` (Play Store filtering, video-call apps, camera apps) will falsely treat `austin` as having no front camera.
- **Fix**: Add `frameworks/native/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml` to `PRODUCT_COPY_FILES` in `device/amazon/mt8127-common/mt8127.mk` (lines 33-45).

---

#### H4. Nonexistent `android.hardware.sensor.compass` feature declared via AOSP `tablet_core_hardware.xml`
- **Locations**:
  - `device/amazon/mt8127-common/mt8127.mk:34`
  - `frameworks/native/data/etc/tablet_core_hardware.xml:32`
  - Built output: `out/target/product/austin/system/etc/permissions/tablet_core_hardware.xml`
- **Evidence**:
  - `mt8127.mk:31` explicitly intends to omit compass (`# Omitted vs cm14: flash-autofocus, barometer, compass (had typo), light (empty in stock), gyroscope, proximity, stepcounter, stepdetector.`).
  - However, AOSP's `frameworks/native/data/etc/tablet_core_hardware.xml:32` declares `<feature name="android.hardware.sensor.compass" />`.
  - Stock `extracted/system_configs/etc/permissions/tablet_core_hardware.xml` omits `compass` (and only declares `accelerometer`, `bluetooth`, `touchscreen*`, `microphone`, `screen.{portrait,landscape}`, `location`, `device_admin`).
  - Note: Other hardware features absent on `austin` (telephony, GPS, NFC, gyroscope, barometer, flash, autofocus, fingerprint, light sensor, proximity, stepcounter/stepdetector) are **correctly omitted** from `out/target/product/austin/system/etc/permissions/`.
- **Fix**: Copy a device-local stripped `tablet_core_hardware.xml` (removing `<feature name="android.hardware.sensor.compass" />`) into `system/etc/permissions/tablet_core_hardware.xml` instead of AOSP's verbatim file.

---

#### H5. USB HAL service omitted due to wrong package name (`android.hardware.usb@1.0-service.basic`)
- **Locations**:
  - `device/amazon/mt8127-common/mt8127.mk:159-162`
  - LOS 15.1 source: `hardware/interfaces/usb/1.0/default/Android.mk:6`
- **Evidence**:
  - `mt8127.mk:161-162` comments out `# android.hardware.usb@1.0-service.basic`.
  - That target does not exist in this LOS 15.1 tree; the actual module is `android.hardware.usb@1.0-service` (`hardware/interfaces/usb/1.0/default/Android.mk:6`), which installs `/vendor/bin/hw/android.hardware.usb@1.0-service` + `.rc`.
  - Currently neither `system/vendor/bin/hw/android.hardware.usb@1.0-service` nor `.basic` is built/installed.
- **Fix**: Check whether `austin` needs `IUsb` (micro-USB non-Type-C gadget switching already works via `init.mt8127.usb.rc`). If Oreo's `UsbDeviceManager` logs missing `android.hardware.usb@1.0::IUsb`, add `android.hardware.usb@1.0-service` to `PRODUCT_PACKAGES`, add its entry to `manifest.xml`, and verify SELinux context (`hal_usb_default_exec` is already present in `nonplat_file_contexts:11`). Otherwise update the comment in `mt8127.mk:159-162` to reflect the real module name.

---

### MEDIUM

#### M1. `SELINUX_IGNORE_NEVERALLOWS := true` is dead/unreferenced, and policy ALREADY passes all `neverallow` checks
- **Locations**:
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:166`
  - `system/sepolicy/Android.mk:435,457`
- **Evidence**:
  - `grep -rn SELINUX_IGNORE_NEVERALLOWS` across `build/`, `vendor/`, `device/`, and `system/sepolicy/` returns **only** `BoardConfigCommon.mk:166`. It is not honored anywhere in this LOS 15.1 build system.
  - Note on `secilc` invocation: running `secilc -M true -G -c 30` without `-m` fails with `Re-declaration of typeattribute adbd_27_0` (expected). Running the exact command used by `system/sepolicy/Android.mk:457`:
    ```bash
    secilc -m -M true -G -c 30 \
      out/target/product/austin/obj/ETC/plat_sepolicy.cil_intermediates/plat_sepolicy.cil \
      out/target/product/austin/obj/ETC/27.0.cil_intermediates/27.0.cil \
      out/target/product/austin/obj/ETC/nonplat_sepolicy.cil_intermediates/nonplat_sepolicy.cil \
      -o /tmp/audit_tpol -f /dev/null
    ```
    **exits with code 0** — even though `plat_sepolicy.cil` has **1,599** `neverallow` rules and `nonplat_sepolicy.cil` has **616** `neverallow` rules.
  - (`system/sepolicy/Android.mk:435` only passes `-N` during the intermediate `nonplat_sepolicy.cil` self-check; the final `sepolicy` link at line 457 does **not** pass `-N`.)
  - **Root cause of passing**: `mt8127-common/sepolicy/domain.te` already removed cm14's broad `get_prop(domain, mtk_property_type)` rule, and `mt8127_daemons.te` is currently minimal.
- **Fix**: Remove `SELINUX_IGNORE_NEVERALLOWS := true` from `BoardConfigCommon.mk:166` (and note the comment at line 165 is inaccurate). Keep running `secilc -m` checks as daemon `allow` rules are expanded from runtime `avc: denied` logs.

---

#### M2. Incomplete daemon `allow` rules & missing `file_contexts` for 4 stock MTK/AMZN binaries
- **Locations**:
  - `device/amazon/mt8127-common/sepolicy/mt8127_daemons.te:5-122`
  - `device/amazon/mt8127-common/sepolicy/file_contexts:5-21`
- **Evidence**:
  - **Missing `allow` rules** (will break under enforcing SELinux):
    - `thermald` (`mt8127_daemons.te:82-86`): links `libbinder.so` per `stock_blobs.txt`, yet has **no** `binder_use(thermald)`.
    - `battery_lifetime_data` (`mt8127_daemons.te:66-68`): **zero** `allow` rules beyond `init_daemon_domain`.
    - `kpoc_charger` (`mt8127_daemons.te:110-113`): links `libgui.so`, `libshowlogo.so`, `libsuspend.so`, `libhardware_legacy.so`, yet only allows `graphics_device:chr_file rw_file_perms` (no `sysfs`, `input_device`, `wake_lock`, etc.).
    - `nvram_daemon` (`mt8127_daemons.te:20-25`): links `libnvram_sec.so`, `libmtk_drvb.so`, `libcustom_nvram.so`, yet only grants `nvdata_file` + `nvram_prop` (verify `mmc_device` / `proinfo_device` / `nvram` access at runtime).
    - `wmt_loader` / `conn_launcher` (`mt8127_daemons.te:5-18`): minimal stubs; verify `/dev/btif`, `firmware_file`, `net_admin` / socket needs from boot `avc` logs.
    - `idme` (`mt8127_daemons.te:55-58`): only `mmc_device:blk_file r_file_perms`; verify write/output path for `idme copy sensorcal` (`init.mt8127.rc:320`).
  - **Unlabeled stock binaries** in `out/target/product/austin/system/bin/` (all fall back to `u:object_r:system_file:s0` via `plat_file_contexts:26`):
    - `/system/bin/amzn_dha_hmac`
    - `/system/bin/amzn_dha_tool`
    - `/system/bin/amzn_drmprov_tool`
    - `/system/bin/ext4_resize`
- **Fix**: Keep `androidboot.selinux=permissive` during initial bring-up, collect `dmesg | grep avc` and `logcat -b events`, add missing `binder_use(thermald)` and per-daemon rules, and add labels for the 4 unlabeled binaries if invoked by daemons or `init`.

---

#### M3. Wi-Fi-only tablet ships telephony APKs, RIL libraries & telephony codecs (~13.6 MiB)
- **Locations**:
  - `device/amazon/austin/lineage.mk:18` (`$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base.mk)`)
  - `build/target/product/core.mk:57-68`, `build/target/product/core_base.mk:23`
  - `device/amazon/mt8127-common/mt8127.mk:59` (`media_codecs_google_telephony.xml`)
- **Evidence** (installed in `out/target/product/austin/system/`):
  - `priv-app/TeleService/TeleService.apk`: **8.35 MiB**
  - `priv-app/Telecom/Telecom.apk`: **4.45 MiB**
  - `priv-app/TelephonyProvider`: **0.33 MiB**
  - `priv-app/MmsService`: **0.19 MiB**
  - `vendor/lib/{libril.so,libreference-ril.so,librilutils.so}`: **~316 KiB**
  - `etc/media_codecs_google_telephony.xml`
- **Fix**: Inheriting `full_base.mk` is standard on LOS 15.1 Wi-Fi tablets (so `TeleService`/`Telecom` don't break Settings dependencies unless carefully overridden). If you want to reclaim space or avoid background telephony crashes/logspam on a Wi-Fi-only device, double-check `ro.radio.noril=yes` (`system.prop:39`) and remove `media_codecs_google_telephony.xml` (`mt8127.mk:59`); only remove `TeleService`/`MmsService` after confirming Settings doesn't crash on Wi-Fi-only builds.

---

#### M4. Unlabeled `/dev/*`, `/data/*`, `/sys/*`, and `/proc/*` paths referenced by `init.mt8127.rc` / `ueventd.mt8127.rc`
- **Locations**:
  - `device/amazon/mt8127-common/sepolicy/file_contexts`
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc`
  - `device/amazon/mt8127-common/rootdir/ueventd.mt8127.rc`
- **Evidence** (paths falling back to generic `device`, `system_data_file`, `sysfs`, or `UNMATCHED`):
  - **`/dev/*`** (`u:object_r:device:s0`): `/dev/sec`, `/dev/seccfg`, `/dev/sec_ro`, `/dev/preloader`, `/dev/recovery`, `/dev/misc-sd`, `/dev/RT_Monitor`, `/dev/stpant`, `/dev/kick_powerkey`, `/dev/touch`, `/dev/ttyGS2`, `/dev/ttyMT2`, `/dev/ampc0`, `/dev/ebc`, `/dev/hid-keyboard`, `/dev/mtk-kpd`, `/dev/mtk_sched`, `/dev/mtk_ovl`, `/dev/mtk_almk`, `/dev/uibc`, `/dev/.coldboot_done`.
  - **`/data/*`** (`u:object_r:system_data_file:s0`): `/data/misc/sensors`, `/data/misc/wpa_supplicant`, `/data/system/wpa_supplicant`, `/data/misc/wide-dhcpv6`, `/data/misc/ppp`. (Note: `/data/misc/wifi/hostapd` is already labeled `hostapd_socket` by `nonplat_file_contexts:51`.)
  - **`/sys/*`** (default `sysfs`): `/sys/devices/platform/leds-mt65xx/leds/{red,green,blue}`, `/sys/class/leds/lcd-backlight/brightness`, `/sys/class/misc/m_acc_misc/*`, `/sys/class/misc/m_batch_misc/*`, `/sys/devices/platform/gsensor/driver/*`, `/sys/devices/virtual/thermal/{thermal_zone,cooling_device}*`, `/sys/devices/platform/battery/Custom_Charging_Mode`, `/sys/devices/platform/dynamic_boost/dynamic_boost`, `/sys/devices/system/cpu/cpufreq/hotplug/cpu_num_base`, `/sys/kernel/mm/ksm/*`, `/sys/mtuart/conse`.
  - **`/proc/*`** (default `proc`): `/proc/bootprof`, `/proc/mtprof/{cputime,reboot_pid}`.
- **Fix**: Before switching SELinux to enforcing, label the nodes actually touched by non-`init` daemons (especially `sensors`, `thermal`, `leds-mt65xx`, `lcd-backlight`, `wpa_supplicant` sockets, and `sec`/`misc-sd`/`ttyMT2` if opened by daemons). Most `init`-written tunables (`/proc/sys/*`, `/sys/kernel/mm/ksm/*`) do not need custom labels unless other domains access them.

---

#### M5. 41 properties in `system.prop` / `init.mt8127.rc` fall back to `u:object_r:default_prop:s0`
- **Locations**:
  - `device/amazon/mt8127-common/sepolicy/property_contexts:1-17`
  - `device/amazon/mt8127-common/system.prop`
  - `device/amazon/austin/system.prop`
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc`
- **Evidence**:
  - Non-default properties properly labeled in `nonplat_property_contexts`: `a2dp.`, `af.`, `amzn_dha.`, `amzn_drm.`, `mtk_sec_enable`, `mtk_wifi.`, `persist.af.`, `persist.mtk.wcn`, `persist.sys.pq`, `service.nvram_init`, `service.wcn`, `streamin.`, `streamout.`, `sys.rpmb.ready`, `wlan.mtk.wifi.5g` (15 rules, no duplicate/shadow issues).
  - Vendor/MTK properties still hitting `default_prop` (`*`, `plat_property_contexts:1`):
    - `ro.mediatek.{platform,chip_ver,version.release,aal,wlan.wsc,wlan.p2p}`, `mediatek.wlan.{ctia,chip}`
    - `mtk_in_house_tee_support`, `ro.btstack`, `persist.wifi.rssi.thresholds`, `ro.smartvolume.config`
    - `ro.usb.{vid,pid.*}`, `ro.sys.usb.{storage.type,bicr,charging.only}`
    - `ro.boot.rpmb_state`, `ro.sf.{lcd_density,hwrotation}`, `persist.panel.orientation`
    - Standard AOSP/read-only props (`ro.opengles.version`, `ro.display.colorfade`, `ro.audio.*`, `wifi.*interface`, `drm.service.enabled`, `keyguard.no_require_sim`, `ro.radio.*`, `ro.carrier`, `persist.adb.nonblocking_ffs`, `ro.recovery.wl.maxstore`).
- **Fix**: Under enforcing SELinux, `default_prop` is readable by `domain` (except isolated apps) via `plat_sepolicy`, so `ro.*` props usually work, but **writable** vendor props (`persist.wifi.rssi.thresholds`, `persist.panel.orientation`, `mediatek.wlan.ctia`, etc.) should get explicit `property_contexts` entries if non-`init` daemons set them.

---

#### M6. `/dev/block/platform/mtk-msdc.0/by-name/*` casing inconsistency vs stock `factory_init.rc`
- **Locations**:
  - `device/amazon/mt8127-common/sepolicy/file_contexts:60-69`
  - `device/amazon/austin/recovery.fstab:5-13`
  - Stock: `extracted/boot/ramdisk/factory_init.rc:167-185,208` and `extracted/boot/ramdisk/fstab.mt8127:5-11`
- **Evidence**:
  - `file_contexts:60-69` uses uppercase `MISC`, `LOGO`, `UBOOT`, `TEE1`, `PRO_INFO`, lowercase `system`, `userdata`, `cache`, `boot`, `recovery`.
  - Stock `fstab.mt8127:5-11` confirms lowercase `userdata`/`cache` and uppercase `MISC`. Stock `factory_init.rc:208` confirms uppercase `SEC_RO`.
  - However, stock `factory_init.rc:175,183` references lowercase `proinfo`/`logo` (likely stale MTK template paths, as Fire OS 5 GPT typically uses uppercase `PRO_INFO`, `LOGO`, `UBOOT`, `TEE1`, `MISC`).
- **Fix**: On first boot in TWRP/adb shell, run `ls -la /dev/block/platform/mtk-msdc.0/by-name/` and confirm exact casing matches `file_contexts:60-69` and `recovery.fstab:5-13`.

---

#### M7. Unused Camera HAL3 implementation libraries installed on a HAL1-only device
- **Locations**:
  - `out/target/product/austin/system/vendor/lib/camera.device@3.2-impl.so` (159,552 B)
  - `out/target/product/austin/system/vendor/lib/camera.device@3.3-impl.so` (45,812 B)
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:118` (`TARGET_HAS_LEGACY_CAMERA_HAL1 := true`)
- **Evidence**:
  - `camera.device@1.0-impl.so` is correctly installed and matches `manifest.xml` (`ICameraProvider` `v2.4`, `legacy/0`). `@3.2` and `@3.3` are unused overhead (~205 KiB) pulled in by `android.hardware.camera.provider@2.4-impl` dependencies.
- **Fix**: Harmless; leave unless trimming aggressively.

---

#### M8. Non-Treble `system/lib` vs `system/vendor/lib` layout & `composer@2.1` cross-check
- **Locations**:
  - `out/target/product/austin/system/lib/hw/` vs `out/target/product/austin/system/vendor/lib/hw/`
  - `out/target/product/austin/system/vendor/manifest.xml`
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:109` (`TARGET_USES_HWC2 := false`)
  - `device/amazon/mt8127-common/mt8127.mk:129-130`
- **Evidence (verified OK)**:
  - `/vendor` symlink in `out/target/product/austin/root/vendor` points to `/system/vendor`.
  - All `nonplat_file_contexts` vendor rules use `/(vendor|system/vendor)/...` regexes (lines 1–44), so both paths label identically.
  - **Zero** duplicate filenames between `system/lib/` and `system/vendor/lib/`.
  - `system/vendor/manifest.xml` (5,432 B) is **correctly placed** — verified against `system/libvintf/VintfObject.cpp:61` (`"/vendor/manifest.xml"`).
  - Required LOS 15.1 files checked and **present**:
    - `system/lib/egl/egl.cfg` (`0 0 android\n0 1 mali`)
    - `system/lib/libstlport.so` (234,836 B)
    - `root/sbin/charger` (558,356 B) + `root/res/images/charger/{battery_fail.png,battery_scale.png}`
    - `system/lib/hw/{audio.primary,camera,gralloc,hwcomposer,keystore,lights,memtrack,sensors,thermal}.mt8127.so`
    - `system/lib/hw/{amzn_dha,amzn_drmprov}.mt8127.so`
    - `system/vendor/lib/hw/power.default.so` + `android.hardware.*-impl.so`
    - `system/vendor/lib/hw/android.hardware.graphics.mapper@2.0-impl.so` & `android.hardware.renderscript@1.0-impl.so` (correctly labeled `same_process_hal_file` by `nonplat_file_contexts:38,42`).
  - Note: `hwcomposer.mt8127.so` is HWC1 wrapped by `libhwc2on1adapter.so` (126 KiB) inside `android.hardware.graphics.composer@2.1-service` — valid for Oreo 8.1 non-Treble. Just confirm at runtime that HWC2-on-1 adapter doesn't hit Mali r4p0 buffer-fence issues (not a packaging bug).

---

### LOW

#### L1. `/system` space usage & optional bloat breakdown
- **Total files in `out/target/product/austin/system/`**: **586.77 MiB**
- **Actual block-based OTA image size** (`system.transfer.list`: `165,445` × 4 KiB blocks): **646.27 MiB** (**53.8%** of `BOARD_SYSTEMIMAGE_PARTITION_SIZE = 1,258,291,200` B / 1200 MiB -> **~554 MiB free**).
- **Largest directories/files**:
  - `app/webview/webview.apk`: 86.10 MiB
  - `app/LatinIME/LatinIME.apk`: 48.00 MiB
  - `priv-app/Settings/Settings.apk`: 34.11 MiB
  - `framework/framework-res.apk`: 31.75 MiB
  - `usr/icu/icudt58l.dat`: 22.24 MiB
  - `fonts/NotoSansCJK-Regular.ttc`: 17.81 MiB
  - `media/audio/`: 15.35 MiB
  - `priv-app/SystemUI/SystemUI.apk`: 12.84 MiB
  - `lib/libLLVM.so`: 10.88 MiB
  - `system/xbin/` (`userdebug` tools: `gdbserver`, `strace`, `tcpdump`, `vim`, `nano`, `htop`, `rsync`, `7z`, `unrar`, etc.): 7.51 MiB (plus `ssh`/`sshd`/`sftp`/`scp` in `system/bin/`).
- **Note**: `languages_full.mk` (`mt8127.mk:24`) fits comfortably today; switch to `languages_default.mk` only if flashing larger GApps packages.

#### L2. `proprietary-files.txt` vs `vendor/amazon/` vs `stock_blobs.txt` — CLEAN
- `mt8127-common/proprietary-files.txt`: **138/138** entries present in `stock_blobs.txt`, `vendor/amazon/mt8127-common/proprietary/`, and `out/target/product/austin/system/`.
- `austin/proprietary-files.txt`: **22/22** entries present in `stock_blobs.txt`, `vendor/amazon/austin/proprietary/`, and `out/target/product/austin/system/`.
- **0 missing `NEEDED` shared libraries** across all proprietary binaries/libraries.
- **0 orphaned/extra files** in `vendor/amazon/*/proprietary/`.
- Stock `VENDOR/HW/FW` entries excluded from `proprietary-files.txt` are all intentional or replaced by open-source/config equivalents:
  - Replaced by configs/source: `etc/firmware/WMT_SOC.cfg` (`configs/WMT_SOC.cfg`), `lib/egl/egl.cfg` (`configs/egl.cfg`), `lib/hw/lights.mt8127.so` (`liblights/lights.c`), `vendor/etc/audio_effects.conf` (`configs/audio_effects.conf`), `vendor/etc/audio_policy.conf` (replaced by XML policy).
  - Built by AOSP/LOS: `audio.{a2dp,primary,r_submix,usb}.default.so`, `audio_policy.stub.so`, `bluetooth.default.so`, `gralloc.default.so`, `keystore.default.so`, `local_time.default.so`, `power.default.so`, `vibrator.default.so`.
  - Intentionally omitted stock blobs: `lib/modules/ufsd.ko` (proprietary Tuxera NTFS), `lib/drm/libfwdlockengine.so`, `lib/hw/audio.sco.default.so`, `lib/hw/audio_policy.default.so`, `lib/hw/perfboost.default.so`, `vendor/lib/mediadrm/libdrmclearkeyplugin.so` (Oreo uses HIDL DRM), `vendor/lib/mediadrm/libmockdrmcryptoplugin.so`, plus unused compass daemons `bin/akmd09911`, `bin/akmd8963`.

#### L3. Extra software features vs stock `etc/permissions/`
- `mt8127.mk:44` installs `android.software.sip.voip.xml` and AOSP `tablet_core_hardware.xml` includes `android.hardware.location.network` — both are software features (not missing hardware), though stock `tablet_core_hardware.xml` omits them. Harmless to leave or trim.

#### L4. `sepolicy.permissivedomains` is clean
- Both `obj/ETC/sepolicy_intermediates/sepolicy.permissivedomains` and `obj/ETC/sepolicy.recovery_intermediates/sepolicy.permissivedomains` contain only standard LOS 15.1 `userdebug` domains: `su`, `sudaemon`, `backuptool`. No `mt8127-common` domain is set permissive individually.

#### L5. `hwservice_contexts` & `service_contexts` — COMPLETE
- Every single one of the **17** HAL interfaces declared in `device/amazon/mt8127-common/manifest.xml` resolves cleanly in `out/target/product/austin/root/plat_hwservice_contexts`.
- `nonplat_service_contexts` maps all 5 legacy MTK Binder services (`AAL`, `PQ`, `GuiExtService`, `NvRAMAgent`, `mtk.codecservice`). Once `guiext-server` (H2) is removed, drop `GuiExtService` from `service_contexts` and `service.te`.
