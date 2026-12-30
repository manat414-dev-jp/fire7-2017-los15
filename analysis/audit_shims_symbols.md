# Fire 7 2017 (`austin`) LineageOS 15.1 — ABI Shims & Dynamic Linker Symbol Audit

- **Scope**: Read-only automated ELF dynamic-symbol resolution audit of all **160** proprietary files (**136 ELFs**, **24 non-ELFs**) in `/home/fire7/los15/src/vendor/amazon/{mt8127-common,austin}/proprietary/` against **739** built ELFs in `/home/fire7/los15/src/out/target/product/austin/system/`.
- **Toolchain**: `arm-linux-androideabi-readelf`, `arm-linux-androideabi-objdump`, `arm-linux-androideabi-c++filt` (GCC 4.9 prebuilt).
- **Visibility rule**: Exported symbols include both `STV_DEFAULT` and `STV_PROTECTED` (`STB_GLOBAL` / `STB_WEAK`), matching Android 8.1 bionic linker semantics.

---

## Executive Summary

| Metric | Count | Status |
|---|---:|---|
| Proprietary files scanned (`mt8127-common` + `austin`) | 160 (136 ELF, 24 non-ELF) | All 160 installed byte-identical in `out/.../system/` |
| System ELFs indexed (incl. `lib`, `vendor/lib`, `hw`, `egl`, `drm`, `mediadrm`, `soundfx`, `bin`, `xbin`) | 739 | Complete |
| Direct missing `DT_NEEDED` (proprietary & system) | **0** | PASS |
| Transitive missing `DT_NEEDED` (proprietary & system) | **0** | PASS |
| Subdir `DT_NEEDED` fallbacks (`hw`/`egl`/`drm`/`mediadrm`) | **0** | PASS |
| Proprietary ELFs with unresolved `STB_GLOBAL` symbols | **28** (69 unique / 124 total pairs) | **CRITICAL** |
| Proprietary ELFs with unresolved `STB_WEAK` symbols | **1** (`libaed.so`: `__cxa_type_match`) | LOW (non-fatal) |
| `DT_TEXTREL` / `DF_TEXTREL` (proprietary & all 739 system ELFs) | **0** | PASS |
| `DT_RPATH` / `DT_RUNPATH` (all 739 system ELFs) | **0** | PASS |
| `DT_SONAME` mismatches (all 739 system ELFs) | **0** | PASS |
| Duplicate GLOBAL symbols involving `libshim_*.so` | **1** (`IInterface::asBinder()`) | **CRITICAL** |
| Duplicate GLOBAL symbols involving proprietary libs | **2,425** (1,486 `libcrypto`/`libWVStreamControlAPI_L3`) | MEDIUM–HIGH |
| Non-proprietary ELFs with direct `DT_NEEDED` on proprietary libs | **0** | PASS |

> **Bottom line**: Zero `DT_NEEDED` entries are missing and zero `DT_TEXTREL` exist, **but the ROM will NOT boot/link cleanly on real hardware as-is** due to:
> 1. Missing `android_atomic_*` symbols from `libcutils.so` affecting **15+ core blobs including `libMali.so`, `hwcomposer.mt8127.so`, `audio.primary.mt8127.so`, `libgralloc_extra.so`, `libvcodecdrv.so`, `libMtkOmxVenc.so`, `libMtkOmxAIVPlayer.so`, and the entire camera stack**.
> 2. `libshim_libbinder.so` **hijacking** real `libbinder.so`'s `IInterface::asBinder()` with a broken stub that leaves `sret` uninitialized (affects `libaal.so`, `libasp.so`, `libgui_ext.so`, `libnvramagentclient.so`).
> 3. `TARGET_LD_SHIM_LIBS` syntax bug (`:`) silently dropping `libshim_gui.so` in `bionic/linker`.
> 4. `libcam.utils.sensorlistener.so` missing **6 `libsensor.so` symbols** and calling broken no-op `SensorManager` stubs (plus a **36-byte vs >=68-byte** `sizeof(SensorManager)` heap-overflow hazard).
> 5. Additional linker-fatal missing symbols in `libshowlogo.so` (5, used by `kpoc_charger`), `libaal.so` (3, used by `aal`), `libgui_ext.so` (4, used by `libMtkOmxVdec.so`), `libasp.so` (2, used by `audio.primary.mt8127.so`), `amzn_dha_tool` (3), `amzn_dha_hmac` (2), `libwvdrmengine.so` (2), and `libMtkOmxAIVPlayer.so` (47).

---

## 1. Missing `DT_NEEDED` Libraries

- **Direct missing `DT_NEEDED`**: `0` across all 136 proprietary ELFs and all 739 system ELFs.
- **Transitive missing `DT_NEEDED`**: `0`.
- **Subdir fallback `DT_NEEDED`**: `0` (all `DT_NEEDED` libraries resolve directly in `/system/lib` or `/system/vendor/lib`, matching `ld.config.txt`).
- **Installed integrity**: All 136 proprietary ELFs exist in `out/target/product/austin/system/` and are byte-identical to `vendor/amazon/{mt8127-common,austin}/proprietary/`.
- **Indirect dependency gap (runtime symbol lookup)**: `/system/lib/libcam.utils.sensorlistener.so` does **not** list `libsensor.so` in `DT_NEEDED` (in Android 5.1 sensors lived in `libgui.so`; Oreo 8.1 moved them to `libsensor.so`). See Finding **C4**.

---

## 2. `TARGET_LD_SHIM_LIBS` & Android 8.1 `bionic/linker` Audit

