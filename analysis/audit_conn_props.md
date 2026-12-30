# Fire 7 2017 (`austin`) LineageOS 15.1 — Connectivity / Properties / Overlays / Input-Keylayout Audit

**Scope:** Read-only cross-check of:
- Device trees: `device/amazon/mt8127-common/` and `device/amazon/austin/`
- Built outputs: `out/target/product/austin/system/` (`build.prop`, `etc/wifi/*`, `etc/bluetooth/*`, `etc/firmware/*`, `usr/keylayout/*`, `usr/idc/*`, `vendor/lib/libwifi-hal.so`, `vendor/bin/hw/android.hardware.wifi@1.0-service`, `vendor/bin/hw/wpa_supplicant`, `vendor/lib/hw/android.hardware.bluetooth@1.0-impl.so`, `lib/libbt-vendor.so`, `lib/libbluetooth_mtk.so`)
- LOS 15.1 sources: `frameworks/base/`, `frameworks/opt/net/wifi/`, `hardware/interfaces/wifi/`, `hardware/interfaces/bluetooth/`, `external/wpa_supplicant_8/`, `system/bt/`, `bionic/linker/`, `build/make/core/Makefile`
- Kernel: `kernel/amazon/mt8127-common/` + built `out/target/product/austin/obj/KERNEL_OBJ/.config`
- Stock Fire OS `55.6.5.9`: `extracted/system_configs/`

**Audit Date:** 2026-12-30  
**Mode:** Strictly read-only (no files modified under `device/`, `~/los15/src/`, `extracted/`, or `.bin`).

---

## Executive Summary

| Severity | Count | Summary |
|---|---|---|
| **CRITICAL** | 3 | (1) `mt8127-common/system.prop` is **completely excluded** from built `build.prop`; (2) **No `service wpa_supplicant`** exists in any init `.rc` file; (3) `/dev/wmtWifi` is `system:system 0660`, unreadable/unwritable by `android.hardware.wifi@1.0-service` (`user wifi`, `group wifi gps`). |
| **HIGH** | 4 | (4) `mediatek_driver_cmd_nl80211.c` uninitialized `wpa_s` dereference on `ap0` + dead `getpower`/`get-rts-threshold` stubs + missing `p2p0->wlan0` remap for `COUNTRY`; (5) `libwifi-hal-mt66xx` leaves `WIFI_FEATURE_INFRA_5G` prop unset and disables link stats/GSCAN caps/alert/fw dump; (6) `ro.carrier=unknown` & Dalvik heap mismatch (`80m`/`384m` vs intended `96m`/`256m`) in built `build.prop`; (7) `ro.config.notification_sound=Verso.ogg` points to a **missing file** in built `/system/media/audio/notifications/`. |
| **MEDIUM** | 6 | (8) `ro.display.colorfade=false` is a dead prop in Oreo 8.1; (9) `mediatek.wlan.chip=mediatek.wlan.module.postfix=_` concatenated typo (inherited from stock); (10) `ro.build.fingerprint` spoofs 5.1.1 `LVY48F` on 8.1.0 `OPM7.181205.001`; (11) `storage_list.xml` overlay is dead/ignored in Oreo 8.1; (12) `wpa_supplicant.conf` `ctrl_interface=wlan0` vs `p2p_no_group_iface=1` + `use_p2p_group_interface=1` conflict & unused overlay confs; (13) `bt_stack.conf` missing Oreo 8.1 trace keys (`TRC_BNEP`, `TRC_PAN`, `TRC_HID_HOST`, `TRC_HID_DEV`) and `mt8127-common/system.prop` has unused `persist.radio.*` clutter & `ro.btstack=default` / `persist.radio.combo.chipid=-1`. |
| **LOW** | 6 | (14) `mt8127.mk` lists `wifi_hal` in `PRODUCT_PACKAGES`; (15) `service.adb.root=1` in `austin/system.prop` conflicts with `default.prop` `ro.adb.secure=1` on production builds; (16) `power_profile.xml` uses deprecated `cpu.speeds`/`cpu.active` keys (still functional in Oreo 8.1); (17) `WMT_SOC.cfg` matches stock minus 3 trailing blank lines; (18) `amazon_touch.idc` / `lightning-device.idc` / `lightning-device.kl` vs kernel `mtk-tpd` / `mtk-kpd` / `ACCDET` device names; (19) `init.mt8127.rc` creates `/data/misc/wpa_supplicant` while Oreo `init.rc` uses `/data/misc/wifi/wpa_supplicant`. |

---

## Detailed Findings

### CRITICAL

#### C1. `device/amazon/mt8127-common/system.prop` is completely omitted from built `system/build.prop`
- **Locations:**
  - `build/make/core/Makefile:212-216` (lines 253-256 in source):
    ```makefile
    ifdef TARGET_SYSTEM_PROP
    system_prop_file := $(TARGET_SYSTEM_PROP)
    else
    system_prop_file := $(wildcard $(TARGET_DEVICE_DIR)/system.prop)
    endif
    ```
  - `device/amazon/mt8127-common/BoardConfigCommon.mk` — **does NOT set `TARGET_SYSTEM_PROP`**.
  - `device/amazon/austin/BoardConfig.mk` — **does NOT set `TARGET_SYSTEM_PROP`**.
  - Built output `out/target/product/austin/system/build.prop:44-60` — ONLY includes `# from device/amazon/austin/system.prop`!
