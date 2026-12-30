# Fire 7 (7th Gen, 2017 / `austin`) Kernel Port & Build Report — LineageOS 15.1

## 1. Executive Summary

- **Base kernel**: [`Yanny57/kernel_amazon_mt8127-common`](https://github.com/Yanny57/kernel_amazon_mt8127-common) branch `lineage-18.1`, commit `9e38cdd38cba7379d58fe192aec642060cd26f44` (`mt_wifi: Fix the suspend address filter on resume and for IPv6`) — **Linux `3.10.108`**.
- **Target branch**: local `lineage-15.1-austin` (4 minimal commits, exported as `kernel_out/patches/0001..0004-*.patch`).
- **Defconfig**: `arch/arm/configs/lineage_austin_defconfig` (derived from `austin_defconfig` with Oreo 8.1 / LineageOS 15.1 updates).
- **Cross-compiler**: Open-source AOSP `platform/prebuilts/gcc/linux-x86/arm/arm-eabi-4.8` (`oreo-mr1-release`, `arm-eabi-gcc (GCC) 4.8`) — matches stock `55.6.5.9` compiler (`gcc version 4.8 (GCC)`). GCC 4.9+ was avoided because #5 confirmed early-boot resets on MT8127.
- **Build result**: **SUCCESS (`exit 0`, 0 errors, `NO =m modules configured`)**.
  - `arch/arm/boot/zImage`: **`3,931,768` B (`3.75 MiB`)**, XZ-compressed ARMv7, `-7,256` B smaller than stock `zImage` (`3,939,024` B).
  - SHA-256: `5aa26f52d2e7b0e418b7a5747cdb7bacd8249e08f8da77c64fd79ba33888e468`
  - Banner: `Linux version 3.10.108+ (root@DESKTOP-MDJR4JS) (gcc version 4.8 (GCC) ) #1 SMP PREEMPT Wed Dec 30 13:47:24 JST 2026`
  - Estimated unsigned `ANDROID!` `boot.img` with stock ramdisk (`911,389` B): **`4,847,616` B (`4.62 MiB`)**, well within the 16 MiB (`16,777,216` B) `boot` partition limit.
- **Runtime / compliance status**: Zero proprietary vendor blobs downloaded. Stock `.bin`, `device/`, `ref/`, and `extracted/` were not modified.

---

## 2. Build Environment & Storage Layout

To avoid Windows NTFS case-insensitivity collisions (verified `net/netfilter/xt_DSCP.c` 4,050 B and `net/netfilter/xt_dscp.c` 2,890 B coexist cleanly) and to avoid duplicating a multi-GB kernel tree, a **single** git clone and build tree lives in WSL2 `Ubuntu-22.04` ext4:

| Location | Contents | Disk Usage |
| --- | --- | ---: |
| `/root/fire7-los15-kernel/mt8127-common` (WSL2 ext4) | Shallow (`--depth 1`) kernel clone + build outputs (`vmlinux` 113 MB, `.o`, `Image` 13 MB, `zImage` 3.8 MB) | `2.4G` (`.git` = `144M`) |
| `/root/fire7-los15-kernel/toolchain/arm-eabi-4.8` (WSL2 ext4) | Shallow (`--depth 1`) AOSP `arm-eabi-4.8` (`oreo-mr1-release`) | `110M` |
| `/root/fire7-los15-kernel` (WSL2 ext4 total) | Kernel tree + toolchain + `build.log` | `2.5G` |
| `C:\Users\takok\.gemini\antigravity\scratch\fire7-2017-los15\kernel_out\` | Exported `zImage`, `lineage_austin_defconfig`, `resolved.config`, diffs, `patches/*.patch`, `build.log` | `4,336,714` B (`~4.14 MiB`) |

Free disk after build: WSL2 `/` `782G` avail (virtual ext4 backed by `C:`), Windows `C:` `61G` avail (down from `62.77 GB` pre-build due to WSL2 vhdx growth).

**Host tools (`Ubuntu-22.04`)**:
- `gcc (Ubuntu 11.4.0-1ubuntu1~22.04.5) 11.4.0`, `make`, `bc`, `bison`, `flex`, `lzop`, `xz-utils`, `cpio`, `git`, `perl`, `libssl-dev`, `zlib1g-dev`, `libncurses5-dev`, `libelf-dev`, `Python 3.10.12`.
- Missing (not needed for `zImage` build): `python2`, `u-boot-tools`.
- GCC 11 host compatibility: passed `HOSTCFLAGS="-O2 -fcommon"` to avoid duplicate-definition failure on `scripts/dtc/dtc-lexer.lex.c_shipped:640: YYLTYPE yylloc;` without modifying `scripts/dtc/`.

### Repo Binary / Proprietary Audit
Scanned `mt8127-common` (excluding `.git/`) for `*.so`, `*.ko`, `*.bin`, `*.img`, `*.apk`, `*.jar`, `*.a`, `*.elf`, `*.fw`, `*.exe`, `*.dll`:
- `./tools/dct/DrvGen.exe` (MTK DCT host tool, unused in Linux build)
- `./drivers/staging/ft1000/ft1000-pcmcia/ft1000.img`, `./drivers/staging/ft1000/ft1000-usb/ft3000.img` (standard upstream Linux staging files; `CONFIG_FT1000` not set)
- `./drivers/input/touchscreen/mediatek/mms100s/mms_ts{,_cfg}.fw` (unused MTK driver file; `CONFIG_TOUCHSCREEN_MMS114` not set)
- `firmware/`: 151 standard upstream Linux firmware source/ihex files; zero `mediatek` proprietary firmware files.

---

## 3. Driver & Hardware Audit: `Yanny57` (`3.10.108`) vs Stock `55.6.5.9` (`3.10.54+`)

All stock `austin` hardware drivers confirmed in `analysis/stock_report.md` (#6) and `extracted/boot/Image` are **present and compiled in**:

| Subsystem | Stock `55.6.5.9` | `Yanny57` `lineage-18.1` (`CONFIG_AUSTIN_PROJECT=y`) | Status |
| --- | --- | --- | --- |
| **Linux / Compiler** | `3.10.54+`, `gcc version 4.8` | `3.10.108+`, `gcc version 4.8` | **MATCH** (LTS bump, spoof removed) |
| **GPU / Mali** | Mali-450 MP Utgard, `libMali.so` **`1.4 Linux-r4p0-00rel0`** (rev `96995`) | `drivers/misc/mediatek/gpu/mt8127/mali/` built-in; `_MALI_API_VERSION 401` (`__malidrv_build_info`: `API_VERSION=401`, `OS_MEMORY_KERNEL_BUFFER_SIZE_IN_MB=16`, `MALI_UPPER_HALF_SCHEDULING=1`) | **EXACT ABI MATCH** (`r4p0-00rel0` = API `401`) |
| **LCM Panels (6)** | `nt51021_inx_dsi_vdo_{kd,inx_3rd,txd_4th}`, `ota7290b_{auo_dsi_vdo_kd,auo_dsi_vdo_tpv,hsd_dsi_vdo_kd}` | All 6 in `CONFIG_CUSTOM_KERNEL_LCM`, `mt65xx_lcm_list.c`, and exact `.name` strings match (`_inx_3rd`, `_txd_4th` confirmed in C sources & built `Image`) | **MATCH (6/6)** |
| **Touch** | `gt91xx` (`goodix_967_{oflim,biel,cec}`) | Built via `arch/arm/mach-mt8127/ford/touchpanel/Makefile` under `ifeq ($(CONFIG_AUSTIN_PROJECT), y)` (`goodix_tool.o`, `gt9xx_driver.o`, `gt9xx_update.o`); `CONFIG_MTK_GT9XX`/`GT911` are unused for `austin` | **MATCH (3/3)** |
| **Combo / Wi-Fi / BT / FM** | `MT6627` `conn_soc` (`CONSYS_8127`), `6620_launcher -p /system/etc/firmware/`, `WMT_SOC.cfg` (`wmt_gps_lna_enable=0`) | `CONFIG_MTK_COMBO_CHIP="CONSYS_8127"`, `MTK_COMBO_{BT,GPS,WIFI}=y`, `MTK_FM_CHIP="MT6627_FM"`, `MTK_BTIF=y`; **firmware path reverted from `/vendor/odm/firmware/` to `/system/etc/firmware/` and `/etc/firmware/`** | **MATCH** (after patch `0001`) |
| **Camera Sensors (4)** | `GC2355_MIPI_RAW_HUAQUAN`, `SP2509_MIPI_RAW`, `GC0312_RAW`, `SP0A19_RAW` | `drivers/misc/mediatek/imgsensor/src/mt8127/Makefile` compiles all 4 under `CONFIG_AUSTIN_PROJECT=y`; `kd_sensorlist.h:316` maps `GC0312_MIPI_RAW` -> `SENSOR_DRVNAME_GC0312_RAW` | **MATCH (4/4)** |
| **IMU / Accelerometer** | `kxtj2_1009`, `bma222`/`bma250`/`bma253`, `mc3410` | `CONFIG_MTK_KXTJ2_1009=y`, `CONFIG_MTK_BMA253=y` (contains `bma222`, `bma250`, `bma222e`, `bma250e` in `bma253.c:784-796`), `CONFIG_MTK_MC3410=y` | **MATCH** |
| **PMIC / Charger / Thermal / Audio / Hall** | `MT6323`, `BQ24296`, `SN2871`, `TMP103`, `accdet`, `HALL_SENSOR`, `BATTERY_LIFETIME_DATA` | `CONFIG_MTK_PMIC=y` (`MTK_PMIC_MT6397` off), `MTK_BQ24296_SUPPORT=y`, `MTK_SN2871_SUPPORT=y`, `INPUT_TEMPERATURE_TMP103=y`, `MTK_ACCDET=y`, `MTK_SOUND=y`, `MTK_HALL_SENSOR=y`, `MTK_BATTERY_LIFETIME_DATA_SUPPORT=y` | **MATCH** |
| **`ufsd.ko`** | Proprietary Paragon `ufsd.ko` (only `.ko` in stock) | Omitted (proprietary). Open-source `CONFIG_VFAT_FS=y`, `CONFIG_FUSE_FS=y` built in; `CONFIG_NTFS_FS` / `exfat` not enabled (userspace `ntfs-3g`/`exfat-fuse` or optional read-only kernel `NTFS_FS` later if needed). | **NOTED** (no blocker) |
| **Note on `BUILD=debug`** | — | `__malidrv_build_info.c` shows `BUILD=debug` from upstream Mali Kbuild default (`CONFIG_MALI400_DEBUG` unset in defconfig; verify at runtime if perf/logging matters). | **NOTE** |

### `austin_defconfig` vs `ford_defconfig`
Exported to `kernel_out/diff_ford_vs_austin.diff` (3.1 KB). Aside from `Yanny57` `a0525cff`'s Oreo lines (applied only to `ford_defconfig`), `austin_defconfig` keeps `CONFIG_ARCH_MTK_PROJECT="ford"` (intentional — `arch/arm/mach-mt8127/ford/` houses both devices) and sets `CONFIG_AUSTIN_PROJECT=y`, MIPI DSI 600×1024 rot=0 LCM list, `austin` camera sensors, `SN2871`, `BATTERY_LIFETIME_DATA`, `I2C_CHARDEV`, and `HALL_SENSOR`.

---

## 4. Android 8.1 / LineageOS 15.1 Feature Audit

| Feature | `Yanny57` `austin_defconfig` | `lineage_austin_defconfig` / Resolved `.config` | Notes |
| --- | --- | --- | --- |
| `binder` / `hwbinder` / `vndbinder` | `ANDROID_BINDER_IPC=y`, `_32BIT=y`, `DEVICES` absent | `CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"` | Verified in `Image`; includes `BC_TRANSACTION_SG`, `BINDER_TYPE_FDA` (`a0525cff`), `-1` fd passthrough (`3da98981`). |
| `mmap_rnd_bits` | Backported (`a0525cff`) | Compiled in (`mmap_rnd_bits`: 3 syms in `System.map`) | Required by Oreo `init`. |
| `O_TMPFILE` / `PR_CAP_AMBIENT` | Backported (`dfd3a7fb`, `2a8f7b4a`) | Retained | Verified in `include/uapi/`. |
| `memfd_create` / `getrandom` | Backported (`9e46e820`, `a0431335`) | Compiled in (`sys_memfd_create`, `sys_getrandom` in `System.map`) | Harmless extra syscalls on Oreo 8.1. |
| `utsname` release | Spoofed `"3.18.0-" UTS_RELEASE` (`d08c9e27`) | **Reverted to `UTS_RELEASE` (`3.10.108+`)** | Patch `0002`; Oreo 8.1 does not need `3.18` spoof. |
| `PM` sync `"mem"` suspend | Present (`36437007`) | Retained | `mtkfb` runs early suspend on `MTKFB_POWEROFF`/`ON`; verify wake/sleep on Oreo HWC1. |
| `SECCOMP` / `FILTER` | `y` / `y` | `y` / `y` | Verified. |
| `NAMESPACES` | `# not set` | `NAMESPACES=y`, `UTS_NS=y`, `PID_NS=y`, `NET_NS=y`; **`USER_NS` disabled**; `IPC_NS` disabled (depends on `SYSVIPC \|\| POSIX_MQUEUE`) | Safer 3.10 posture (`a0525cff` `kuid_t` fixes still build cleanly with `USER_NS=n`). |
| `SYSVIPC` | `y` / `SYSCTL=y` | **`# not set`** (both disabled) | Zero `drivers/misc/mediatek/` refs; `sysvipc/msg` absent in built `Image`. |
| `CPUSETS` / `CGROUP_FREEZER` | `# not set` | **`y` / `y`** | Matches stock `cpuset` + Oreo scheduling. |
| `MEMCG` / `BLK_CGROUP` | `# not set` | `# not set` | Optional on Oreo 8.1; avoids overhead on 1 GB RAM. |
| `xt_qtaguid` / `QUOTA2` / `IDLETIMER` | `y` | `y` (includes `f82b1a3e` kernel-socket fix) | `xt_HARDIDLETIMER` absent in 3.10 tree. |
| `IP_NF_MATCH_RPFILTER` / `IP6_NF_MATCH_RPFILTER` | `# not set` | **`y` / `y`** | Both `rpfilter_mt` entries verified in `System.map`. |
| `*_DIAG` sockets | Only `INET_DIAG=y`, `INET_TCP_DIAG=y` | Added `INET_UDP_DIAG=y`, `UNIX_DIAG=y`, `PACKET_DIAG=y`, `NETLINK_DIAG=y` | Oreo `netd`/CTS diagnostics. |
| `DEVPTS_MULTIPLE_INSTANCES` | `# not set` | **`y`** | `devpts_new_index` verified in `System.map`. |
| `SELinux` policydb | `SELINUX=y`, `DEVELOP=y`, `BOOTPARAM=y` | Same (`POLICYDB_VERSION_MAX` defaults to `POLICYDB_VERSION_XPERMS_IOCTL = 30` in `security.h`) | Compatible with LOS 15.1 `BOARD_SEPOLICY_VERS := 27.0` and policydb v30. |
| `ZRAM` / `LZO` / `ZSMALLOC` / `KSM` | `y` | `y` | Verified in `Image`. |
| `DM_CRYPT` / `CRYPTO_*` | `DM_CRYPT=y`, `AES=y`, `CBC/ECB/HMAC/MD5/SHA1/SHA256=y` | Added **`CRYPTO_GCM=y`**, **`CRYPTO_AES_ARM=y`** | `DM_VERITY` off (unlocked bootloader). |
| `XFRM_USER` | `# not set` (`XFRM=y`, `INET_AH=y`, `INET_ESP=y`, `NET_KEY=y`) | `# not set` | **Minor gap vs stock** (stock had `xfrm_user`); consider enabling `CONFIG_XFRM_USER=y` if IPsec/VPN is required. |
| `FUSE_FS` / `SDCARD_FS` / `F2FS` / `SQUASHFS` | `FUSE_FS=y`, `SDCARD_FS` off, `F2FS` off, `SQUASHFS` off | Same (`FUSE_FS=y` only) | `Yanny57`'s `fs/sdcardfs` is Android 10 `esdfs`-style; FUSE is safer for Oreo 8.1. |
| `pstore` / `ramoops` | Absent | Uses `CONFIG_MTK_RAM_CONSOLE=y` (DRAM `@0x83F00000`, 1 MiB) | MTK equivalent to `ramoops`. |
| `CONFIG_SECURITY_PERF_EVENTS_RESTRICT` | Present in `ford_defconfig` | **Removed** (not defined in this kernel tree's Kconfig) | Clean defconfig with no dead symbol. |

---

## 5. Local Branch Commits & Exported Patches (`kernel_out/patches/`)

On branch `lineage-15.1-austin` (base `9e38cdd38cba7379d58fe192aec642060cd26f44`):

1. `788341bc` — `0001-connectivity-revert-firmware-paths-to-system-etc-fir.patch` (5.0 KB, SHA-256 `072b9862...`)
   - Reverts `Yanny57` commit `b5feb03c` across `wmt_conf.h`, `gl_init.c`, and `gl_kal.c` (`10` replacements) back to `/system/etc/firmware/` and `/etc/firmware/`.
2. `0b44eefa` — `0002-init-version-report-real-3.10.108-utsname-release-fo.patch` (1.6 KB, SHA-256 `27b7446f...`)
   - Removes `UTS_RELEASE_SPOOF "3.18.0-" UTS_RELEASE` from `init/version.c`.
3. `3a92ec66` — `0003-arm-configs-add-lineage_austin_defconfig-for-Lineage.patch` (92 KB, SHA-256 `ecfdad41...`)
   - Adds `arch/arm/configs/lineage_austin_defconfig` (exact delta vs `austin_defconfig` in `kernel_out/diff_austin_vs_lineage_austin.diff`, SHA-256 of defconfig `07adada1...`).
4. `212a48ad` — `0004-kbuild-use-quoted-includes-for-local-tpd.h-and-therm.patch` (1.5 KB, SHA-256 `10df9bc5...`)
   - Fixes `#include <tpd.h>` -> `#include "tpd.h"` (`arch/arm/mach-mt8127/ford/touchpanel/tpd_debug.c:7`) and `#include <thermal_core.h>` -> `#include "thermal_core.h"` (`drivers/thermal/virtual_sensor_cpufreq_cooling.c:32`), matching sibling files in both directories.

---

## 6. Build & `zImage` Verification Details

- **Build command** (WSL2 `Ubuntu-22.04`, in `/root/fire7-los15-kernel/mt8127-common`):
  ```bash
  export ARCH=arm
  export CROSS_COMPILE=/root/fire7-los15-kernel/toolchain/arm-eabi-4.8/bin/arm-eabi-
  make HOSTCFLAGS="-O2 -fcommon" lineage_austin_defconfig
  make -j$(nproc) HOSTCFLAGS="-O2 -fcommon" zImage
  ```
- **First pass** failed only on the 2 angle-bracket local includes (`tpd_debug.c`, `virtual_sensor_cpufreq_cooling.c`). **Second pass** (after patch `0004`) succeeded with `exit 0` in 1m32s (`kernel_out/build.log`, 106 KB).
- **Warnings**: `build.log` contains `0` `error:` lines, `2` assembler warnings (`arch/arm/kernel/entry-common.o`, `/tmp/cc7yS7pu.s:552: Warning: register range not in ascending order`), and `3` WSL2 `Clock skew detected` make warnings (plus their `modification time ... in the future` notices) during the incremental rebuild (`tpd_debug_no_response` and `virtual_sensor_cpufreq_cooling_init` were freshly built and confirmed in `System.map`, and `vmlinux` linked cleanly with zero missing symbols). *Note*: because pass 2 resumed from pass 1 objects, full pass-1 compiler warnings are not repeated in `build.log`.
- **Defconfig warnings** (inherited verbatim from upstream `austin_defconfig`): `override: reassigning to symbol THERMAL_GOV_STEP_WISE` (line 2075) and `MTK_WD_KICKER` (line 3310).
- **`zImage` binary verification**:
  - Size: `3,931,768` B (`3.75 MiB`), `Image`: `12,613,628` B (`12.03 MiB`), `vmlinux`: `113M`.
  - ARM `zImage` magic `@0x24`: `0x016f2818` (`start=0`, `end=3931768`), real XZ stream `@0x3cec` (`0x3c04` is a false magic match in the decompressor stub).
  - **All 40/40 `Image` string checks PASSED**: `/system/etc/firmware/` & `/etc/firmware/` present; `/odm/firmware/`, `/vendor/odm/firmware/`, `3.18.0-3.10`, and `sysvipc/msg` absent; `binder,hwbinder,vndbinder`, `Mali-450 MP`, all 6 LCM names, all 3 `goodix_967_*`, all 4 camera sensors, `kxtj2_1009`/`bma253`/`bma222`/`bma250`/`mc3410`, `bq24296`, `sn2871`, `TMP103`, `xt_qtaguid`, `rpfilter`, `cpuset`, `seccomp`, `zram`, `ksm`, `dm_crypt`, `mmap_rnd_bits`, `SELinux:  Initializing`, `WIFI_RAM_CODE`, `WMT_SOC.cfg` all present.
  - **`System.map` symbols confirmed**: `binder_ioctl`, `binder_transaction`, `mmap_rnd_bits` (3), `rpfilter_mt` (IPv4 + IPv6), `xt_qtaguid` (3), `sys_memfd_create`, `sys_getrandom`, `tpd_debug_no_response`, `virtual_sensor_cpufreq_cooling_init`, `devpts_new_index`, `selinux_init`, `mali_module_init`.
- **Boot image note (from #11 & #13)**: Build a **plain `ANDROID!` v0 `boot.img`** (NO 512 B MTK kernel/ramdisk header — `cm14`'s `mkbootimg.mk` is dead boilerplate), using `--base 0x80000000 --pagesize 2048 --kernel_offset 0x00008000 --ramdisk_offset 0x04000000 --second_offset 0x00f00000 --tags_offset 0x00000100`, and flash only via TWRP on `amonet`-unlocked `austin`.

---

## 7. Remaining Risks / Follow-ups for Hardware Bring-Up

1. **Runtime boot untested**: No unlocked physical `austin` device is connected. First hardware boot should verify:
   - LK cmdline behavior (`androidboot.hardware=mt8127 androidboot.selinux=permissive` appended vs overridden).
   - `PM` synchronous `"mem"` suspend (`36437007`) interaction with Oreo 8.1 `libsuspend` / HWC1 `MTKFB_POWEROFF`/`ON`.
   - `Goodix 967` touch, all LCM/camera variants on the target unit, `MT6627` Wi-Fi/BT firmware loading from `/system/etc/firmware/`, and `libMali.so` `r4p0-00rel0` handshake (`API_VERSION=401`).
2. **Optional `CONFIG_XFRM_USER=y`**: Enable if Oreo 8.1 IPsec/VPN (`netd` `xfrm`) is needed.
3. **Optional `CONFIG_MALI400` release flag**: Check whether `BUILD=debug` in `__malidrv_build_info.c` affects performance or log spam.
4. **Full clean rebuild warning audit**: Run `make mrproper` + clean full build log capture inside a full LineageOS 15.1 build tree to confirm zero hidden compiler warnings and eliminate WSL2 clock-skew messages.