### 2.1 Does LOS 15.1 Actually Load `TARGET_LD_SHIM_LIBS`? — **YES**
Verified directly in source and in the built `/system/bin/linker` binary:
- `vendor/lineage/build/soong/soong_config.mk:11`: joins `TARGET_LD_SHIM_LIBS` with `:` into `out/soong/soong.variables` (`Lineage.Target_shim_libs`).
- `bionic/linker/Android.bp:112-114`: injects `-DLD_SHIM_LIBS="%s"` at compile time into `linker`.
- `bionic/linker/linker_main.cpp:338-341`: calls `parse_LD_SHIM_LIBS(LD_SHIM_LIBS)` at startup.
- `bionic/linker/linker_main.cpp:370-374` & `bionic/linker/linker.cpp:1356-1360`: calls `for_each_matching_shim(realpath.c_str(), ...)` and **prepends** matching shims **before** `DT_NEEDED`!
- `bionic/linker/linker.cpp:400-475`: `soinfo_do_lookup` searches `DT_SYMBOLIC` self (if set), then `global_group` (`somain` + `LD_PRELOAD` + `DF_1_GLOBAL`), then `local_group` (BFS over `DT_NEEDED`, where prepended shims are visited **before** the target's own `DT_NEEDED` libraries — meaning **a shim can silently override real symbols in `libbinder.so`, etc.!**).
- `out/target/product/austin/system/etc/ld.config.txt`: configures non-Treble legacy mode (`namespace.default.isolated = false`, `search.paths = /system/${LIB}:/vendor/${LIB}`).
- Built `/system/bin/linker` strings contain the exact `Target_shim_libs` string verbatim.

### 2.2 [CRITICAL] `BoardConfigCommon.mk:138` Drops `libshim_gui.so`
In `device/amazon/mt8127-common/BoardConfigCommon.mk:138`:
```makefile
/system/lib/libaal.so|libshim_libbinder.so:libshim_gui.so \
```
`vendor/lineage/build/soong/soong_config.mk:11` substitutes spaces with `:`, producing:
```
.../system/lib/libaal.so|libshim_libbinder.so:libshim_gui.so:/system/lib/libasp.so|libshim_libbinder.so:...
```
`bionic/linker/linker.cpp:724-726` parses it as:
```cpp
for (const auto& pair : android::base::Split(path, " :")) {
  std::vector<std::string> pieces = android::base::Split(pair, "|");
  if (pieces.size() != 2) continue;
```
**Result**: `parse_LD_SHIM_LIBS` splits on **both** `' '` and `':'`, so:
- `/system/lib/libaal.so|libshim_libbinder.so` is loaded.
- `libshim_gui.so` has no `|` (`pieces.size() == 1`) and is **silently dropped**!

| Entry in `BoardConfigCommon.mk` | Exists? | Intended Shims | Actual Loaded by `linker` | Actually Consumed Symbols |
|---|---|---|---|---|
| `/system/lib/libaal.so\|libshim_libbinder.so:libshim_gui.so` | Yes | `libshim_libbinder.so`, `libshim_gui.so` | **`libshim_libbinder.so` only (`libshim_gui.so` DROPPED)** | `libshim_libbinder.so`: `IInterface::asBinder()` (BAD override!) |
| `/system/lib/libasp.so\|libshim_libbinder.so` | Yes | `libshim_libbinder.so` | `libshim_libbinder.so` | `IInterface::asBinder()` (BAD override!), `Parcel::readParcelFileDescriptor(int&) const` (BAD stub!) |
| `/system/lib/libbinder.so\|libshim_libbinder.so` | Yes | `libshim_libbinder.so` | `libshim_libbinder.so` | `Parcel::writeString16(uint16_t const*, uint)` (used by `thermald`) |
| `/system/lib/libcam_platform.so\|libshim_libcamera.so` | Yes | `libshim_libcamera.so` | `libshim_libcamera.so` | **0 symbols used** (note: `libcam_utils.so` & `camera.mt8127.so` contain `"libcam_platform"` string refs) |
| `/system/lib/libcam_utils.so\|libshim_libcamera.so` | Yes | `libshim_libcamera.so` | `libshim_libcamera.so` | `GraphicBuffer::GraphicBuffer(u32,u32,i32,u32)` |
| `/system/lib/libcam.utils.sensorlistener.so\|libshim_libcamera.so` | Yes | `libshim_libcamera.so` | `libshim_libcamera.so` | `SensorManager::SensorManager()` (BAD stub), `createEventQueue()` (BAD stub), `sLock`, `sInstance` |
| `/system/lib/libcutils.so\|libshim_liblog.so` | Yes | `libshim_liblog.so` | `libshim_liblog.so` | Redundant w/ `liblog.so` entry; `libcutils.so` actually needs an `android_atomic_*` shim! |
| `/system/lib/liblog.so\|libshim_liblog.so` | Yes | `libshim_liblog.so` | `libshim_liblog.so` | `lab126_log_write` (66 blobs), `__vitals_log_print` (1 blob: `libMtkOmxAIVPlayer.so`) |
| `/system/lib/libMtkOmxVdec.so\|libshim_libcamera.so` | Yes | `libshim_libcamera.so` | `libshim_libcamera.so` | `GraphicBufferMapper::lock(..., int, ...)` |
| `/system/lib/libMtkOmxVenc.so\|libshim_libcamera.so` | Yes | `libshim_libcamera.so` | `libshim_libcamera.so` | `GraphicBuffer::GraphicBuffer(u32,u32,i32,u32)` |
| `/system/vendor/lib/libwvm.so\|libshim_libwvm.so` | Yes | `libshim_libwvm.so` | `libshim_libwvm.so` | 4 of 5 exports (`acquire_buffer(MediaBuffer**)` unused) |

**Fix**: Never use `:` to join multiple shims for one library in `TARGET_LD_SHIM_LIBS`; use separate space-separated entries (e.g., `/system/lib/libaal.so|libshim_libbinder.so /system/lib/libaal.so|libshim_gui.so`) — or remove `libshim_gui.so` altogether since **0 of 739 ELFs** import `_ZN7android14SurfaceControl8setLayerEj`.

---

## 3. Detailed Audit of Every `libshim_*.so`

### 3.1 `libshim_libbinder.so` (`libshims/shim_binder.cpp`)
- `DT_NEEDED`: `libbinder.so`, `libc++.so`, `libc.so`, `libm.so`, `libdl.so`
- **Exported symbols & disassembly check**:
  1. `_ZN7android6Parcel13writeString16EPKtj` (`Parcel::writeString16(unsigned short const*, unsigned int)`):
     - Tail-calls `libbinder.so`'s `_ZN7android6Parcel13writeString16EPKDsj` (`b.w`). ABI matches.
     - Consumed by: `/system/bin/thermald`. **OK**.
  2. `_ZNK7android6Parcel24readParcelFileDescriptorERi` (`Parcel::readParcelFileDescriptor(int&) const`):
     - **CRITICAL BUG**: Compiled to `movs r0, #0; bx lr`.
     - Disassembly of `/system/lib/libasp.so` at `0x10234-0x10266` shows it calls this **4 times in a row** and passes the **return value `r0` directly to `dup()`** (`outCommChannel` at `sp+84` is never read). Returning `0` makes `libasp.so` execute `dup(0)` (stdin) 4 times!
     - **Fix**: Forward directly to LOS 15.1 `libbinder.so`'s `_ZNK7android6Parcel24readParcelFileDescriptorEv(self)` (returns real `int fd`).
  3. `_ZN7android10IInterface8asBinderEv` (`IInterface::asBinder()`):
     - **CRITICAL BUG (symbol hijack + uninitialized `sret`)**:
       - `/system/lib/libbinder.so` **already exports** the real `_ZN7android10IInterface8asBinderEv` (`sz=112`, calls `asBinder(const IInterface*)` with ARMv7 `sret` in `r0` and `this` in `r1`).
       - `libshim_libbinder.so` compiles this to `movs r0, #0; bx lr` — it does **NOT** even write `*sret = nullptr`!
       - Disassembly of `libasp.so` at `0x11136-0x11148` confirms `r0 = sp+16` (`sret`), `r1 = this`, then loads `r8 = [sp+16]` (uninitialized stack garbage!).
       - Because shims are prepended ahead of `DT_NEEDED`, this overrides real `libbinder.so` for `libaal.so`, `libasp.so`, `libgui_ext.so`, and `libnvramagentclient.so`!
     - **Fix**: **Delete `_ZN7android10IInterface8asBinderEv` from `shim_binder.cpp` immediately.**
  4. **Missing symbol**: `libasp.so` also needs `_ZN7android6Parcel25writeParcelFileDescriptorEii` (`writeParcelFileDescriptor(int fd, int takeOwnership)`). `libbinder.so` exports `_ZN7android6Parcel25writeParcelFileDescriptorEib`.
     - **Fix**: Add forwarding shim casting `int` to `bool` (`takeOwnership != 0`).

### 3.2 `libshim_libcamera.so` (`libshims/shim_camera.cpp`)
- `DT_NEEDED`: `libui.so`, `liblog.so`, `libcutils.so`, `libgui.so`, `libbinder.so`, `libutils.so`, `libc++.so`, `libc.so`, `libm.so`, `libdl.so`
- **Exported symbols & disassembly check**:
  1. `_ZN7android13GraphicBufferC1Ejjij` (`GraphicBuffer::GraphicBuffer(u32, u32, int, u32)`):
     - Constructs `std::string("<Unknown>")`, copies it into temp (per AAPCS by-value indirect arg), calls `libui.so`'s `_ZN7android13GraphicBufferC1EjjijNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE` with `r0=self, r1=w, r2=h, r3=fmt, [sp]=usage, [sp+4]=&copy`, frees temps, returns `self`.
     - Verified against `libui.so` (`0x11204`) and caller `libcam_utils.so` (`0x15f6a-0x15f7a`). **ABI OK**.
     - Consumed by: `libMtkOmxVenc.so`, `libcam.client.so`, `libcam_utils.so`.
  2. `_ZN7android19GraphicBufferMapper4lockEPK13native_handleiRKNS_4RectEPPv`:
     - Tail-calls `libui.so`'s `...EPK13native_handlejRKNS_4RectEPPv` (`b.w`). **ABI OK**.
     - Consumed by: `libMtkOmxVdec.so`, `libcam.client.so`.
  3. `_ZN7android13SensorManagerC1Ev` & `_ZN7android13SensorManager16createEventQueueEv` & `Singleton<SensorManager>::{sLock,sInstance}`:
     - **CRITICAL BUG**: Both functions compile to **`bx lr` (2-byte no-op)**!
     - Disassembly of `libcam.utils.sensorlistener.so` at `0x25ae-0x25be` shows `r0 = sp+20` (`sret` for `sp<SensorEventQueue>`), `r1 = this`, followed immediately by loading `r5 = [sp+20]` and calling `RefBase::incStrong(r5)`! Uninitialized stack garbage → **instant SIGSEGV**.
     - **CRITICAL ABI SIZE HAZARD**: `libcam.utils.sensorlistener.so` at `0x253a` allocates only **36 bytes** (`movs r0, #36; blx operator new`) for `SensorManager`, whereas LOS 15.1 `SensorManager` (`frameworks/native/libs/sensor/include/sensor/SensorManager.h:82-89`) contains `Mutex`, `sp<ISensorServer>`, `Sensor const**`, `Vector<Sensor>`, `sp<DeathRecipient>`, `String16`, `std::unordered_map`, and `int32_t` (**>= 68 bytes**)! Constructing LOS 15.1 `SensorManager` in-place into `self` would **overflow the heap**!
     - **Fix**: Add `libsensor` to `libshim_libcamera`'s `LOCAL_SHARED_LIBRARIES` (resolves the 6 missing `libsensor.so` symbols too — see C4), and have `SensorManager::SensorManager()` no-op/zero `self` only if `createEventQueue()` & `getDefaultSensor()` are shimmed to delegate to `SensorManager::getInstanceForPackage(String16("camera"))` — OR safer: shim `SensorManager::createEventQueue()` to call `SensorManager::getInstanceForPackage(String16("camera")).createEventQueue(String8(""), 0)` (returning `sp<SensorEventQueue>` via `sret` in `r0`) AND intercept `getDefaultSensor(int)` to forward to that singleton! (Since `getDefaultSensor(int)` exists in `libsensor.so`, if `libcam.utils.sensorlistener.so` calls `libsensor.so`'s `getDefaultSensor` directly on the 36-byte uninitialized `SensorManager`, it will ALSO crash unless intercepted or replaced with `getInstanceForPackage`!)
  4. `_ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEC2ERKS5_` (`WEAK`):
     - Emitted by `<string>` inline header; harmless, 0 consumers via shim.

