# Fire 7 2017 (`austin`) — HAL / Graphics / Audio / Camera / Media-OMX / DRM / Sensors / Lights / Power / Keymaster Audit (LineageOS 15.1)

- **Scope**: Read-only cross-check of built LOS 15.1 outputs (`/home/fire7/los15/src/out/target/product/austin/system/`), device trees (`device/amazon/mt8127-common/`, `device/amazon/austin/`), LOS 15.1 framework/HAL sources, kernel board files, and extracted stock Fire OS `55.6.5.9` (`extracted/system_configs/`, `analysis/stock_blobs.txt`).
- **Build Target**: `lineage_austin-userdebug` (`OPM7.181205.001`, Android 8.1.0, `ro.treble.enabled=false`, non-Treble 32-bit ARMv7).
- **Hard-rule compliance**: Zero modifications made to `device/`, `~/los15/src/`, `extracted/`, or the desktop `.bin`. Zero external downloads.

---

## Executive Summary of Findings

| Severity | Count | Key Issues |
|---|---|---|
| **CRITICAL** | 4 | (1) `mediacodec.policy` overwrites AOSP's 70-line base seccomp policy → `media.omx@1.0-service` will SIGSYS-crash immediately; (2) `mt8127-common/system.prop` is completely excluded from `system/build.prop` (`ro.display.colorfade=false`, `ro.opengles.version`, `wifi.interface`, `ro.usb.*`, `drm.service.enabled`, `aio_compat`, `disable_rescue`, `ro.radio.noril` all missing); (3) `android.hardware.wifi.supplicant@1.0` declared & binary built, but **no `.rc` file defines `service wpa_supplicant`**; (4) `android.hardware.graphics.composer@2.1-service` runs concurrently with `SurfaceFlinger_hwc1` (`TARGET_USES_HWC2 := false`), double-opening `hwcomposer.mt8127.so` (HWC 1.3). |
| **HIGH** | 4 | (1) `/vendor/etc/audio_effects.conf` shadows `/system/etc/audio_effects.conf`, uses nonexistent `/system/lib/soundfx/*.so` paths, and loads nonexistent `libaudiofx.so`; (2) `android.hardware.cas@1.0-service` installed & launched by `init`, but undeclared in `vendor/manifest.xml`; (3) `keystore.mt8127.so` is Keymaster **0.3** (MTEE) — if TA open fails, `keymaster@3.0-impl` returns `nullptr` rather than falling back to pure SW; (4) `libplayreadydrmplugin.so` in `vendor/lib/mediadrm/` links `libandroid_runtime.so` and `libtz_uree.so`, risky under `android.hardware.drm@1.0-service`. |
| **MEDIUM** | 5 | (1) `liblights/lights.c` writes nonexistent `button-backlight`, uses one shared `already_warned` flag, and fakes timed blink with brightness `128`; (2) `configs/media_codecs.xml` diverges from stock on `OMX.MTK.VIDEO.DECODER.VPX` and `HEVC.secure` limits; (3) `audio_policy_configuration.xml` carries stale MT8135/phone devices (`Earpiece`, `FM Tuner`); (4) `TARGET_LD_SHIM_LIBS` attaches shims globally to `libbinder.so`, `libcutils.so`, and `liblog.so`; (5) `system/manifest.xml` declares `composer@2.1/vr` without `/system/bin/vr_hwc`. |
| **LOW** | 4 | (1) `audioserver.rc` restarts nonexistent `audio-hal-2-0`; (2) `media_codecs_performance.xml` lacks stock baseline and omits `VPX`/`HEVC`/`ENCODER.H263`; (3) `vibrator.default.so`, `local_time.default.so`, `thermalserviced` are inherited unused from base makefiles; (4) `audio_policy_configuration.xml` declares `halVersion="3.0"` (matches stock) while `audio.primary.mt8127.so` exposes `module_api_version=0x0001`. |

---

## 1. Complete VINTF Manifest vs Installed HAL Audit

> Note: `system/etc/vintf/` and `system/vendor/etc/vintf/` do not exist (expected for non-Treble Oreo 8.1). Active files are `/system/manifest.xml` (framework), `/system/vendor/manifest.xml` (device, copied from `device/amazon/mt8127-common/manifest.xml` with `<sepolicy><version>27.0</version></sepolicy>` appended), and `/system/vendor/compatibility_matrix.xml`.

### 1.1 Device Manifest (`system/vendor/manifest.xml` / `device/amazon/mt8127-common/manifest.xml`)