- **Impact:** **Every single property** in `device/amazon/mt8127-common/system.prop` (lines 1–70) is missing from the built image:
  - `ro.opengles.version=131072` (GLES 2.0 declaration missing!)
  - `ro.usb.vid=18d1`, `ro.usb.pid.mtp=4ee1`, `ro.usb.pid.mtp.adb=4ee2`, `ro.usb.pid.ptp=4ee5`, `ro.usb.pid.ptp.adb=4ee6`, `ro.usb.pid.adb=4ee7` — **`init.mt8127.usb.rc:6,19-20,30-31,40-41,51-52,61-62` and `init.recovery.mt8127.rc:13-14` reference these; Oreo `init` skips writes with undefined properties, breaking USB gadget / ADB / MTP / PTP switching!**
  - `sys.usb.ffs.aio_compat=true` and `persist.adb.nonblocking_ffs=0` — **Kernel 3.10 FunctionFS lacks AIO; without this, `adbd` USB debugging breaks or fails to enumerate.**
  - `persist.sys.usb.config=mtp,adb` and `persist.sys.isUsbOtgEnabled=1`
  - `wifi.interface=wlan0`, `wifi.direct.interface=p2p0`, `wifi.tethering.interface=ap0`, `ro.mediatek.wlan.wsc=1`, `ro.mediatek.wlan.p2p=1`, `mediatek.wlan.ctia=0`, `persist.wifi.rssi.thresholds=-92,-77,-68,-63`
  - `ro.mediatek.platform=MT8127`, `ro.mediatek.chip_ver=S01`, `ro.mediatek.version.release=ALPS.W10.24.p0`, `mtk_in_house_tee_support=true`
  - `drm.service.enabled=true`
  - `keyguard.no_require_sim=1`, `ro.radio.noril=1`, `ro.carrier=wifi-only`, `ro.config.nocheckin=yes`
  - `ro.audio.silent=0`, `ro.audio.monitorRotation=true`
  - `persist.sys.disable_rescue=true` (bring-up safeguard absent!)