### 3.3 `libshim_gui.so` (`libshims/shim_gui.cpp`)
- **Export**: `_ZN7android14SurfaceControl8setLayerEj` → tail-calls `libgui.so`'s `setLayer(int32_t)`.
- **Issues**:
  - **Silently dropped** by `bionic/linker` due to `:` bug in `BoardConfigCommon.mk:138`.
  - **Unused**: `0` of 739 ELFs reference `_ZN7android14SurfaceControl8setLayerEj`.
- **Fix**: Either split `BoardConfigCommon.mk:138` or drop `libshim_gui` cleanly.

### 3.4 `libshim_liblog.so` (`libshims/shim_liblog.c`)
- `DT_NEEDED`: `liblog.so`, `libc++.so`, `libc.so`, `libm.so`, `libdl.so`
- **Exports**:
  1. `lab126_log_write` (consumed by **66 proprietary ELFs**):
     - Disassembly of `libbt-vendor.so` (`0x698-0x6a8`, `0x6fe-0x70e`) confirms `r0 = 5`, `r1 = 0x2004` (`.data`), `r2 = "[BT]"` (`tag`), `r3 = "%s #%d"` / `"%s: BT_VND_OP_USERIAL_OPEN\n"` (`fmt`), varargs on stack. **Printf varargs convention verified safe** (no format-string crash).
     - **MEDIUM note**: `shim_liblog.c` discards `bufID` (`r0`) and `prio` (`r1`), hardcoding `LOG_ID_MAIN` and `ANDROID_LOG_DEBUG` (also checks `strncmp(tag, "Sensors", 7)` / `"qcom_se"` — dead leftover from qcom template). Consider mapping `r0` (if `1..8`, `prio`; else `ANDROID_LOG_DEBUG`) and removing the `qcom_se` filter.
  2. `__vitals_log_print` (consumed by **1 ELF**: `libMtkOmxAIVPlayer.so`):
     - Stubbed to log `"__vitals_log_print stub"`. Harmless/safe for bring-up (`LOW`).