All 14 `vendor/lib/hw/android.*.so` libraries export the expected `HIDL_FETCH_*` symbol and have **0 missing ELF `NEEDED` libraries**.

| HAL (`fqname`) | Version | Transport / Arch | Installed Impl / Service | Backing Legacy Module | Status |
|---|---|---|---|---|---|
| `android.hardware.audio::IDevicesFactory/default` | `2.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.audio@2.0-impl.so` (`HIDL_FETCH_IDevicesFactory`) | `lib/hw/audio.primary.mt8127.so` + `vendor/lib/hw/audio.{r_submix,usb,primary.default}.so` + `lib/hw/audio.a2dp.default.so` | **PASS** (see §3 for `audio_effects.conf` & `NvRAMAgent`) |
| `android.hardware.audio.effect::IEffectsFactory/default` | `2.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.audio.effect@2.0-impl.so` (`HIDL_FETCH_IEffectsFactory`) | `vendor/lib/soundfx/*.so` (7 libs) | **HIGH** — shadowed by broken `vendor/etc/audio_effects.conf` (§3) |
| `android.hardware.bluetooth::IBluetoothHci/default` | `1.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.bluetooth@1.0-impl.so` (`HIDL_FETCH_IBluetoothHci`) | `lib/libbt-vendor.so` (`BLUETOOTH_VENDOR_LIB_INTERFACE`) → `lib/libbluetooth_mtk.so` | **PASS** (non-Treble allows `dlopen("libbt-vendor.so")` from `/system/lib/`) |
| `android.hardware.camera.provider::ICameraProvider/legacy/0` | `2.4` | `passthrough` `32` | `vendor/lib/hw/android.hardware.camera.provider@2.4-impl.so` (`HIDL_FETCH_ICameraProvider`) | `vendor/lib/camera.device@1.0-impl.so` + `lib/hw/camera.mt8127.so` | **PASS** (see §5 for HAL1 integration & shim risk) |
| `android.hardware.configstore::ISurfaceFlingerConfigs/default` | `1.0` | `hwbinder` | `vendor/bin/hw/android.hardware.configstore@1.0-service` + `.rc` (`hal_configstore_default_exec`) | built-in | **PASS** |
| `android.hardware.drm::{ICryptoFactory,IDrmFactory}/default` | `1.0` | `hwbinder` | `vendor/bin/hw/android.hardware.drm@1.0-service` + `.rc` + `vendor/lib/hw/android.hardware.drm@1.0-impl.so` | `vendor/lib/mediadrm/{libdrmclearkeyplugin,libplayreadydrmplugin,libwvdrmengine}.so` | **HIGH** — PlayReady plugin links `libandroid_runtime.so` (§5) |
| `android.hardware.graphics.allocator::IAllocator/default` | `2.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.graphics.allocator@2.0-impl.so` (`HIDL_FETCH_IAllocator`) | `lib/hw/gralloc.mt8127.so` (gralloc0) | **PASS** |
| `android.hardware.graphics.composer::IComposer/default` | `2.1` | `hwbinder` | `vendor/bin/hw/android.hardware.graphics.composer@2.1-service` + `.rc` + `vendor/lib/hw/android.hardware.graphics.composer@2.1-impl.so` | `lib/hw/hwcomposer.mt8127.so` (HWC **1.3** `0x01030001`) | **CRITICAL** — conflicts with `TARGET_USES_HWC2 := false` (§1.3) |
| `android.hardware.graphics.mapper::IMapper/default` | `2.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.graphics.mapper@2.0-impl.so` (`HIDL_FETCH_IMapper`) | `lib/hw/gralloc.mt8127.so` | **PASS** |
| `android.hardware.keymaster::IKeymasterDevice/default` | `3.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.keymaster@3.0-impl.so` (`HIDL_FETCH_IKeymasterDevice`) | `lib/hw/keystore.mt8127.so` (Keymaster **0.3**) | **HIGH** — no SW fallback if MTEE TA open fails (§5) |
| `android.hardware.light::ILight/default` | `2.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.light@2.0-impl.so` (`HIDL_FETCH_ILight`) | `lib/hw/lights.mt8127.so` (`module_api_version=0x0001`) | **MEDIUM** — sysfs / blink bugs (§2) |
| `android.hardware.media.omx::{IOmx,IOmxStore}/default` | `1.0` | `hwbinder` | `vendor/bin/hw/android.hardware.media.omx@1.0-service` + `.rc` (`mediacodec_exec`) | `lib/libstagefrighthw.so` + `lib/libMtkOmx*.so` | **CRITICAL** — `mediacodec.policy` overwrites base seccomp policy (§4) |
| `android.hardware.memtrack::IMemtrack/default` | `1.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.memtrack@1.0-impl.so` (`HIDL_FETCH_IMemtrack`) | `lib/hw/memtrack.mt8127.so` (`module_api_version=0x0001`) | **PASS** |
| `android.hardware.power::IPower/default` | `1.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.power@1.0-impl.so` (`HIDL_FETCH_IPower`) | `vendor/lib/hw/power.default.so` (`module_api_version=0x0002`, stub) | **PASS** (no `power.mt8127.so` exists; stub only) |
| `android.hardware.renderscript::IDevice/default` | `1.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.renderscript@1.0-impl.so` (`same_process_hal_file`) | `lib/libRS*.so` (7 libs) | **PASS** |
| `android.hardware.sensors::ISensors/default` | `1.0` | `passthrough` `32` | `vendor/lib/hw/android.hardware.sensors@1.0-impl.so` (`HIDL_FETCH_ISensors`) | `lib/hw/sensors.mt8127.so` (`module_api_version=0x0001`) | **PASS** |
| `android.hardware.wifi::IWifi/default` | `1.0` | `hwbinder` | `vendor/bin/hw/android.hardware.wifi@1.0-service` + `.rc` (`hal_wifi_default_exec`) | `libwifi-hal-mt66xx` / `/dev/wmtWifi` | **PASS** (LOS 15.1 tree uses `wifi@1.0`, not `1.1`) |
| `android.hardware.wifi.supplicant::ISupplicant/default` | `1.0` | `hwbinder` | `vendor/bin/hw/wpa_supplicant` (`hal_wifi_supplicant_default_exec`) | **NO `.rc` SERVICE!** | **CRITICAL** — missing `service wpa_supplicant` (§1.3) |