- **Fix:** Set in `device/amazon/mt8127-common/BoardConfigCommon.mk` (and/or append austin's in `austin/BoardConfig.mk`):
  ```makefile
  TARGET_SYSTEM_PROP += device/amazon/mt8127-common/system.prop
  ```
  and in `device/amazon/austin/BoardConfig.mk` (after `-include BoardConfigCommon.mk`):
  ```makefile
  TARGET_SYSTEM_PROP += device/amazon/austin/system.prop
  ```
  Verify after rebuild that `out/target/product/austin/system/build.prop` contains both sections.

---

#### C2. Missing `service wpa_supplicant` init definition — Wi-Fi cannot start on Oreo 8.1
- **Locations:**
  - `frameworks/opt/net/wifi/libwifi_system/supplicant_manager.cpp:35,40,171`:
    ```cpp
    const char kSupplicantInitProperty[] = "init.svc.wpa_supplicant";
    const char kSupplicantServiceName[] = "wpa_supplicant";
    property_set("ctl.start", kSupplicantServiceName);
    ```
  - `external/wpa_supplicant_8/wpa_supplicant/` — no `android.hardware.wifi.supplicant@1.0-service.rc` exists in this LOS 15.1 tree (`find external/wpa_supplicant_8 hardware/interfaces/wifi -name '*.rc'` returned only `hostapd.android.rc` and `android.hardware.wifi@1.0-service.rc`).
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc` — defines NO `wpa_supplicant` service!
  - Confirmed in built output: `grep -rn 'wpa_supplicant' out/target/product/austin/root/ out/.../etc/init/ out/.../vendor/etc/init/` shows **zero `service wpa_supplicant` entries** (only `mkdir` / `chmod` / `file_contexts`).
  - Note: `/vendor/bin/hw/wpa_supplicant` **IS** built (`1,460,248B`) with `android.hardware.wifi.supplicant@1.0.so` linked, and `manifest.xml:173-180` declares `android.hardware.wifi.supplicant@1.0::ISupplicant/default`.
- **Impact:** When Android turns Wi-Fi on, `SupplicantManager::StartSupplicant()` sets `ctl.start wpa_supplicant`, init logs `Control message: Could not find 'wpa_supplicant' for ctl.start`, `init.svc.wpa_supplicant` never becomes `running`, and Wi-Fi fails immediately.
- **Fix:** Add `service wpa_supplicant` to `device/amazon/mt8127-common/rootdir/init.mt8127.rc` (matching Oreo 8.1 non-Treble HIDL supplicant binary `/vendor/bin/hw/wpa_supplicant`):
  ```rc
  service wpa_supplicant /vendor/bin/hw/wpa_supplicant \
      -iwlan0 -Dnl80211 -c/data/misc/wifi/wpa_supplicant.conf \
      -I/system/etc/wifi/wpa_supplicant_overlay.conf \
      -O/data/misc/wifi/sockets \
      -puse_p2p_group_interface=1 \
      -e/data/misc/wifi/entropy.bin -g@android:wpa_wlan0
      class main
      socket wpa_wlan0 dgram 660 wifi wifi
      disabled
      oneshot
  ```
  (Verify whether `p2p0` is started via `-N -ip2p0 -Dnl80211 -c/data/misc/wifi/p2p_supplicant.conf -I/system/etc/wifi/p2p_supplicant_overlay.conf` or dynamically via HIDL `ISupplicant::getInterface` — in Oreo 8.1 `SupplicantStaIfaceHal` / `WifiP2pNative` calls `addInterface`/`getInterface` over HIDL, OR you can pass `-N` if using legacy dual-interface startup. Also ensure SELinux domain transition via `hal_wifi_supplicant_default_exec` in `nonplat_file_contexts:3`, which is already present, and add `user wifi` / `group wifi inet keystore` or matching capabilities as required when switching enforcing.)

---

#### C3. `/dev/wmtWifi` ownership (`system:system 0660`) blocks `android.hardware.wifi@1.0-service` (`user wifi`, `group wifi gps`)
- **Locations:**
  - `device/amazon/mt8127-common/rootdir/init.mt8127.rc:155-157`:
    ```rc
    mknod /dev/wmtWifi c 153 0
    chmod 0660 /dev/wmtWifi
    chown system system /dev/wmtWifi
    ```
  - `device/amazon/mt8127-common/rootdir/ueventd.mt8127.rc:9`:
    ```rc
    /dev/wmtWifi  0660  system  system
    ```
  - `out/target/product/austin/system/vendor/etc/init/android.hardware.wifi@1.0-service.rc:1-4`:
    ```rc
    service wifi_hal_legacy /vendor/bin/hw/android.hardware.wifi@1.0-service
        class hal
        user wifi
        group wifi gps
    ```
  - `frameworks/opt/net/wifi/libwifi_hal/wifi_hal_common.cpp:101,110,210,245,271` — `wifi_load_driver()`, `wifi_unload_driver()`, and `wifi_change_fw_path()` directly `open(WIFI_DRIVER_STATE_CTRL_PARAM, O_WRONLY)` and `open(WIFI_DRIVER_FW_PATH_PARAM, O_WRONLY)` (both set to `/dev/wmtWifi` in `BoardConfigCommon.mk:89,93`).
  - `hardware/interfaces/wifi/1.1/default/wifi_mode_controller.cpp:63,67` — `wifi_hal_legacy` calls `driver_tool_->LoadDriver()` and `driver_tool_->ChangeFirmwareMode(...)`.
  - Confirmed `kernel/amazon/mt8127-common/drivers/misc/mediatek/connectivity/conn_soc/common/linux/pub/wmt_chrdev_wifi.c:367-640`: `WIFI_write` accepts `local[0]` in `{'0','1','2','D','S','P','A'}`, so `BoardConfigCommon.mk` values `STA`/`AP`/`P2P`/`1`/`0` ARE compatible with the kernel driver's first-byte parsing.
- **Impact:** `android.hardware.wifi@1.0-service` runs as `uid=wifi`, `gid=wifi,gps` (NOT `system`). When it calls `open("/dev/wmtWifi", O_WRONLY)`, the kernel returns **`EACCES`**, preventing Wi-Fi driver power-on (`1`), power-off (`0`), and AP/STA/P2P mode switching (`AP`/`STA`/`P2P`). Note that `DriverTool::TakeOwnershipOfFirmwareReload()` (`driver_tool.cpp:31-45`) tries `chown(WIFI_DRIVER_FW_PATH_PARAM, AID_WIFI, AID_WIFI)` which also fails if caller is not `root`.
- **Fix:** Change ownership in both `device/amazon/mt8127-common/rootdir/init.mt8127.rc:157` and `device/amazon/mt8127-common/rootdir/ueventd.mt8127.rc:9` to:
  ```rc
  chown wifi wifi /dev/wmtWifi
  chmod 0660 /dev/wmtWifi
  ```
  (or `chown wifi system /dev/wmtWifi` if a `system`-group daemon also needs write access). Also ensure `sepolicy/` grants `hal_wifi_default` `rw_file_perms` on `wmtWifi_device:chr_file` before turning SELinux enforcing.

---

### HIGH

#### H1. `lib_driver_cmd_mt66xx` (`mediatek_driver_cmd_nl80211.c`) has uninitialized `wpa_s` dereference for `ap0` and stubbed/broken commands
- **Verification of linking:** `lib_driver_cmd_mt66xx` **IS** properly linked into `/vendor/bin/hw/wpa_supplicant` via `external/wpa_supplicant_8/wpa_supplicant/Android.mk:1605-1606` (confirmed via binary strings: `wpa_driver_mediatek_set_country`, `Ignore COUNTRY cmd %s`, `Update channel list after country code changed`, `btcoexmode`).
- **Bugs found in `device/amazon/mt8127-common/wpa_supplicant_8_lib/mediatek_driver_cmd_nl80211.c`:**
  1. **Lines 130–139 (`ap0` crash risk):** When `os_strcmp(bss->ifname, "ap0") == 0`, `hapd` is assigned and **`wpa_s` is left uninitialized**. If `MACADDR` (line 150), `COUNTRY` (line 163), or `stop` (line 175) runs on `ap0`, `wpa_s` is dereferenced uninitialized (UB / segfault).
  2. **Lines 57–65 (`MTK_TC1_FEATURE` not defined):** `wpa_driver_mediatek_set_country()` sends `SIOCSIWPRIV` (`0x8B0C`) with `COUNTRY %s`. Without `-DMTK_TC1_FEATURE` in `wpa_supplicant_8_lib/Android.mk`, calls on `p2p0` are not redirected to `wlan0`. (Check kernel `conn_soc` `wlan` driver to verify whether `p2p0` accepts `SIOCSIWPRIV` `COUNTRY`.)
  3. **Lines 188–205 (`getpower`, `get-rts-threshold`):** Underlying calls are commented out while `ret = -1`, so both always fail.
  4. **Lines 242–265:** `wpa_driver_set_p2p_noa`, `wpa_driver_get_p2p_noa`, `wpa_driver_set_p2p_ps` always return `-1` (`ignored`), and `wpa_driver_set_ap_wps_p2p_ie` is a no-op returning `0`.
  5. **Line 216 (`btcoexscan-*`, `btcoexmode`):** Silently return `0` with comment `mt5921 linux driver not implement yet`.
- **Fix:** Initialize `struct wpa_supplicant *wpa_s = NULL;` and guard `wpa_s` accesses when `hapd != NULL` (or handle `ap0` safely). Confirm `SIOCSIWPRIV` `COUNTRY` works on `wlan0` / `p2p0` in `conn_soc/drv_wlan/mt_wifi/` during bring-up.

---

#### H2. `libwifi-hal-mt66xx` IS linked into `vendor/lib/libwifi-hal.so`, but check missing HAL functions & `ro.wlan.mtk.wifi.5g`
- **Verification of linking:**
  - `frameworks/opt/net/wifi/libwifi_hal/Android.mk:105-107` selects `LIB_WIFI_HAL := libwifi-hal-mt66xx` when `BOARD_WLAN_DEVICE == MediaTek`.
  - `out/target/product/austin/system/vendor/bin/hw/android.hardware.wifi@1.0-service` `DT_NEEDED` includes `libwifi-hal.so`.
  - `out/target/product/austin/system/vendor/lib/libwifi-hal.so` contains `init_wifi_vendor_hal_func_table`, `is_wifi_driver_loaded`, `/dev/wmtWifi`, and `ro.wlan.mtk.wifi.5g` — confirming `device/amazon/mt8127-common/wifi_hal/` IS compiled and linked (not fallback stub).
- **Issues in `device/amazon/mt8127-common/wifi_hal/wifi_hal.cpp`:**
  1. **Lines 129–156:** `wifi_get_gscan_capabilities`, `wifi_get_link_stats`, `wifi_set_link_stats`, `wifi_clear_link_stats`, `wifi_get_firmware_memory_dump`, `wifi_set_alert_handler`, `wifi_reset_alert_handler`, `wifi_rtt_get_responder_info`, `wifi_enable_responder`, `wifi_disable_responder`, `wifi_set_nodfs_flag` are all **commented out** (so Oreo's `wifi_hal_legacy` falls back to stubs for these).
  2. **Lines 988–991:** `property_get("ro.wlan.mtk.wifi.5g", prop_buf, NULL); if (!strcmp(prop_buf, "1"))` — **Bug: `NULL` default value passed to `property_get`** (on Android `property_get(..., default)` returns `0` and leaves `prop_buf` uninitialized when the property is missing and `default_value == NULL`!). On MT6627 / austin (2.4 GHz only), `ro.wlan.mtk.wifi.5g` is NOT set, so `strcmp` reads uninitialized stack bytes (`prop_buf`) and could falsely advertise `WIFI_FEATURE_INFRA_5G` (or crash/UB)!
- **Fix:** Initialize `char prop_buf[PROPERTY_VALUE_MAX] = {0};` and pass `"0"` as the default value to `property_get("ro.wlan.mtk.wifi.5g", prop_buf, "0")`. Explicitly set `ro.wlan.mtk.wifi.5g=0` in `mt8127-common/system.prop` (austin MT6627 is 2.4 GHz only).

---

#### H3. Built `build.prop` has `ro.carrier=unknown` and mismatched Dalvik heap (`80m`/`384m`)
- **Locations:**
  - `out/target/product/austin/system/build.prop:64`: `ro.carrier=unknown` (because `mt8127-common/system.prop`'s `ro.carrier=wifi-only` is never included — see **C1**).
  - `out/target/product/austin/system/build.prop:65-70`:
    ```
    dalvik.vm.heapstartsize=8m
    dalvik.vm.heapgrowthlimit=80m
    dalvik.vm.heapsize=384m
    dalvik.vm.heaptargetutilization=0.75
    dalvik.vm.heapminfree=512k
    dalvik.vm.heapmaxfree=8m
    ```
  - Cause: `device/amazon/mt8127-common/mt8127.mk:199-209`:
    1. Inherits `frameworks/native/build/tablet-7in-hdpi-1024-dalvik-heap.mk` (`80m`/`384m`)
    2. Inherits `build/target/product/go_defaults.mk` -> `go_defaults_common.mk:39-40` (`128m`/`256m`)
    3. Appends `PRODUCT_PROPERTY_OVERRIDES += dalvik.vm.heapgrowthlimit=96m dalvik.vm.heapsize=256m`
    4. Because Android's build system keeps the **first** occurrence of duplicate keys in `ADDITIONAL_BUILD_PROPERTIES`, `tablet-7in-hdpi-1024-dalvik-heap.mk`'s `80m`/`384m` **wins** and overrides both `go_defaults_common.mk` and `mt8127.mk`'s explicit `96m`/`256m`!
    5. Same issue affects `ro.config.low_ram=true` (emitted twice by `go_defaults_common.mk` and `mt8127.mk`, harmlessly both `true`).
- **Impact:** On a 1 GB RAM device, `heapsize=384m` allows a single large-heap app to consume ~40% of total RAM and cause severe LMK thrashing, while `heapgrowthlimit=80m` is smaller than intended (`96m`) and stock (`96m`/`256m`, `extracted/system_configs/build.prop:137-138`).
- **Fix:** Remove the `inherit-product` of `tablet-7in-hdpi-1024-dalvik-heap.mk` (or put `PRODUCT_PROPERTY_OVERRIDES` for `dalvik.vm.*` *before* inheriting it), and keep a single explicit set: `heapstartsize=8m`, `heapgrowthlimit=96m`, `heapsize=256m`, `heaptargetutilization=0.75`, `heapminfree=512k`, `heapmaxfree=8m` (or `go_defaults_common.mk`'s `128m`/`256m` if preferred — avoid mixing 3 overlapping definitions).

---

#### H4. `ro.config.notification_sound=Verso.ogg` references a file absent from built `/system/media/audio/notifications/`
- **Locations:**
  - `device/amazon/austin/system.prop:11`: `ro.config.notification_sound=Verso.ogg`
  - `out/target/product/austin/system/build.prop:56`: `ro.config.notification_sound=Verso.ogg`
  - `find out/target/product/austin/system/media/ -iname '*verso*'` returned **empty** (not shipped in LineageOS 15.1; `Verso.ogg` is a Fire OS tone).
- **Impact:** Default notification sound resolves to missing asset (silent default notification until user selects another tone).
- **Fix:** Change `ro.config.notification_sound` in `device/amazon/austin/system.prop:11` to an actual built tone present in `/system/media/audio/notifications/` (e.g., `Argon.ogg` or `pixiedust.ogg`, or remove the override to use LineageOS default).

---

### MEDIUM

#### M1. `ro.display.colorfade=false` does not exist in Oreo 8.1 `frameworks/base`
- **Locations:**
  - `device/amazon/mt8127-common/system.prop:7`: `ro.display.colorfade=false`
  - `grep -rn 'colorfade\|COLORFADE' frameworks/base/services/core/java/com/android/server/display/` returned **zero** matches!
  - In Oreo 8.1, ColorFade/screen-light animation is controlled by `R.bool.config_animateScreenLights` (`DisplayPowerController.java:434`), which IS properly set to `false` in `device/amazon/mt8127-common/overlay/frameworks/base/core/res/res/values/config.xml:27`.
- **Impact:** Harmless dead property, misleading comment.
- **Fix:** Remove `ro.display.colorfade=false` from `mt8127-common/system.prop` (keep `config_animateScreenLights=false` in `config.xml`).

---

#### M2. `mediatek.wlan.chip=mediatek.wlan.module.postfix=_` concatenated typo (inherited from stock)
- **Locations:**
  - `device/amazon/mt8127-common/system.prop:20`: `mediatek.wlan.chip=mediatek.wlan.module.postfix=_`
  - `extracted/system_configs/build.prop:134`: identical typo in stock Fire OS `55.6.5.9`.
- **Impact:** Corrupted `mediatek.wlan.chip` value and missing `mediatek.wlan.module.postfix` key. (Low runtime risk if LOS doesn't read it, since driver is built-in, not `.ko`.)
- **Fix:** Either drop both unused Lollipop props or split properly into `mediatek.wlan.chip=CONSYS_8127` and `mediatek.wlan.module.postfix=_` (if any MTK blob reads them).

---

#### M3. `ro.build.fingerprint` spoofs Fire OS 5.1.1 (`LVY48F`) on Oreo 8.1 (`OPM7.181205.001`)
- **Locations:**
  - `device/amazon/austin/lineage.mk:40-43`:
    ```makefile
    PRIVATE_BUILD_DESC="austin-user 5.1.1 LVY48F 55.6.5.9_user_659664620 release-keys"
    BUILD_FINGERPRINT := Amazon/austin/austin:5.1.1/LVY48F/55.6.5.9_user_659664620:user/release-keys
    ```
  - `out/target/product/austin/system/build.prop:38-39` vs `build.prop:4,11` (`OPM7.181205.001`, `8.1.0`, `sdk=27`, `test-keys`).
- **Impact:** Some apps / Play services / crash reporters check fingerprint Android version consistency (5.1.1 fingerprint while `ro.build.version.release=8.1.0` & `sdk=27`). Also `BUILD_FINGERPRINT` matching stock 5.1.1 will not pass modern SafetyNet/Play Integrity anyway, and in LOS 15.1 unofficial builds normally leave `BUILD_FINGERPRINT` matching the ROM (or match only if CTS/Play Store certification is specifically verified).
- **Fix:** Document whether keeping `LVY48F` is intentional for legacy compatibility (e.g. Amazon apps/Play Store profile); otherwise drop the 5.1.1 override so fingerprint reflects Oreo 8.1.0 `OPM7.181205.001`.

---

#### M4. `overlay/frameworks/base/core/res/res/xml/storage_list.xml` is dead/ignored in Oreo 8.1
- **Locations:**
  - `device/amazon/mt8127-common/overlay/frameworks/base/core/res/res/xml/storage_list.xml:1-23` (defines `/storage/sdcard0`, `/storage/sdcard1`, `/storage/usbotg`).
  - `grep -rn 'storage_list' frameworks/base/services/ system/vold/` returned **zero** matches! (Android 6.0+ replaced `storage_list.xml` with `vold` + `fstab` `voldmanaged=` entries.)
  - Note: `device/amazon/mt8127-common/rootdir/fstab.mt8127:10-11` DOES properly have `voldmanaged=sdcard1:auto,encryptable=userdata` and `voldmanaged=usbotg:auto`.
- **Impact:** Stale overlay file; does not break booting, but can mislead developers editing mount points. (Also note `/storage/sdcard0` is no longer used in Oreo 8.1 — emulated primary storage mounts at `/storage/emulated/0` via `sdcard` daemon.)
- **Fix:** Remove `overlay/frameworks/base/core/res/res/xml/storage_list.xml` (or leave a comment noting `vold` reads `fstab.mt8127`).

---

#### M5. `configs/wifi/wpa_supplicant.conf` & overlay confs: `ctrl_interface=wlan0` vs `p2p_no_group_iface=1` + `use_p2p_group_interface=1`
- **Locations:**
  - `device/amazon/mt8127-common/configs/wifi/wpa_supplicant.conf:1,11-12`:
    ```ini
    ctrl_interface=wlan0
    ...
    p2p_no_group_iface=1
    driver_param=use_p2p_group_interface=1
    ```
  - `device/amazon/mt8127-common/configs/wifi/wpa_supplicant_overlay.conf:1-2`:
    ```ini
    p2p_no_group_iface=1
    driver_param=use_p2p_group_interface=1
    ```
  - `device/amazon/mt8127-common/configs/wifi/p2p_supplicant_overlay.conf:1-3`:
    ```ini
    p2p_no_group_iface=1
    driver_param=use_p2p_group_interface=1
    bss_expiration_scan_count=1
    ```
- **Issues:**
  1. **Internal contradiction:** `p2p_no_group_iface=1` tells `wpa_supplicant` *not* to create a separate P2P group interface, while `driver_param=use_p2p_group_interface=1` tells the driver to use one! (Stock overlays had these too; verify P2P/Miracast behavior on MT6627 during bring-up.)
  2. `ctrl_interface=wlan0` is overridden only if `-O/data/misc/wifi/sockets` is passed on the `wpa_supplicant` command line (see **C2**); without `-O`, Oreo sockets won't land in `/data/misc/wifi/sockets`.
  3. Neither `wpa_supplicant_overlay.conf` nor `p2p_supplicant_overlay.conf` is loaded unless passed via `-I` in `service wpa_supplicant` (see **C2**).
  4. Compare with `external/wpa_supplicant_8/wpa_supplicant/wpa_supplicant_template.conf`: Oreo template also sets `eapol_version=1`, `ap_scan=1`, `fast_reauth=1`, `pmf=1`, `p2p_add_cli_chan=1`.
- **Fix:** Align `service wpa_supplicant` args with `-O/data/misc/wifi/sockets -I/system/etc/wifi/wpa_supplicant_overlay.conf`, set `update_config=1` and standard Oreo fields (`eapol_version=1`, `ap_scan=1`, `fast_reauth=1`, `pmf=1`), and test `p2p_no_group_iface=1` vs `use_p2p_group_interface=1` for Wi-Fi Direct/Miracast.

---

#### M6. Bluetooth `bt_stack.conf` missing Oreo 8.1 trace flags + unused `persist.radio.*` props
- **Bluetooth compatibility verification (PASS):**
  - `manifest.xml:30-38`: `android.hardware.bluetooth@1.0::IBluetoothHci/default` is `passthrough arch="32"`.
  - `out/target/product/austin/system/vendor/lib/hw/android.hardware.bluetooth@1.0-impl.so` exports `HIDL_FETCH_IBluetoothHci` and `dlopen("libbt-vendor.so", RTLD_NOW)` (`vendor_interface.cc:30,192`).
  - `out/target/product/austin/system/lib/libbt-vendor.so` exports `BLUETOOTH_VENDOR_LIB_INTERFACE` (`mtk_bt_init`, `mtk_bt_op`, `mtk_bt_cleanup`) and handles `BT_VND_OP_POWER_CTRL`, `USERIAL_OPEN`, `USERIAL_CLOSE`, `FW_CFG`, `SCO_CFG`, `GET_LPM_IDLE_TIMEOUT`, `LPM_SET_MODE`, `LPM_WAKE_SET_STATE`, `EPILOG` — **fully matching `vendor_interface.cc:224-356`!**
  - **Missing `lab126_log_write` symbol:** Both `libbt-vendor.so` and `libbluetooth_mtk.so` have `U lab126_log_write`. This **IS** provided by `libshim_liblog.so` (`device/amazon/mt8127-common/libshims/shim_liblog.c:9`) and injected globally via `TARGET_LD_SHIM_LIBS` (`/system/lib/liblog.so|libshim_liblog.so`, `BoardConfigCommon.mk:144`). `bionic/linker/Android.bp:113` confirms `LD_SHIM_LIBS` is active.
  - `libnvram.so` (needed by `libbluetooth_mtk.so`) is present in `out/.../system/lib/libnvram.so`.
  - `BluetoothAddress::get_local_address()` (`bluetooth_address.cc:181-257`): since `ro.bt.bdaddr_path` is unset, it falls back to generating a random `22:22:xx:xx:xx:xx` address and persisting it to `persist.service.bdroid.bdaddr` (only calls `LOG_ALWAYS_FATAL` if `property_set` fails — verify SELinux allows `bluetooth` domain to write `persist.service.bdroid.bdaddr` or wire up factory BDADDR from NVRAM/idme).
  - `configs/bluetooth/bt_did.conf` matches `system/bt/main/bte_conf.cc:33-85` (`[DID1]`, `vendorId = 0x1949`, `vendorIdSource = 0x0002`, `productId = 0x1200`, `version = 0x5100`, `primaryRecord = true`).
  - `bdroid_buildcfg.h`: `BTM_DEF_LOCAL_NAME`, `BTA_AV_MAX_A2DP_MTU` (still used in `system/bt/bta/av/bta_av_cfg.cc:146,181,216`!), `BLE_INCLUDED`, `BTA_GATT_INCLUDED`, `SMP_INCLUDED` are all valid.
- **Minor issues:**
  1. `configs/bluetooth/bt_stack.conf` (copied verbatim from stock 5.1.1) omits Oreo 8.1 keys present in `system/bt/conf/bt_stack.conf`: `TRC_BNEP=2`, `TRC_PAN=2`, `TRC_HID_HOST=2`, `TRC_HID_DEV=2`.
  2. `mt8127-common/system.prop:25,38-40` contains `persist.radio.combo.chipid=-1`, `ro.radio.use-ppp=no`, `ro.radio.noril=1`, `persist.radio.noril=1` (keep `ro.radio.noril=1` if needed for Wi-Fi-only tablet checks; `persist.radio.combo.chipid=-1` matches stock and may be read by MTK connectivity blobs — verify before deleting).
  3. `BoardConfigCommon.mk:99-100`: `BOARD_HAVE_BLUETOOTH_MTK` and `BOARD_BLUETOOTH_DOES_NOT_USE_RFKILL` have zero references in Oreo 8.1 `system/bt/` or `hardware/interfaces/bluetooth/` (harmless legacy flags).
  4. `BTA_AV_MAX_A2DP_MTU` is set to `1788` (stock AOSP Oreo default is `1008` in `bta_av_api.h:101`). Keep an eye on A2DP choppiness/MTU negotiation during testing.
  5. `out/target/product/austin/system/build.prop:83` sets `net.bt.name=Android`, whereas `bdroid_buildcfg.h:20` sets `BTM_DEF_LOCAL_NAME "Amazon Fire"`.
- **Fix:** Add `TRC_BNEP=2`, `TRC_PAN=2`, `TRC_HID_HOST=2`, `TRC_HID_DEV=2` to `configs/bluetooth/bt_stack.conf` (or remove unused overrides and rely on `system/bt/conf/bt_stack.conf` + `bt_did.conf`). Check `persist.service.bdroid.bdaddr` SELinux label and consider reading factory BT MAC from NVRAM/idme if desired.

---

### LOW

#### L1. `mt8127.mk:169` lists `wifi_hal` in `PRODUCT_PACKAGES`
- `wifi_hal/Android.mk` defines `LOCAL_MODULE := libwifi-hal-mt66xx` (`BUILD_STATIC_LIBRARY`), NOT a module named `wifi_hal`. Line 169 (`wifi_hal \`) is a stale/phantom entry. Remove it.

#### L2. `service.adb.root=1` in `austin/system.prop:14` vs `default.prop:30` `ro.adb.secure=1`
- `out/target/product/austin/root/default.prop:30` sets `ro.adb.secure=1` while `out/target/product/austin/system/build.prop:59` sets `service.adb.root=1`. Move `service.adb.root=1` to `userdebug`-only overrides if planning any `user` builds.

#### L3. `power_profile.xml` uses deprecated `cpu.speeds` / `cpu.active` keys (still functional in Oreo 8.1)
- **Verification:** All 16 items/arrays in `mt8127-common/overlay/frameworks/base/core/res/res/xml/power_profile.xml` match `PowerProfile.java` constants:
  - `none`, `screen.on`, `screen.full`, `bluetooth.active`, `bluetooth.on`, `wifi.on`, `wifi.active`, `wifi.scan`, `dsp.audio`, `dsp.video`, `cpu.speeds`, `cpu.idle`, `cpu.awake`, `cpu.active`, `battery.capacity` (`2980`), `wifi.batchedscan`.
  - `cpu.speeds` (`598000`, `747500`, `1040000`, `1196000`, `1300000`) **exactly matches** stock `extracted/system_configs/etc/.tp/thermal.policy.conf` `thermal-cpufreq-0`!
  - `PowerProfile.java:323-333` falls back gracefully to single cluster (`mCpuClusters[0] = new CpuClusterKey("cpu.speeds", "cpu.active", 1)`) when `cpu.clusters.cores` is absent.
  - Note: Oreo 8.1 reports 1 CPU core count in `mCpuClusters[0]` unless `cpu.clusters.cores` is set to `4` (with `cpu.speeds.cluster0` and `cpu.active.cluster0`). Optional upgrade for better battery-stats accuracy.
  - **All `config.xml` overlays verified 100% VALID:**
    - `mt8127-common/overlay/.../values/config.xml` (10/10 keys exist with matching types in `frameworks/base/core/res/res/values/config.xml`): `config_sms_capable`, `config_voice_capable`, `config_showNavigationBar`, `config_enableAutoPowerModes`, `config_automatic_brightness_available`, `config_useDevInputEventForAudioJack`, `config_enableMultiUserUI`, `config_multiuserMaximumUsers`, `config_enableWifiDisplay`, `config_animateScreenLights`.
    - `austin/overlay/.../values/config.xml` (5/5 keys exist with matching types): `config_screenBrightnessSettingMinimum` (`10`), `config_screenBrightnessSettingDefault` (`102`), `config_screenBrightnessSettingMaximum` (`255`), `config_screenBrightnessDim` (`10`), `config_screenBrightnessDoze` (`17`).
    - Note: `config_useDevInputEventForAudioJack=false` matches MTK `accdet.c:1667` (`accdet_data.name = "h2w"` switch device, not `EV_SW` jack input device).

#### L4. `configs/WMT_SOC.cfg` vs stock `55.6.5.9`
- Identical key/values (`coex_wmt_ant_mode=1`, `wmt_gps_lna_pin=0`, `wmt_gps_lna_enable=0`, `co_clock_flag=0`); only difference is 3 trailing blank lines removed (77B vs 80B). **PASS.**

#### L5. Keylayout & IDC files vs stock `55.6.5.9` and kernel drivers
- **Diff vs stock `55.6.5.9`:**
  - `ACCDET.kl`: byte-for-byte **identical** (`144B`).
  - `lightning-device.kl`: **identical content**; only CRLF → LF line endings converted (`10182B` → `9735B`).
  - `amazon_touch.idc`: byte-for-byte **identical** (`1080B`).
  - `lightning-device.idc`: byte-for-byte **identical** (`809B`).
- **Kernel driver cross-check:**
  - `accdet` (`kernel/.../accdet/mt8127/accdet.c:1715-1725`): registers input device name `"ACCDET"` with `KEY_CALL`, `KEY_ENDCALL` (107 — **NOTE: `ACCDET.kl:2` maps scan code `122` to `ENDCALL`? That matches stock 55.6.5.9, verify with `getevent` on real headset**), `KEY_NEXTSONG` (163 -> `MEDIA_NEXT`), `KEY_PREVIOUSSONG` (165 -> `MEDIA_PREVIOUS`), `KEY_PLAYPAUSE` (164 -> `HEADSETHOOK`), `KEY_VOLUMEDOWN` (114 -> `VOLUME_DOWN`), `KEY_VOLUMEUP` (115 -> `VOLUME_UP`).
  - `mtk-kpd` (`kernel/.../keypad/kpd.c:36` & `arch/arm/mach-mt8127/ford/dct/dct_austin/cust_kpd.h:60-68`): registers `"mtk-kpd"` with `KEY_POWER` (116), `KEY_VOLUMEUP` (115), `KEY_VOLUMEDOWN` (114). No `mtk-kpd.kl` exists in stock either; Android falls back to `Generic.kl`, which maps 114/115/116 correctly.
  - Touchscreen (`kernel/.../drivers/input/touchscreen/mediatek/tpd.h:44`, `mtk_tpd.c:397,603`): registers input device name `"mtk-tpd"` (NOT `"amazon_touch"`). Stock `55.6.5.9` also shipped `amazon_touch.idc` with no `mtk-tpd.idc`, relying on Android's default touchscreen heuristics — verify multitouch/pressure/size calibration on real hardware with `dumpsys input`.
  - Note: `lightning-device.idc` has `touch.deviceType = touchPad` / `device.internal = 0` (inherited verbatim from stock Fire OS Amazon remote/accessory).

#### L6. `init.mt8127.rc:147` creates `/data/misc/wpa_supplicant` instead of `/data/misc/wifi/wpa_supplicant`
- Oreo 8.1 `system/core/rootdir/init.rc:419` already creates `/data/misc/wifi/wpa_supplicant 0770 wifi wifi` and `chmod 0660 /data/misc/wifi/wpa_supplicant.conf`. The extra `/data/misc/wpa_supplicant` in `init.mt8127.rc:147` is redundant/legacy (keep `mkdir /data/misc/wifi/sockets 0770 wifi wifi`).

---

## Priority Fix Order (Recommended)
1. **C1:** Add `TARGET_SYSTEM_PROP += device/amazon/mt8127-common/system.prop` (and `austin/system.prop`).
2. **C2:** Add `service wpa_supplicant /vendor/bin/hw/wpa_supplicant ...` to `init.mt8127.rc`.
3. **C3:** Change `/dev/wmtWifi` ownership to `wifi wifi` in `init.mt8127.rc:157` and `ueventd.mt8127.rc:9`.
4. **H2:** Fix uninitialized `prop_buf` / `NULL` default in `wifi_hal/wifi_hal.cpp:988` and set `ro.wlan.mtk.wifi.5g=0` in `system.prop`.
5. **H3:** Clean up overlapping `dalvik.vm.*` heap definitions in `mt8127.mk:199-209`.
6. **H4:** Fix missing `Verso.ogg` in `austin/system.prop:11`.
7. **H1:** Fix uninitialized `wpa_s` guard for `ap0` in `mediatek_driver_cmd_nl80211.c:130-187`.
8. **M1–M6 & L1–L6:** Remove dead props/overlays (`ro.display.colorfade`, `storage_list.xml`, `wifi_hal`), fix `mediatek.wlan.chip` typo, update `bt_stack.conf` Oreo trace keys, review `ro.build.fingerprint` and `wpa_supplicant.conf` P2P flags.