- **Note**: `libcutils.so|libshim_liblog.so` is redundant with `liblog.so|libshim_liblog.so` (every caller of `libshim_liblog.so` transitively links `liblog.so`).

### 3.5 `libshim_libwvm.so` (`libshims/shim_libwvm.cpp`)
- `DT_NEEDED`: `libstagefright_foundation.so`, `liblog.so`, `libmedia.so`, `libc++.so`, `libc.so`, `libm.so`, `libdl.so`
- Note: `Android.mk:49` uses `LOCAL_32_BIT_ONLY := true` while the other 4 shims use `LOCAL_MULTILIB := 32` (both work on 32-bit `austin`, minor inconsistency).
- **Exports**:
  1. `_ZN7android16MediaBufferGroupC1Ev` → `MediaBufferGroup(0)`. Consumed by `libwvm.so`; **also needed by `libMtkOmxAIVPlayer.so`**.
  2. `_ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEb` → `acquire_buffer(out, nonBlocking, 0)`. Consumed by `libwvm.so`; **also needed by `libMtkOmxAIVPlayer.so`**.
  3. `_ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferE` → `acquire_buffer(out, false, 0)`. **Unused** (0 of 739 ELFs).
  4. `_ZNK7android11MediaSource11ReadOptions14getNonBlockingEv` → `IMediaSource::ReadOptions::getNonBlocking()`. Consumed by `libwvm.so`.
  5. `_ZNK7android11MediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE` → `IMediaSource::ReadOptions::getSeekTo(...)`. Consumed by `libwvm.so`; **also needed by `libMtkOmxAIVPlayer.so`**.
- **HIGH ABI risk (`ReadOptions` struct packing)**:
  - LOS 15.1 `IMediaSource::ReadOptions` (`frameworks/av/media/libmedia/include/media/IMediaSource.h:96-101`) is `__attribute__((packed))` (size **25 bytes**):
    - `0x00`: `uint32_t mOptions`
    - `0x04`: `int64_t mSeekTimeUs` (disassembly of `libmedia.so:0x606c8` confirms `ldr ip, [r0, #4]`, `ldr r3, [r0, #8]`)
    - `0x0c`: `SeekMode mSeekMode`
    - `0x10`: `int64_t mLatenessUs`
    - `0x18`: `bool mNonBlocking` (`libmedia.so:0x6069e`: `ldrb r0, [r0, #24]`)
  - Verify at runtime with Widevine L3 playback that Fire OS 55.6.5.9's `ReadOptions` was also `__attribute__((packed))` (AOSP Lollipop added `packed` in API 22, so it likely matches, though confirm via Widevine seek test).

---

## 4. Complete Unresolved Dynamic Symbol Inventory (All 28 Affected Proprietary ELFs)

### 4.1 Severity Classification

#### CRITICAL — C1: Missing `android_atomic_*` symbols from `libcutils.so` (17 proprietary ELFs, **57 missing pairs**)
In Android 8.1, `android_atomic_*` became `static inline` C11 `<stdatomic.h>` functions in `system/core/libcutils/include/cutils/atomic.h` and are **no longer exported** from `/system/lib/libcutils.so` (confirmed: `0` matching exports).