### 1.2 Installed But Undeclared / Orphaned HALs

- **`vendor/bin/hw/android.hardware.cas@1.0-service`** + `vendor/etc/init/android.hardware.cas@1.0-service.rc` (**HIGH**): Pulled unconditionally by `build/make/target/product/base.mk:141`. Runs in `class hal` while `device/amazon/mt8127-common/manifest.xml:8` explicitly claims no CAS HAL exists and omits `android.hardware.cas@1.0`.
- **`system/manifest.xml:29-37` (`android.hardware.graphics.composer@2.1/vr`)** (**MEDIUM**): Default framework manifest entry; `/system/bin/vr_hwc` is not installed.
- **`vendor/lib/hw/vibrator.default.so`**, **`vendor/lib/hw/local_time.default.so`**, **`system/bin/thermalserviced`** (**LOW**): Inherited from `build/target/product/generic_no_telephony.mk:50-52` / base products.
- **`lib/hw/thermal.mt8127.so`**, **`lib/hw/amzn_dha.mt8127.so`**, **`lib/hw/amzn_drmprov.mt8127.so`** (**INFO**): Amazon Lab126 proprietary HAL modules (non-AOSP interfaces), correctly NOT wrapped in HIDL.
- **`lib/hw/keystore.default.so`**, **`vendor/lib/hw/gralloc.default.so`**, **`vendor/lib/hw/audio.primary.default.so`**, **`vendor/lib/hw/audio_policy.stub.so`** (**INFO**): Unused fallback modules.
- **`system/etc/init/audioserver.rc:8`** (**LOW**): `onrestart restart audio-hal-2-0` references a nonexistent service because `audio@2.0` is passthrough.

---

## 2. CRITICAL Findings (Fix Before Boot / Testing)

### [CRITICAL-1] `mediacodec.policy` overwrites AOSP's 70-line base seccomp policy
- **Locations**:
  - `device/amazon/mt8127-common/mt8127.mk:86`:
    `$(DEVICE_COMMON)/seccomp/mediacodec-seccomp.policy:system/etc/seccomp_policy/mediacodec.policy`
  - `frameworks/av/services/mediacodec/main_codecservice.cpp:41-44,55`:
    `kSystemSeccompPolicyPath = "/system/etc/seccomp_policy/mediacodec.policy"`
    `kVendorSeccompPolicyPath = "/vendor/etc/seccomp_policy/mediacodec.policy"`
  - `frameworks/av/services/minijail/minijail.cpp:56-76`: reads base policy, then **appends** additional vendor policy.
