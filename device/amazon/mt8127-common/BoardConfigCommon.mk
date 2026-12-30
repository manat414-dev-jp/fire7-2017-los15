#
# Copyright (C) 2017-2018 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

DEVICE_COMMON := device/amazon/mt8127-common
KERNEL_COMMON := kernel/amazon/mt8127-common
VENDOR_COMMON := vendor/amazon/mt8127-common

# Inherit from the proprietary common config if extracted locally
-include $(VENDOR_COMMON)/BoardConfigVendor.mk

# Platform
TARGET_BOARD_PLATFORM := mt8127
TARGET_BOARD_PLATFORM_GPU := mali-450mp4
BOARD_HAS_MTK_HARDWARE := true
MTK_HARDWARE := true

# Architecture (32-bit ARMv7 Cortex-A7 only; stock abilist64 is empty)
TARGET_ARCH := arm
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_VARIANT := cortex-a7
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
TARGET_CPU_SMP := true
ARCH_ARM_HAVE_TLS_REGISTER := true
ARCH_ARM_HAVE_NEON := true

# Non-Treble Oreo 8.1 (keeps stock GPT layout; /vendor -> /system/vendor symlink)
# PRODUCT_FULL_TREBLE_OVERRIDE is intentionally unset (LOS 15.1 defaults to
# PRODUCT_FULL_TREBLE := false and PRODUCT_COMPATIBILITY_MATRIX_LEVEL := legacy).
TARGET_USES_64_BIT_BINDER := false

# Legacy VINTF manifest and device compatibility matrix
DEVICE_MANIFEST_FILE := $(DEVICE_COMMON)/manifest.xml
DEVICE_MATRIX_FILE := $(DEVICE_COMMON)/compatibility_matrix.xml

# Kernel & boot image parameters (verified from Fire OS 55.6.5.9 boot_header.json + lk.bin)
# Stock boot.img uses standard ANDROID! v0 header with NO 512-byte MTK headers
# (kernel_has_mtk_header=false, ramdisk_has_mtk_header=false; cm14 mkbootimg.mk is unused legacy).
# On amonet-unlocked austin, microloader occupies 0x0..0x3FF and shifts ANDROID! to 0x400..0x7FF,
# so NEVER flash raw boot.img with dd/fastboot — always flash via TWRP zips.
BOARD_KERNEL_IMAGE_NAME := zImage
BOARD_KERNEL_BASE := 0x80000000
BOARD_KERNEL_PAGESIZE := 2048
# LK injects console=tty0 console=ttyMT3,921600n1 root=/dev/ram, androidboot.*, and lcm=.
# Keep androidboot.selinux=permissive during bring-up until sepolicy denials are cleared.
BOARD_KERNEL_CMDLINE := androidboot.hardware=mt8127 androidboot.selinux=permissive
BOARD_MKBOOTIMG_ARGS := --kernel_offset 0x00008000 --ramdisk_offset 0x04000000 --second_offset 0x00f00000 --tags_offset 0x00000100
TARGET_KERNEL_SOURCE := $(KERNEL_COMMON)
# Default defconfig (overridden by device BoardConfig.mk, e.g. lineage_austin_defconfig)
TARGET_KERNEL_CONFIG ?= lineage_austin_defconfig

# MT8127 3.10 kernel MUST be compiled with GCC 4.8; GCC 4.9+ resets early in boot.
TARGET_KERNEL_CROSS_COMPILE_PREFIX := arm-eabi-
KERNEL_TOOLCHAIN := $(CURDIR)/prebuilts/gcc/linux-x86/arm/$(TARGET_KERNEL_CROSS_COMPILE_PREFIX)4.8/bin

# Compiler flags for legacy MTK HALs/headers
# Removed for Oreo Soong/Make consistency (set per-module if needed):
# TARGET_GLOBAL_CFLAGS += -mfpu=neon -mfloat-abi=softfp -DREFRESH_RATE=60 -DMTK_HARDWARE -DADD_LEGACY_ACQUIRE_BUFFER_SYMBOL -DNO_SECURE_DISCARD
# TARGET_GLOBAL_CPPFLAGS += -mfpu=neon -mfloat-abi=softfp -DMTK_HARDWARE

# Linker / Memory / 1 GB Low-RAM & 1200 MiB /system budget
# Verified across all 487 /system .so files in Fire OS 55.6.5.9: ZERO DT_TEXTREL entries.
TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := false
MALLOC_SVELTE := true
# Keep dexpreopt disabled by default to stay comfortably inside the 1200 MiB /system partition
# on non-Treble 8 GB SKUs. Enable WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY after checking size.
WITH_DEXPREOPT ?= false

# Wi-Fi (MediaTek MT6627 / CONSYS_8127)
BOARD_WLAN_DEVICE := MediaTek
WPA_SUPPLICANT_VERSION := VER_0_8_X
BOARD_HOSTAPD_DRIVER := NL80211
BOARD_HOSTAPD_PRIVATE_LIB := lib_driver_cmd_mt66xx
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_mt66xx
WIFI_DRIVER_FW_PATH_PARAM := /dev/wmtWifi
WIFI_DRIVER_FW_PATH_AP := AP
WIFI_DRIVER_FW_PATH_STA := STA
WIFI_DRIVER_FW_PATH_P2P := P2P
WIFI_DRIVER_STATE_CTRL_PARAM := /dev/wmtWifi
WIFI_DRIVER_STATE_ON := 1
WIFI_DRIVER_STATE_OFF := 0