| Symbol | Count | Affected Proprietary ELFs |
|---|---:|---|
| `android_atomic_acquire_load` | 15 | `libGdmaScalerPipe.so`, `libJpgDecPipe.so`, **`libMali.so`**, `libMtkOmxAIVPlayer.so`, `libMtkOmxVenc.so`, `libSwJpgCodec.so`, `libasp.so`, `libcam.camadapter.so`, `libcam.camshot.so`, `libcam.client.so`, `libcam.device1.so`, `libgralloc_extra.so`, `libvcodecdrv.so`, **`hw/hwcomposer.mt8127.so`**, `libgui_ext.so` |
| `android_atomic_inc` | 13 | **`hw/audio.primary.mt8127.so`**, **`hw/hwcomposer.mt8127.so`**, `libcam.camadapter.so`, `libcam.campipe.so`, `libcam.client.so`, `libcam.device1.so`, `libcam.utils.sensorlistener.so`, `libcam_utils.so`, `libcamdrv.so`, `libfeatureio.so`, `libgui_ext.so`, `libimageio_plat_drv.so`, `libshowlogo.so` |
| `android_atomic_dec` | 12 | **`hw/hwcomposer.mt8127.so`**, `libcam.camadapter.so`, `libcam.campipe.so`, `libcam.client.so`, `libcam.device1.so`, `libcam.utils.sensorlistener.so`, `libcam_utils.so`, `libcamdrv.so`, `libfeatureio.so`, `libgui_ext.so`, `libimageio_plat_drv.so`, `libshowlogo.so` |
| `android_atomic_and` | 6 | `libcam.camadapter.so`, `libcam.campipe.so`, `libcam.camshot.so`, `libcam.client.so`, `libcam.device1.so`, `libimageio.so` |
| `android_atomic_or` | 6 | `libcam.camadapter.so`, `libcam.campipe.so`, `libcam.camshot.so`, `libcam.client.so`, `libcam.device1.so`, `libimageio.so` |
| `android_atomic_release_load` | 3 | `libcam.camadapter.so`, `libcam.client.so`, `libcam.device1.so` |
| `android_atomic_release_store` | 2 | `libcam.camadapter.so`, `libcam.client.so` |

> **Impact**: **`libMali.so`** (used by `libEGL_mali.so`, `libGLESv1_CM_mali.so`, `libGLESv2_mali.so`, `gralloc.mt8127.so`), **`hwcomposer.mt8127.so`**, **`audio.primary.mt8127.so`**, **`libvcodecdrv.so`**, and **`libgralloc_extra.so`** will **fail `dlopen`/link immediately on boot** (black screen / SurfaceFlinger bootloop + no audio).
> **Fix**: Add `libshim_atomic.so` (or include these 7 functions in `libshim_cutils.so` attached to `/system/lib/libcutils.so|libshim_cutils.so`!) implemented with GCC/Clang `__atomic_*` builtins (e.g., `__atomic_load_n(addr, __ATOMIC_ACQUIRE)`, `__atomic_fetch_add(addr, 1, __ATOMIC_SEQ_CST)`, etc. — note `android_atomic_inc/dec/and/or` return the **previous** value!).

#### CRITICAL — C2: `libshim_libbinder.so` hijacks `IInterface::asBinder()` + broken `readParcelFileDescriptor` + missing `writeParcelFileDescriptor`
- See §3.1. Affects `libaal.so`, `libasp.so`, `libgui_ext.so`, `libnvramagentclient.so`, and `audio.primary.mt8127.so`.
- Missing symbol on `/system/lib/libasp.so`:
  - `_ZN7android6Parcel25writeParcelFileDescriptorEii` (LOS 15.1 has `...Eib`).

#### CRITICAL — C3: `libshowlogo.so` (used by `/system/bin/kpoc_charger`) — 5 missing symbols
- `_ZN7android13GraphicBufferC1EP19ANativeWindowBufferb` (`libui.so` changed to `GraphicBuffer(native_handle const*, HandleWrapMethod, u32, u32, i32, u32, u64, u32)`)
- `_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8Ejjij` (`libgui.so` now takes `SurfaceControl* parent, u32 windowType, u32 ownerUid`)
- `_ZN7android5Fence4waitEj` (`libui.so` now takes `int timeout`: `_ZN7android5Fence4waitEi`)
- `android_atomic_dec`, `android_atomic_inc` (fixed by C1)

#### CRITICAL — C4: `libcam.utils.sensorlistener.so` (used by `libfeatureio.so` → camera stack) — 6 missing `libsensor.so` symbols + broken stubs
Symbols **exist** in `/system/lib/libsensor.so` (missing from `DT_NEEDED` of both `libcam.utils.sensorlistener.so` and `libshim_libcamera.so`):
- `_ZN7android13SensorManager16getDefaultSensorEi`
- `_ZN7android16SensorEventQueue4readEP12ASensorEventj`
- `_ZNK7android16SensorEventQueue12enableSensorEPKNS_6SensorE`
- `_ZNK7android16SensorEventQueue12setEventRateEPKNS_6SensorEx`
- `_ZNK7android16SensorEventQueue13disableSensorEPKNS_6SensorE`
- `_ZNK7android16SensorEventQueue5getFdEv`
Plus `android_atomic_dec`, `android_atomic_inc` (fixed by C1).
**Fix**: Add `libsensor` to `libshim_libcamera`'s `LOCAL_SHARED_LIBRARIES` AND fix `SensorManager` shims safely without overflowing the 36-byte Lollipop `SensorManager` allocation (see §3.2).

#### HIGH — H1: `libaal.so` (used by `/system/bin/aal` & `libMtkOmxAIVPlayer.so`) — 3 missing symbols
- `_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8Ejjij` (`libgui.so` signature changed; add shim forwarding with `parent=nullptr, windowType=0, ownerUid=0` — **return value `sp<SurfaceControl>` uses ARMv7 `sret` in `r0`!**)
- `_ZN8SkBitmap11allocPixelsEPNS_9AllocatorEP12SkColorTable` (`libskia.so` removed `SkColorTable*` param)
- `_ZN8SkCanvas9drawColorEjN10SkXfermode4ModeE` (`libskia.so` changed to `_ZN8SkCanvas9drawColorEj11SkBlendMode`)

#### HIGH — H2: `libgui_ext.so` (used by `libMtkOmxVdec.so`) — 4 missing symbols
- `_ZN7android11BufferQueue17createBufferQueueEPNS_2spINS_22IGraphicBufferProducerEEEPNS1_INS_22IGraphicBufferConsumerEEERKNS1_INS_19IGraphicBufferAllocEEE` (`libgui.so` now has `createBufferQueue(outProducer, outConsumer, bool consumerIsSurfaceFlinger)`)
- `android_atomic_acquire_load`, `android_atomic_dec`, `android_atomic_inc` (fixed by C1)