- **Evidence**:
  - Built `/system/etc/seccomp_policy/mediacodec.policy` is only `488 B` (22 lines, starting with `sched_getscheduler: 1`), completely overwriting `frameworks/av/services/mediacodec/seccomp_policy/mediacodec-arm.policy` (70 lines including `futex`, `ioctl`, `write`, `read`, `close`, `mmap2`, `mremap`, `munmap`, `mprotect`, `prctl`, `clock_gettime`, etc.).
  - `/system/vendor/etc/seccomp_policy/` does not exist.
- **Impact**: `android.hardware.media.omx@1.0-service` will immediately terminate with `SIGSYS` inside minijail when starting or opening any codec.
- **Fix**: Change `mt8127.mk:86` to install the device extension into vendor:
  ```makefile
  $(DEVICE_COMMON)/seccomp/mediacodec-seccomp.policy:system/vendor/etc/seccomp_policy/mediacodec.policy
  ```
  (Allowing `frameworks/av/services/mediacodec/Android.mk:50-58` to install the base 70-line ARM policy at `system/etc/seccomp_policy/mediacodec.policy`.)

### [CRITICAL-2] `device/amazon/mt8127-common/system.prop` is completely ignored by the build
- **Locations**:
  - `build/make/core/Makefile:253-256`: only loads `$(TARGET_SYSTEM_PROP)` if defined, otherwise `$(wildcard $(TARGET_DEVICE_DIR)/system.prop)` (which is `device/amazon/austin/system.prop` only).
  - Neither `austin/BoardConfig.mk` nor `mt8127-common/BoardConfigCommon.mk` sets `TARGET_SYSTEM_PROP`.
- **Evidence**:
  - `out/target/product/austin/system/build.prop:44-60` includes **only** `device/amazon/austin/system.prop`.
  - Confirmed absent from `system/build.prop`, `root/default.prop`, and `system/vendor/build.prop`:
    - `ro.display.colorfade=false` (Mali-450 `r4p0` crashes `system_server` on GL ColorFade screen-off!)
    - `ro.opengles.version=131072` (GLES 2.0)
    - `drm.service.enabled=true`
    - `wifi.interface=wlan0`, `wifi.direct.interface=p2p0`, `wifi.tethering.interface=ap0`, `ro.mediatek.wlan.*`
    - `ro.usb.vid`, `ro.usb.pid.*` (referenced by `init.mt8127.usb.rc:6,19,30,40,51,61` and `init.recovery.mt8127.rc:13`; Oreo `init` skips writes with undefined properties!)
    - `sys.usb.ffs.aio_compat=true`, `persist.adb.nonblocking_ffs=0` (kernel 3.10 FunctionFS lacks AIO!)
    - `ro.mediatek.platform=MT8127`, `mtk_in_house_tee_support=true`
    - `ro.radio.noril=1`, `ro.carrier=wifi-only` (`system/build.prop:64` instead has `ro.carrier=unknown`!)
    - `persist.sys.disable_rescue=true`
  - Note: `ro.smartvolume.config=/system/vendor/smartvolume/austin/` IS in `austin/system.prop`, so it DID reach `system/build.prop:55`.
- **Impact**: Severe multi-subsystem breakage (Mali `r4p0` crash on screen off, broken USB gadget/ADB, missing Wi-Fi interface props, disabled DRM service, no RescueParty guard).
- **Fix**: Set in `device/amazon/austin/BoardConfig.mk` (or `BoardConfigCommon.mk`):
  ```makefile
  TARGET_SYSTEM_PROP := \
      device/amazon/mt8127-common/system.prop \
      device/amazon/austin/system.prop
  ```

### [CRITICAL-3] `android.hardware.wifi.supplicant@1.0` has NO `service wpa_supplicant` in any `.rc` file
- **Locations**:
  - `device/amazon/mt8127-common/manifest.xml:173-181` (`vendor/manifest.xml:163-171`) declares `android.hardware.wifi.supplicant@1.0::ISupplicant/default`.
  - Binary exists at `out/target/product/austin/system/vendor/bin/hw/wpa_supplicant` (labeled `hal_wifi_supplicant_default_exec` in `nonplat_file_contexts:3`).
  - `frameworks/opt/net/wifi/libwifi_system/supplicant_manager.cpp:40,171` executes `property_set("ctl.start", "wpa_supplicant")`.