# Bluetooth (MediaTek MT6627 BTIF / /dev/stpbt)
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_MTK := true
BOARD_BLUETOOTH_DOES_NOT_USE_RFKILL := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := $(DEVICE_COMMON)/bluetooth

# Graphics (ARM Mali-450 MP Utgard, stock libMali.so r4p0-00rel0, GLES 2.0)
BOARD_EGL_CFG := $(DEVICE_COMMON)/configs/egl.cfg
BOARD_EGL_NEEDS_HANDLE_VALUE := true
USE_OPENGL_RENDERER := true
TARGET_USES_OVERLAY := true
TARGET_USES_ION := true
TARGET_USES_HWC2 := false
TARGET_DISPLAY_USE_RETIRE_FENCE := true
TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS := true
NUM_FRAMEBUFFER_SURFACE_BUFFERS := 3
BOARD_USES_LEGACY_MMAP := true
MAX_EGL_CACHE_KEY_SIZE := 12*1024
MAX_EGL_CACHE_SIZE := 1024*1024

# Camera (Legacy HAL1 only: libcam.device1.so; no HAL3 in stock)
TARGET_HAS_LEGACY_CAMERA_HAL1 := true
TARGET_NEEDS_LEGACY_CAMERA_HAL1_DYN_NATIVE_HANDLE := true
TARGET_USES_MEDIA_EXTENSIONS := true

# Audio (Oreo 8.1 XML audio policy)
USE_XML_AUDIO_POLICY_CONF := 1

# Filesystems & common partition flags (exact sizes set in device BoardConfig.mk)
BOARD_FLASH_BLOCK_SIZE := 131072
# Disabled: cache partition size not confirmed from physical GPT; match cm14
# BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE := ext4
TARGET_USERIMAGES_USE_EXT4 := true
BLOCK_BASED_OTA := true
# USB mass storage LUN sysfs path (TODO: verify exact musb instance path at runtime)
TARGET_USE_CUSTOM_LUN_FILE_PATH := /sys/devices/platform/mt_usb/musb-hdrc.0.auto/gadget/lun%d/file

# Shims (LOS 15.1 renamed LINKER_FORCED_SHIM_LIBS -> TARGET_LD_SHIM_LIBS)
# IMPORTANT: bionic/linker/linker.cpp:724 splits on " :", so NEVER join multiple shims
# with ":" — use separate space-separated target|shim entries.
# Audited against built out/target/product/austin/ ELFs (analysis/audit_shims_symbols.md).
TARGET_LD_SHIM_LIBS := \
    /system/lib/libaal.so|libshim_gui.so \
    /system/lib/libaal.so|libshim_skia.so \
    /system/lib/libasp.so|libshim_libbinder.so \
    /system/lib/libbinder.so|libshim_libbinder.so \
    /system/lib/libcam.client.so|libshim_libcamera.so \
    /system/lib/libcam_utils.so|libshim_libcamera.so \
    /system/lib/libcam.utils.sensorlistener.so|libshim_sensor.so \
    /system/lib/libcutils.so|libshim_cutils.so \
    /system/lib/libgui_ext.so|libshim_gui.so \
    /system/lib/liblog.so|libshim_liblog.so \
    /system/lib/libMtkOmxVdec.so|libshim_libcamera.so \
    /system/lib/libMtkOmxVenc.so|libshim_libcamera.so \
    /system/lib/libshowlogo.so|libshim_gui.so \
    /system/bin/amzn_dha_hmac|libshim_crypto.so \
    /system/bin/amzn_dha_tool|libshim_crypto.so \
    /system/vendor/lib/libwvm.so|libshim_libwvm.so \
    /system/vendor/lib/mediadrm/libwvdrmengine.so|libshim_crypto.so

# Recovery / TWRP common defaults (device-specific orientation/touch flags live in austin/BoardConfig.mk)
ifneq (,$(strip $(wildcard bootable/recovery-twrp/twrp.cpp)))
RECOVERY_VARIANT := twrp
endif
TW_EXCLUDE_MTP := false
RECOVERY_SDCARD_ON_DATA := true
TW_BRIGHTNESS_PATH := /sys/class/leds/lcd-backlight/brightness
TARGET_RECOVERY_LCD_BACKLIGHT_PATH := /sys/class/leds/lcd-backlight/brightness
RECOVERY_GRAPHICS_USE_LINELENGTH := true
RECOVERY_FSTAB_VERSION := 2

# SELinux & Seccomp (LOS 15.1 / Oreo 8.1)
BOARD_SEPOLICY_VERS := 27.0
BOARD_SEPOLICY_DIRS += $(DEVICE_COMMON)/sepolicy
BOARD_SECCOMP_POLICY += $(DEVICE_COMMON)/seccomp
# Note: SELINUX_IGNORE_NEVERALLOWS removed (unreferenced in LOS 15.1 and secilc -m passes
# cleanly with all plat + nonplat neverallows active).

# System properties (common loaded before device-specific system.prop)
TARGET_SYSTEM_PROP += $(DEVICE_COMMON)/system.prop

# Build guards
WITHOUT_CHECK_API := true