#### HIGH — H3: OpenSSL → BoringSSL removed symbols (`amzn_dha_hmac`, `amzn_dha_tool`, `libwvdrmengine.so`)
| ELF | Missing Symbol | Notes |
|---|---|---|
| `/system/bin/amzn_dha_hmac` | `CONF_modules_unload`, `OBJ_cleanup` | Exist in `libWVStreamControlAPI_L3.so` (NOT in `DT_NEEDED`); removed from BoringSSL `libcrypto.so`. Safe no-op shims (`void`). |
| `/system/bin/amzn_dha_tool` | `CONF_modules_unload`, `OBJ_cleanup`, `CRYPTO_free` | `CRYPTO_free` is BoringSSL `OPENSSL_free` / `free()` (note: verify `libcrypto.so` exports `OPENSSL_free` or `free`). |
| `/system/vendor/lib/mediadrm/libwvdrmengine.so` | `EVP_EncryptFinal`, `RSA_verify_PKCS1_PSS` | `libcrypto.so` exports `EVP_EncryptFinal_ex` and `RSA_verify_PKCS1_PSS_mgf1(..., nullptr, -1)`. Straightforward forwarding shims! |

> Note: `libwvdrmengine.so` is essential for Widevine L3 DRM; `amzn_dha_*` are Amazon device attestation tools.

#### HIGH — H4: `libMtkOmxAIVPlayer.so` — **47 missing symbols** (legacy Amazon Instant Video / AwesomePlayer OMX blob)
No other ELF in `system/` lists `libMtkOmxAIVPlayer.so` in `DT_NEEDED` (loaded dynamically by `libMtkOmxCore.so` only if an AIV codec is requested). Almost all missing symbols are removed Lollipop `libstagefright` / `AwesomePlayer` / `WVMExtractor` / `TimedTextDriver` / `TimedEventQueue` / `AudioTrack` / `ACodec` APIs:
- **3 already in `libshim_libwvm.so`** (not attached to `libMtkOmxAIVPlayer.so`):
  - `_ZN7android16MediaBufferGroup14acquire_bufferEPPNS_11MediaBufferEb`
  - `_ZN7android16MediaBufferGroupC1Ev`
  - `_ZNK7android11MediaSource11ReadOptions9getSeekToEPxPNS1_8SeekModeE`
- **1 fixed by C1**: `android_atomic_acquire_load`
- **2 fixed by C3/H1**:
  - `_ZN7android13GraphicBufferC1EP19ANativeWindowBufferb`
  - `_ZN7android21SurfaceComposerClient13createSurfaceERKNS_7String8Ejjij`
- **41 removed/changed Android 5.1 Stagefright/Media symbols (`NOWHERE_IN_SYSTEM`)**:
  - `android::AACEncoder::AACEncoder(sp<MediaSource> const&, sp<MetaData> const&)`
  - `android::AudioTrack::AudioTrack(audio_stream_type_t, uint, audio_format_t, uint, uint, audio_output_flags_t, void(*)(int,void*,void*), void*, uint, int, transfer_type, audio_offload_info_t const*, int, int, audio_attributes_t const*)` (`libaudioclient.so` has `int notificationFrames, audio_session_t, ..., bool, float`)
  - `android::DataSource::RegisterDefaultSniffers()`
  - `android::DataSource::sniff(String8*, float*, sp<AMessage>*)`
  - `android::MediaSource::ReadOptions::ReadOptions()`
  - `android::MediaSource::ReadOptions::clearSeekTo()`
  - `android::MediaSource::ReadOptions::setSeekTo(long long, SeekMode)`
  - `android::WVMExtractor::{WVMExtractor, getCachedDurationUs, setAdaptiveStreamingMode, getEstimatedBandwidthKbps, getError}` (5 symbols)
  - `android::SkipCutBuffer::SkipCutBuffer(int, int)` (`libstagefright.so` has `(uint, uint, uint)`)
  - `android::TimedEventQueue::{TimedEventQueue, ~TimedEventQueue, start, stop, postEvent, postEventWithDelay, cancelEvent}` (7 symbols)
  - `android::TimedTextDriver::{TimedTextDriver, ~TimedTextDriver, start, pause, seekToAsync, selectTrack, unselectTrack, addInBandTextSource, addOutOfBandTextSource(x2), getExternalTrackInfo, countExternalTracks}` (12 symbols)
  - `android::SoftwareRenderer::{SoftwareRenderer(sp<ANativeWindow> const&), render(void const*, uint, long long, void*, sp<AMessage> const&)}` (`libstagefright.so` added `int` and `long long` params)
  - `android::SystemTimeSource::SystemTimeSource()`
  - `android::WindowedLinearFitEstimator::WindowedLinearFitEstimator(uint, double, uint, double)`
  - `android::MEDIA_MIMETYPE_CONTAINER_WVM` (`OBJECT`)
  - `android::ACodec::isFlexibleColorFormat(sp<IOMX> const&, uint, uint, bool, uint*)`
  - `android::SniffWVM(sp<DataSource> const&, String8*, float*, sp<AMessage>*)`
  - `android::MediaBuffer::refcount() const`
  - `android::MediaCodecInfo::hasQuirk(char const*) const`

> **Recommendation**: Unless specifically needed, do **not** write 41 Stagefright AwesomePlayer shims for `libMtkOmxAIVPlayer.so`; remove/disable it from `mtk_omx_core.cfg` (or leave unreferenced) since Android 8.1 uses NuPlayer + standard `libstagefright` + `libwvm.so`.