- **Evidence**:
  - `grep -rn 'wpa_supplicant'` across `out/target/product/austin/system/etc/init/`, `system/vendor/etc/init/`, and `root/` returns zero `service wpa_supplicant` definitions (`external/wpa_supplicant_8/` only ships `hostapd/hostapd.android.rc`).
- **Impact**: Wi-Fi cannot connect; `SupplicantManager::StartSupplicant()` fails with init service-not-found.
- **Fix**: Add `service wpa_supplicant` to `device/amazon/mt8127-common/rootdir/init.mt8127.rc` (matching LOS 15.1 Oreo syntax, `-O/data/misc/wifi/sockets -puse_p2p_group_interface=1p2p_device=1 -g@android:wpa_wlan0`, `interface android.hardware.wifi.supplicant@1.0::ISupplicant default`, `socket wpa_wlan0 dgram 660 wifi wifi`, `user wifi`, `group wifi inet keystore`, `disabled`, `oneshot`).

### [CRITICAL-4] `android.hardware.graphics.composer@2.1-service` conflicts with `TARGET_USES_HWC2 := false`
- **Locations**:
  - `device/amazon/mt8127-common/BoardConfigCommon.mk:109`: `TARGET_USES_HWC2 := false`
  - `device/amazon/mt8127-common/mt8127.mk:129-130`: installs `android.hardware.graphics.composer@2.1-impl` and `android.hardware.graphics.composer@2.1-service`
  - `device/amazon/mt8127-common/manifest.xml:79-87` (`vendor/manifest.xml:69-77`): declares `graphics.composer@2.1/default`
  - `system/vendor/etc/init/android.hardware.graphics.composer@2.1-service.rc`: `class hal animation`
  - `system/etc/init/surfaceflinger.rc`: `class core animation`
- **Evidence**:
  - `frameworks/native/services/surfaceflinger/Android.mk:52-60` compiled **`SurfaceFlinger_hwc1.cpp` + `DisplayHardware/HWComposer_hwc1.cpp`** (verified by `!mHwc || !hwcHasApiVersion(mHwc, HWC_DEVICE_API_VERSION_1_1)` string in `libsurfaceflinger.so`).
  - `hwcomposer.mt8127.so` literal pool at `0x9a8c` is `tag=0x48574454 ('TDWH')`, `device.common.version=0x01030001` (`HWC_DEVICE_API_VERSION_1_3`).
  - Both `surfaceflinger` (directly via `hw_get_module`) and `composer@2.1-service` (`Hwc.cpp:750`, wrapping via `HWC2On1Adapter`) open `hwcomposer.mt8127.so` simultaneously in `class animation`, spawning duplicate `HWCMediator` / `UEventThreadHWC` instances competing for MT8127 display/M4U/ION devices.
- **Impact**: Display corruption, race conditions, or hang/crash during boot.
- **Fix**: Choose one path explicitly:
  - **Recommended (HWC1 direct, matches `TARGET_USES_HWC2 := false`)**: Remove `android.hardware.graphics.composer@2.1-impl` and `android.hardware.graphics.composer@2.1-service` from `mt8127.mk:129-130`, and remove `android.hardware.graphics.composer` from `device/amazon/mt8127-common/manifest.xml:79-87`.
  - **Alternative (HWC2On1Adapter)**: Set `TARGET_USES_HWC2 := true` in `BoardConfigCommon.mk:109` and thoroughly test Mali-450 `r4p0` + HWC 1.3 through `HWC2On1Adapter`.

---

## 3. HIGH Findings

### [HIGH-1] `/vendor/etc/audio_effects.conf` shadows AOSP config with broken `/system/lib/soundfx/` paths and missing `libaudiofx.so`
- **Locations**:
  - `device/amazon/mt8127-common/mt8127.mk:68-69`: copies `configs/audio_effects.conf` to both `system/etc/audio_effects.conf` and `system/vendor/etc/audio_effects.conf`.
  - `frameworks/av/media/libeffects/factory/EffectsConfigLoader.c:50-53`: loads `/vendor/etc/audio_effects.conf` **first** and ignores `/system/etc/audio_effects.conf` if `/vendor/etc/audio_effects.conf` exists.
  - `device/amazon/mt8127-common/configs/audio_effects.conf:40-58,150-154`.
