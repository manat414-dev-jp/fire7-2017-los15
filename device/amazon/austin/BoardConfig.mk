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

# Kernel (matches kernel-author coordination: lineage_austin_defconfig)
TARGET_KERNEL_CONFIG := lineage_austin_defconfig

# Inherit common MT8127 configuration
-include device/amazon/mt8127-common/BoardConfigCommon.mk

# Device-specific system properties (appended after mt8127-common/system.prop)
TARGET_SYSTEM_PROP += device/amazon/austin/system.prop

# Inherit proprietary austin overrides if extracted locally
-include vendor/amazon/austin/BoardConfigVendor.mk

# Device identity / OTA assert
TARGET_OTA_ASSERT_DEVICE := austin
TARGET_BOOTLOADER_BOARD_NAME := austin

# Exact stock /system partition size from Fire OS 55.6.5.9 ext4 superblock (307200 * 4096)
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1258291200

# boot / recovery GPT partition sizes: 16 MiB matches MT8127 Fire 7 layout (ford_repart.c kFixed,
# cm14/chaosmaster austin; physical austin GPT dump not in local refs).
# Stock boot.img = 4,857,856 B, patched stock recovery = 5,316,608 B.
BOARD_BOOTIMAGE_PARTITION_SIZE := 16777216
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 16777216

# Approximate 8 GB SKU userdata size (resized on boot via /system/bin/ext4_resize)
BOARD_USERDATAIMAGE_PARTITION_SIZE := 6227082752

# TWRP / Recovery (austin is portrait 600x1024, ro.sf.hwrotation=0 — NOT ford's landscape 270)
DEVICE_RESOLUTION := 600x1024
TW_THEME := portrait_mdpi
# TODO: Verify Goodix gt91xx touch axis orientation inside TWRP on real austin hardware.
# RECOVERY_TOUCHSCREEN_SWAP_XY := false
# RECOVERY_TOUCHSCREEN_FLIP_X := false
# BOARD_HAS_FLIPPED_SCREEN := false