### 4.2 Per-File Missing Global Symbol Count (All 28 Files)
```
47  /system/lib/libMtkOmxAIVPlayer.so     (H4: 41 AwesomePlayer + 3 libshim_libwvm + 2 UI/GUI + 1 atomic)
 8  /system/lib/libcam.utils.sensorlistener.so  (C4: 6 libsensor + 2 atomic)
 7  /system/lib/libcam.camadapter.so      (C1: 7 atomic)
 7  /system/lib/libcam.client.so          (C1: 7 atomic)
 6  /system/lib/libcam.device1.so         (C1: 6 atomic)
 5  /system/lib/libshowlogo.so            (C3: 3 UI/GUI + 2 atomic)
 4  /system/lib/libcam.campipe.so         (C1: 4 atomic)
 4  /system/lib/libgui_ext.so             (H2: 1 BufferQueue + 3 atomic)
 3  /system/bin/amzn_dha_tool             (H3: 3 OpenSSL)
 3  /system/lib/libaal.so                 (H1: 1 SurfaceComposerClient + 2 Skia)
 3  /system/lib/libcam.camshot.so         (C1: 3 atomic)
 3  /system/lib/hw/hwcomposer.mt8127.so   (C1: 3 atomic)
 2  /system/bin/amzn_dha_hmac             (H3: 2 OpenSSL)
 2  /system/vendor/lib/mediadrm/libwvdrmengine.so (H3: 2 OpenSSL)
 2  /system/lib/libcam_utils.so           (C1: 2 atomic)
 2  /system/lib/libcamdrv.so              (C1: 2 atomic)
 2  /system/lib/libfeatureio.so           (C1: 2 atomic)
 2  /system/lib/libimageio.so             (C1: 2 atomic)
 2  /system/lib/libimageio_plat_drv.so    (C1: 2 atomic)
 2  /system/lib/libasp.so                 (C2/C1: 1 writeParcelFileDescriptor + 1 atomic)
 1  /system/lib/libGdmaScalerPipe.so      (C1: 1 atomic)
 1  /system/lib/libJpgDecPipe.so          (C1: 1 atomic)
 1  /system/lib/libMali.so                (C1: 1 atomic)
 1  /system/lib/libMtkOmxVenc.so          (C1: 1 atomic)
 1  /system/lib/libSwJpgCodec.so          (C1: 1 atomic)
 1  /system/lib/libgralloc_extra.so       (C1: 1 atomic)
 1  /system/lib/libvcodecdrv.so           (C1: 1 atomic)
 1  /system/lib/hw/audio.primary.mt8127.so (C1: 1 atomic)
```

### 4.3 Missing Weak (`STB_WEAK`) Symbols (Non-Fatal)
- `/system/lib/libaed.so`: `__cxa_type_match` (`NOTYPE`, `STB_WEAK`) — optional C++ unwinder hook; non-fatal.

---

## 5. `DT_TEXTREL`, `SONAME`, `RPATH`/`RUNPATH`, STL & Duplicate Global Conflicts

### 5.1 Binary Hygiene
- **`DT_TEXTREL` / `DF_TEXTREL`**: **0** across all 136 proprietary ELFs and all 739 built system ELFs (`TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := false` in `BoardConfigCommon.mk:76` is verified accurate).
- **`DT_RPATH` / `DT_RUNPATH`**: **0** across all 739 built system ELFs.
- **`DT_SONAME` mismatches**: **0** across all 739 built system ELFs.

### 5.2 C++ STL Runtime Mixing (`libstdc++` / `libstlport` / `libc++`)
- **Direct STL dependencies across 136 proprietary ELFs**:
  - `libstdc++.so` only: **112**
  - `libstdc++.so` + `libstlport.so`: **21** (`lib3a.so`, `libcam.{camadapter,campipe,camshot,client}.so`, `libcamdrv.so`, `libcameraanalyzer.so`, `libdpframework.so`, `libfeatureio.so`, `libimageio.so`, `libimageio_plat_drv.so`, `libplayready.so`, `libdrmplayreadydecryptor.so`, `drm/libdrmplayreadyplugin.so`, `hw/amzn_drmprov.mt8127.so`, `vendor/lib/libWVStreamControlAPI_L3.so`, `vendor/lib/libwvdrm_L3.so`, `vendor/lib/libwvm.so`, `vendor/lib/drm/libdrmwvmplugin.so`, `vendor/lib/mediadrm/libplayreadydrmplugin.so`, `vendor/lib/mediadrm/libwvdrmengine.so`)
  - `libc++.so` only: **1** (`libasp.so`)
  - None: **2** (`bin/thermal_manager`, `xbin/memalloc`)
- **Transitive closure**: **130 / 136** proprietary ELFs load **>1 C++ STL** into the same process (`libc++.so` + `libstdc++.so`, or all three with `libstlport.so`).
- **Duplicate GLOBAL symbol overlap between STLs**:
  - `libc++.so` vs `libstlport.so`: **49** symbols (`std::exception`, `std::logic_error`, `std::runtime_error`, `std::length_error`, `std::out_of_range`, etc. — ABI mismatch risk if exceptions/RTTI ever cross between Oreo `libc++` and Lollipop `libstlport`; Android compiles with `-fno-exceptions` so risk is mostly limited to `libWVStreamControlAPI_L3.so` which bundles its own C++ ABI).
  - `libc++.so` vs `libstdc++.so`: **8** symbols (`_ZSt7nothrow`, `__cxa_guard_*`, `__cxa_pure_virtual`, linker markers).
  - `libstlport.so` vs `libstdc++.so`: **3** linker markers (`__bss_start`, `_edata`, `_end`).

### 5.3 Duplicate GLOBAL Symbols Involving Proprietary Libraries (2,425 Total)
Top colliding library pairs in `/system/lib` + `/system/vendor/lib`:
| Duplicate Count | Libraries | Notes |
|---:|---|---|
| **1,486** | `libcrypto.so` vs `vendor/lib/libWVStreamControlAPI_L3.so` | **HIGH**: Widevine L3 statically bundles full OpenSSL! In `mediadrm`/Widevine processes, BoringSSL (`libcrypto.so`) symbols can preempt OpenSSL symbols (or vice versa depending on load order), causing struct layout crashes if Widevine calls OpenSSL structs expecting its own layout. |
| **251** | `libcam_utils.so` vs `libcamera_client_mtk.so` | `MtkCameraParameters::*` constants (identical MTK Lollipop sources; LOW). |
| **171** | `libssl.so` vs `vendor/lib/libWVStreamControlAPI_L3.so` | Same static OpenSSL bundle as above. |
| **68** | `libc++.so`, `libRSSupport.so`, `libblasV8.so`, `libjni_jpegutil.so`, `libjni_latinime.so` vs `libWVStreamControlAPI_L3.so` | Bundled `libc++abi` / exception symbols in Widevine L3. |
| **57** | `libjpeg.so`, `libjni_*` vs `libmtkjpeg.so` | MTK fork of libjpeg (keep `DT_NEEDED` separation in mind). |
| **45** | `libstlport.so` vs `libWVStreamControlAPI_L3.so` | Bundled `std::ios_base` symbols inside Widevine L3. |
| **20** | `libcamdrv.so` vs `libdpframework.so` | Tile driver (`tpipe_*`, `tile_*`) helpers. |
| **12** | `libaudiocustparam.so`, `libdrmmtkutil.so`, `libnvramagentclient.so` | Duplicate `INvRAMAgent` binder stub symbols. |