- **Evidence**:
  - `/system/lib/soundfx/` **does not exist**; all 7 built soundfx `.so` files live in `/system/vendor/lib/soundfx/`.
  - `configs/audio_effects.conf` points `bundle`, `reverb`, `visualizer`, `downmix`, `loudness_enhancer` to `/system/lib/soundfx/*.so`.
  - Lines 54-58 and 150-154 (`COMMON_SPEECH_MIDDLEWARE`) load `/system/lib/soundfx/libaudiofx.so` (`audiocapture`), which does **not** exist anywhere in the built image. (Stock `55.6.5.9` `etc/audio_effects.conf:60-64` had Dolby `libswdap.so` instead, also absent.)
  - Note: built `system/etc/audio_effects.conf` (later overwritten by AOSP build) already uses the correct `/vendor/lib/soundfx/*.so` paths.
- **Impact**: Every audio effect (`bassboost`, `virtualizer`, `equalizer`, `volume`, `reverb`, `visualizer`, `downmix`, `loudness_enhancer`, `audiocapture`) fails to load in `audioserver`.
- **Fix**: Remove the `PRODUCT_COPY_FILES` entries for `configs/audio_effects.conf` in `mt8127.mk:68-69` (or fix all paths to `/vendor/lib/soundfx/*.so` and delete the nonexistent `audiofx`/`audiocapture` blocks).

### [HIGH-2] `android.hardware.cas@1.0-service` installed and started without manifest entry
- **Locations**: `build/make/target/product/base.mk:141`; `out/target/product/austin/system/vendor/bin/hw/android.hardware.cas@1.0-service`; `vendor/etc/init/android.hardware.cas@1.0-service.rc`; `device/amazon/mt8127-common/manifest.xml:8`.
- **Impact**: Undeclared HAL service starts in `class hal`, violating VINTF consistency and wasting RAM on a 1 GB device.
- **Fix**: Either add `android.hardware.cas@1.0::IMediaCasService/default` (`hwbinder`) to `device/amazon/mt8127-common/manifest.xml` (if desired) or suppress/override the service if keeping it disabled.

### [HIGH-3] `keystore.mt8127.so` is Keymaster 0.3 (MTEE) — failure to open TA returns `nullptr`
- **Locations**: `out/target/product/austin/system/lib/hw/keystore.mt8127.so`; `hardware/interfaces/keymaster/3.0/default/KeymasterDevice.cpp:64-96,176,376-399`.
- **Evidence**:
  - `keystore.mt8127.so` header: `tag='TMWH'`, `module_api_version=0x0003` (`KEYMASTER_MODULE_API_VERSION_0_3`), `hal_api_version=0x0100`. Exports KM0 symbols (`generate_keypair`, `import_keypair`, `get_keypair_public`, `sign_data`, `verify_data`) and links `libtz_uree.so` / `liburee_meta_drmkeyinstall_v2.so`.
  - `KeymasterDevice.cpp:64-88` supports wrapping KM0 via `SoftKeymasterDevice::SetHardwareDevice(km0_device)` (or SW-only if `KEYMASTER_SOFTWARE_ONLY` is set). However, if `keymaster0_open()` fails at runtime (e.g., MTEE/TEE session error `"fail to open keymaster ta session"`), line 333 jumps to `err:` and `HIDL_FETCH_IKeymasterDevice("default")` returns `nullptr` — there is no fallback to `softwareonly`.
- **Impact**: Keystore/lockscreen credential/encryption failures if MTEE TA fails to open under Oreo 8.1.
- **Fix**: Verify `keystore.mt8127.so` TA open succeeds on boot; if not, test `android.hardware.keymaster@3.0-impl` falling back to `SoftwareOnlyHidlKeymasterContext` (or omit `keystore.mt8127.so` during bring-up).

### [HIGH-4] `libplayreadydrmplugin.so` links `libandroid_runtime.so` and `libtz_uree.so`
- **Locations**: `out/target/product/austin/system/vendor/lib/mediadrm/libplayreadydrmplugin.so`; `hardware/interfaces/drm/1.0/default/LegacyPluginPath.cpp:31`.
- **Evidence**: `android.hardware.drm@1.0-impl.so` `dlopen()`s all plugins in `/vendor/lib/mediadrm/` (`libdrmclearkeyplugin.so`, `libplayreadydrmplugin.so`, `libwvdrmengine.so` 5.5 MB). All three export `createDrmFactory` and `createCryptoFactory` with 0 missing ELF deps. However, `libplayreadydrmplugin.so` links `libandroid_runtime.so` + `libtz_uree.so` + `libstlport.so`, which is risky inside the headless `android.hardware.drm@1.0-service` (`user media`) process.
- **Fix**: Test `drm@1.0-service` startup; if `libplayreadydrmplugin.so` aborts on `dlopen`/init, drop it from `proprietary-files.txt` (keeping `libdrmclearkeyplugin.so` and Widevine L3 `libwvdrmengine.so`).

---

## 4. Audio, `libsmartvolume`, and `/dev/binder` vs `/dev/vndbinder` Check

- **`audio@2.0` Binder domain — PASS**: `android.hardware.audio@2.0` is declared `passthrough arch="32"` (`manifest.xml:12-20`), so `audio.primary.mt8127.so` runs **inside `audioserver`**. `frameworks/av/media/audioserver/main_audioserver.cpp:62,131` calls `ProcessState::self()` (**`/dev/binder`**, NOT `/dev/vndbinder`). Therefore `lib/libaudiocustparam.so` can reach `NvRAMAgent` (`bin/nvram_agent_binder` on `/dev/binder`). *(Do NOT convert `audio@2.0` to binderized hwbinder without ensuring `NvRAMAgent` compatibility — a binderized `audio@2.0-service` uses `/dev/vndbinder` and would break `libaudiocustparam.so`.)*
- **`libsmartvolume.so` — PASS**: Present in `system/lib/libsmartvolume.so` (0 missing deps). All 13 calibration CSVs exist under `system/vendor/smartvolume/austin/` (including stock's `dgtl_dock_headeset.csv` typo matching `libsmartvolume.so`'s hardcoded string!). `ro.smartvolume.config=/system/vendor/smartvolume/austin/` IS present in `system/build.prop:55`.
- **`audio_policy_configuration.xml` — MEDIUM/LOW**:
  - `a2dp_audio_policy_configuration.xml`, `usb_audio_policy_configuration.xml`, `r_submix_audio_policy_configuration.xml`, `audio_policy_volumes.xml`, and `default_volume_tables.xml` all exist in `system/etc/` (`xi:include` targets valid).
  - Contains `Earpiece` and `FM Tuner` (`audio_policy_configuration.xml:29-32,75-78`) inherited from stock `vendor/etc/audio_policy.conf` (labeled `MT8135 common`). Clean up if causing unused routing entries.
  - `halVersion="3.0"` (`audio_policy_configuration.xml:11`) matches stock `vendor/etc/audio_policy.conf:32` (`audio_hal_version 3.0`), while `audio.primary.mt8127.so` reports `module_api_version=0x0001`. Verify `device->common.version` at runtime.

---

## 5. `liblights/lights.c` vs Kernel & Stock (`MEDIUM`)

- Compiled kernel board directory is `obj/KERNEL_OBJ/arch/arm/mach-mt8127/ford/`. LED definitions in `kernel/amazon/mt8127-common/arch/arm/mach-mt8127/ford/leds/mt65xx/cust_leds.c:115-121`:
  - `lcd-backlight`: `MT65XX_LED_MODE_CUST_BLS_PWM` (`disp_bls_set_backlight`) — matches `lights.c:41` and `TW_BRIGHTNESS_PATH`.
  - `button-backlight`: `MT65XX_LED_MODE_NONE` — **no capacitive buttons**, yet `lights.c:42,88-96,169-170` exposes `LIGHT_ID_BUTTONS` and tries to open `/sys/class/leds/button-backlight/brightness`.
  - `red`/`green`/`blue`: `MT65XX_LED_MODE_PMIC` (`ISINK2`/`ISINK1`/`ISINK0`) — verify physically on `austin` whether RGB LEDs are populated.
- **Bug (`lights.c:51`)**: `static int already_warned = 0;` is shared across all 5 sysfs paths, so one failure on a missing node (`button-backlight`) suppresses error logging for `lcd-backlight`.
- **Bug (`lights.c:108`)**: `val = (onMS > 0 && offMS > 0) ? 128 : 255;` does not blink the LED — it writes steady brightness `128`.
- **Fix**: Remove `LIGHT_ID_BUTTONS` (or guard against `ENOENT`), make warning state per-path, and either drop blink or wire `trigger=timer`/`delay_on`/`delay_off` if the driver supports it.

---

## 6. Media Codecs / OMX / Profiles / EGL / Mali