---

## 6. Concrete Fix Plan (Prioritized)

1. **`libshim_cutils.so` (or `libshim_atomic.so`) [CRITICAL — C1]**:
   - Export all 7 removed `android_atomic_*` functions using `__atomic_*` compiler builtins (returning the **old** value for `inc`/`dec`/`and`/`or`):
     - `android_atomic_acquire_load`, `android_atomic_release_load`, `android_atomic_release_store`, `android_atomic_inc`, `android_atomic_dec`, `android_atomic_and`, `android_atomic_or`.
   - Attach via `/system/lib/libcutils.so|libshim_cutils.so` in `BoardConfigCommon.mk` (replace redundant `libcutils.so|libshim_liblog.so`).
   - Unblocks **17 ELFs** including `libMali.so`, `hwcomposer.mt8127.so`, `audio.primary.mt8127.so`, `libgralloc_extra.so`, `libvcodecdrv.so`, `libMtkOmxVenc.so`, `libgui_ext.so`, `libshowlogo.so`, and the camera stack.
2. **`device/amazon/mt8127-common/libshims/shim_binder.cpp` [CRITICAL — C2]**:
   - **Remove** `_ZN7android10IInterface8asBinderEv` (stop hijacking real `libbinder.so`!).
   - Fix `_ZNK7android6Parcel24readParcelFileDescriptorERi` to call `libbinder.so`'s `_ZNK7android6Parcel24readParcelFileDescriptorEv(self)` and return the real `int fd` (fixes `libasp.so` `dup(0)` bug).
   - Add `_ZN7android6Parcel25writeParcelFileDescriptorEii` forwarding to `_ZN7android6Parcel25writeParcelFileDescriptorEib(self, fd, takeOwnership != 0)`.
3. **`device/amazon/mt8127-common/BoardConfigCommon.mk:137-148` [CRITICAL — §2.2]**:
   - Split `/system/lib/libaal.so|libshim_libbinder.so:libshim_gui.so` into separate space-separated entries (never use `:` inside a shim list because `bionic/linker/linker.cpp:724` splits on `" :"`).
   - Remove unused `libshim_gui.so` (0 consumers across 739 ELFs) or keep it properly split if needed later.
   - Remove redundant `/system/lib/libcutils.so|libshim_liblog.so` once replaced with `libshim_cutils.so`.
   - Keep `/system/lib/libcam_platform.so|libshim_libcamera.so` only if runtime testing proves `libcam_platform.so` needs it (currently 0 symbols used directly).
4. **`device/amazon/mt8127-common/libshims/shim_camera.cpp` & `Android.mk` [CRITICAL — C4]**:
   - Add `libsensor` to `LOCAL_SHARED_LIBRARIES` of `libshim_libcamera`.
   - Do **NOT** call LOS 15.1 `SensorManager::SensorManager(String16 const&)` in-place on `self` (36 bytes vs >=68 bytes heap overflow!). Instead, shim `SensorManager::SensorManager()`, `createEventQueue()`, and `getDefaultSensor(int)` to delegate to `SensorManager::getInstanceForPackage(String16("camera"))` (keeping `sret` in `r0` for `createEventQueue()`).
5. **UI/GUI/Skia shims [CRITICAL/HIGH — C3, H1, H2]**:
   - `libshowlogo.so`: add `Fence::wait(uint)` → `Fence::wait(int)`, `GraphicBuffer(ANativeWindowBuffer*, bool)` → `GraphicBuffer(handle, WRAP_HANDLE, w, h, fmt, 1, usage, stride)`, `SurfaceComposerClient::createSurface(5-arg)` → 8-arg (`parent=nullptr, windowType=0, ownerUid=0`).
   - `libaal.so`: reuses `SurfaceComposerClient::createSurface(5-arg)`; add `SkBitmap::allocPixels(Allocator*, SkColorTable*)` → 1-arg and `SkCanvas::drawColor(uint, SkXfermode::Mode)` → `SkBlendMode`.
   - `libgui_ext.so`: add `BufferQueue::createBufferQueue(3-arg IGraphicBufferAlloc)` → `createBufferQueue(outProducer, outConsumer, false)`.
6. **OpenSSL → BoringSSL shim (`libshim_crypto.so`) [HIGH — H3]**:
   - For `libwvdrmengine.so`: forward `EVP_EncryptFinal` → `EVP_EncryptFinal_ex` and `RSA_verify_PKCS1_PSS` → `RSA_verify_PKCS1_PSS_mgf1(..., nullptr, -1)`.
   - For `amzn_dha_hmac` / `amzn_dha_tool`: no-op `CONF_modules_unload`/`OBJ_cleanup`, `CRYPTO_free` → `free()`.
7. **`libshim_liblog.c` [MEDIUM — §3.4]**:
   - Preserve log priority if valid, drop dead `qcom_se` tag filter.
8. **`libshim_libwvm.cpp` / `libMtkOmxAIVPlayer.so` [MEDIUM/LOW — §3.5, H4]**:
   - Remove unused `acquire_buffer(MediaBuffer**)` overload and switch `LOCAL_32_BIT_ONLY := true` to `LOCAL_MULTILIB := 32` for consistency.
   - Verify `ReadOptions` packing with a real Widevine L3 seek test.
   - Leave `libMtkOmxAIVPlayer.so` disabled/unshimmed unless Amazon Instant Video codec is specifically required.