- **`mtk_omx_core.cfg` — PASS**: Cleaned dead audio entries vs stock; all 13 active components map to existing libs in `system/lib/` (`libMtkOmxVdec.so`, `libMtkOmxVenc.so`, `libMtkOmxAIVPlayer.so`, `libMtkOmxMp3Dec.so`, plus `libMtkOmxCore.so` and `libstagefrighthw.so`). Zero missing ELF `NEEDED` deps, zero `DT_TEXTREL`.
- **`media_codecs.xml` — MEDIUM**:
  - Adds `OMX.MTK.VIDEO.DECODER.VPX` (`video/x-vnd.on2.vp8`), absent from stock `etc/media_codecs.xml` (though the symbol string `OMX.MTK.VIDEO.DECODER.VPX` exists in `libMtkOmxVdec.so` and `mtk_omx_core.cfg`). Verify stability vs Google SW VP8 decoder.
  - Adds `<Limit name="size" min="129x65" max="1920x1088" />` to `OMX.MTK.VIDEO.DECODER.HEVC.secure` (omitted in stock).
  - Includes `media_codecs_google_audio.xml`, `media_codecs_google_telephony.xml`, `media_codecs_google_video.xml` (all present).
- **`media_codecs_performance.xml` — LOW**: No stock counterpart; includes TODO for CTS re-measurement and omits `VPX`, `HEVC`, and `ENCODER.H263`.
- **`media_profiles.xml` & `media_profiles_V1_0.xml` — PASS**: Both (`17,160 B`) are byte-identical to stock `55.6.5.9`.
- **EGL / Mali `r4p0` — PASS (pending CRITICAL-2 fix)**: `system/lib/egl/egl.cfg` (`0 0 android\n0 1 mali\n`) matches stock. `lib/egl/lib{EGL,GLESv1_CM,GLESv2}_mali.so`, `lib/libMali.so` (`1.4 Linux-r4p0-00rel0`), and `lib/libmtk_mali_user.so` are all present with 0 missing ELF deps. Requires `ro.display.colorfade=false` from **CRITICAL-2**.

---

## 7. Camera, Sensors, Memtrack, Thermal, Shims

- **Camera HAL1 — PASS (with runtime shim risk)**:
  - `TARGET_HAS_LEGACY_CAMERA_HAL1 := true` integrates `CameraService` into `mediaserver` (`frameworks/av/camera/cameraserver/Android.mk:17`, `frameworks/av/media/mediaserver/main_mediaserver.cpp:54`), so absent `/system/bin/cameraserver` and `cameraserver.rc` are **expected**.
  - `TARGET_NEEDS_LEGACY_CAMERA_HAL1_DYN_NATIVE_HANDLE := true` is actively consumed in `frameworks/av/media/libstagefright/omx/Android.mk:85` (`OMXNodeInstance.cpp:1084`).
  - `lib/hw/camera.mt8127.so`, `lib/libcam.paramsmgr.so`, `lib/libcameracustom.so`, `vendor/lib/camera.device@1.0-impl.so`, and `vendor/lib/hw/android.hardware.camera.provider@2.4-impl.so` exist with 0 missing ELF deps. Monitor `libshim_libcamera.so` `std::string` ABI at runtime.
- **Sensors — PASS**: `lib/hw/sensors.mt8127.so` (`module_api_version=0x0001`, `hal_api_version=0x0000`, 0 missing deps) wrapped by `sensors@1.0-impl.so`.
- **Memtrack — PASS**: `lib/hw/memtrack.mt8127.so` (`module_api_version=0x0001`, `hal_api_version=0x0100`, 0 missing deps; exports `mali_memtrack_get_memory` / `mtk_memtrack_get_memory`) wrapped by `memtrack@1.0-impl.so`.
- **Thermal — INFO**: `lib/hw/thermal.mt8127.so` is an Amazon Lab126 proprietary module (`set_callback`, `set_policy`, `get_data` — **not** AOSP `thermal.h`), correctly left unwrapped by HIDL. `etc/.tp/thermal*.conf` match stock.
- **Shims (`TARGET_LD_SHIM_LIBS`) — MEDIUM**: Confirmed embedded in built `system/bin/linker`. However, `BoardConfigCommon.mk:143,147-148` attaches shims directly to `/system/lib/libbinder.so`, `/system/lib/libcutils.so`, and `/system/lib/liblog.so`, affecting every process system-wide. Prefer scoping shims strictly to the specific legacy proprietary `.so` consumers once missing symbols are confirmed at runtime.
