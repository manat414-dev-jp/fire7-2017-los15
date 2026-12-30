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
VENDOR_COMMON := vendor/amazon/mt8127-common

# Common device overlay
DEVICE_PACKAGE_OVERLAYS += $(DEVICE_COMMON)/overlay

# Locales (comment out or switch to languages_default.mk if /system nears 1200 MiB)
$(call inherit-product, $(SRC_TARGET_DIR)/product/languages_full.mk)

# Screen density artwork
PRODUCT_AAPT_CONFIG := normal mdpi
PRODUCT_AAPT_PREF_CONFIG := mdpi

# Hardware permissions (verified strictly against stock Fire OS 55.6.5.9 /etc/permissions/)
# Omitted vs cm14: flash-autofocus, barometer, compass (had typo), light (empty in stock),
# gyroscope, proximity, stepcounter, stepdetector.
PRODUCT_COPY_FILES += \
    $(DEVICE_COMMON)/permissions/tablet_core_hardware.xml:system/etc/permissions/tablet_core_hardware.xml \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:system/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:system/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.camera.xml:system/etc/permissions/android.hardware.camera.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml \
    frameworks/native/data/etc/android.hardware.sensor.accelerometer.xml:system/etc/permissions/android.hardware.sensor.accelerometer.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:system/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.usb.host.xml:system/etc/permissions/android.hardware.usb.host.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:system/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.software.sip.voip.xml:system/etc/permissions/android.software.sip.voip.xml \
    frameworks/native/data/etc/android.software.webview.xml:system/etc/permissions/android.software.webview.xml

# Ramdisk / rootdir (built via rootdir/Android.mk prebuilts)
PRODUCT_PACKAGES += \
    enableswap.sh \
    fstab.mt8127 \
    init.mt8127.rc \
    init.mt8127.usb.rc \
    init.recovery.mt8127.rc \
    ueventd.mt8127.rc

# Media, Audio, Wi-Fi, Bluetooth, Firmware config, Input & Seccomp configs
PRODUCT_COPY_FILES += \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:system/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:system/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video_le.xml:system/etc/media_codecs_google_video_le.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video.xml:system/etc/media_codecs_google_video.xml \
    $(DEVICE_COMMON)/configs/egl.cfg:system/lib/egl/egl.cfg \
    $(DEVICE_COMMON)/configs/media_codecs.xml:system/etc/media_codecs.xml \
    $(DEVICE_COMMON)/configs/media_codecs_performance.xml:system/etc/media_codecs_performance.xml \
    $(DEVICE_COMMON)/configs/media_profiles.xml:system/etc/media_profiles.xml \
    $(DEVICE_COMMON)/configs/media_profiles.xml:system/etc/media_profiles_V1_0.xml \
    $(DEVICE_COMMON)/configs/mtk_omx_core.cfg:system/etc/mtk_omx_core.cfg \
    $(DEVICE_COMMON)/configs/audio_effects.conf:system/etc/audio_effects.conf \
    $(DEVICE_COMMON)/configs/audio_effects.conf:system/vendor/etc/audio_effects.conf \
    $(DEVICE_COMMON)/configs/audio_policy_configuration.xml:system/etc/audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/a2dp_audio_policy_configuration.xml:system/etc/a2dp_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/usb_audio_policy_configuration.xml:system/etc/usb_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:system/etc/r_submix_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:system/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:system/etc/default_volume_tables.xml \
    $(DEVICE_COMMON)/configs/WMT_SOC.cfg:system/etc/firmware/WMT_SOC.cfg \
    $(DEVICE_COMMON)/configs/wifi/wpa_supplicant.conf:system/etc/wifi/wpa_supplicant.conf \
    $(DEVICE_COMMON)/configs/wifi/wpa_supplicant_overlay.conf:system/etc/wifi/wpa_supplicant_overlay.conf \
    $(DEVICE_COMMON)/configs/wifi/p2p_supplicant_overlay.conf:system/etc/wifi/p2p_supplicant_overlay.conf \
    $(DEVICE_COMMON)/configs/bluetooth/bt_did.conf:system/etc/bluetooth/bt_did.conf \
    $(DEVICE_COMMON)/configs/bluetooth/bt_stack.conf:system/etc/bluetooth/bt_stack.conf \
    $(DEVICE_COMMON)/configs/keylayout/ACCDET.kl:system/usr/keylayout/ACCDET.kl \
    $(DEVICE_COMMON)/configs/keylayout/lightning-device.kl:system/usr/keylayout/lightning-device.kl \
    $(DEVICE_COMMON)/configs/idc/amazon_touch.idc:system/usr/idc/amazon_touch.idc \
    $(DEVICE_COMMON)/configs/idc/lightning-device.idc:system/usr/idc/lightning-device.idc \
    $(DEVICE_COMMON)/seccomp/mediacodec-seccomp.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/mediacodec.policy

# Note: Wi-Fi NVRAM calibration files (WIFI / WIFI_CUSTOM) are intentionally not bundled
# as binaries in this tree; nvram_daemon initializes /data/nvram/APCFG/APRDEB/ at boot.

# LineageOS 15.1 (Android 8.1) HIDL HALs for legacy non-Treble 32-bit MT8127
# ConfigStore (mandatory in Oreo 8.1 for SurfaceFlinger)
PRODUCT_PACKAGES += \
    android.hardware.configstore@1.0-service

# Audio (@2.0 passthrough; legacy audio.primary.mt8127.so from local stock dump)
PRODUCT_PACKAGES += \
    android.hardware.audio@2.0-impl \
    android.hardware.audio.effect@2.0-impl \
    audio.a2dp.default \
    audio.r_submix.default \
    audio.usb.default \
    audio_policy.stub \
    libalsautils \
    libaudio-resampler \
    libtinyalsa \
    libtinycompress \
    libtinyxml

# Bluetooth (@1.0 passthrough; legacy libbt-vendor.so / libbluetooth_mtk.so)
PRODUCT_PACKAGES += \
    android.hardware.bluetooth@1.0-impl \
    bluetooth.default

# Camera (HAL1 legacy/0)
PRODUCT_PACKAGES += \
    android.hardware.camera.provider@2.4-impl \
    camera.device@1.0-impl

# DRM (Widevine L3 + PlayReady via legacy blobs; no hardware gatekeeper in stock)
PRODUCT_PACKAGES += \
    android.hardware.drm@1.0-impl \
    android.hardware.drm@1.0-service

# Graphics / Display (allocator/mapper MUST be passthrough arch="32" on Mali-450 r4p0;
# composer@2.1 omitted because TARGET_USES_HWC2 := false compiles SurfaceFlinger_hwc1,
# which opens hwcomposer.mt8127.so directly — running both double-opens the HWC 1.3 HAL)
PRODUCT_PACKAGES += \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.mapper@2.0-impl \
    libion

# Keymaster (@3.0 passthrough; Oreo 8.1 gatekeeperd provides software gatekeeper fallback)
PRODUCT_PACKAGES += \
    android.hardware.keymaster@3.0-impl

# Lights (open-source liblights/lights.c)
PRODUCT_PACKAGES += \
    android.hardware.light@2.0-impl \
    lights.mt8127

# Memtrack
PRODUCT_PACKAGES += \
    android.hardware.memtrack@1.0-impl

# Power
PRODUCT_PACKAGES += \
    android.hardware.power@1.0-impl \
    power.default

# RenderScript (passthrough arch="32")
PRODUCT_PACKAGES += \
    android.hardware.renderscript@1.0-impl

# Sensors
PRODUCT_PACKAGES += \
    android.hardware.sensors@1.0-impl

# USB HAL: LOS 15.1 ships android.hardware.usb@1.0-service (no .basic variant), which only
# monitors Type-C /sys/class/dual_role_usb/. Intentionally omitted on micro-USB austin
# (gadget switching is handled directly via init.mt8127.usb.rc).

# Wi-Fi (MT6627 / conn_soc; media.omx@1.0 is provided by Oreo frameworks/av media.codec)
PRODUCT_PACKAGES += \
    android.hardware.wifi@1.0-service \
    lib_driver_cmd_mt66xx \
    libwifi-hal-mt66xx \
    libwpa_client \
    hostapd \
    wpa_supplicant \
    wificond

# Health (Oreo 8.1 uses healthd + libhealthd.lineage, NOT health@2.1)
PRODUCT_PACKAGES += \
    libhealthd.lineage

# Open-source ABI shims for legacy Fire OS 5.1.1 (API 22) MTK/Amazon blobs
PRODUCT_PACKAGES += \
    libshim_cutils \
    libshim_libbinder \
    libshim_libcamera \
    libshim_sensor \
    libshim_gui \
    libshim_skia \
    libshim_crypto \
    libshim_liblog \
    libshim_libwvm

# Network & IPv6 tethering
PRODUCT_PACKAGES += \
    netd \
    ebtables \
    ethertypes

# Build timestamp override
PRODUCT_BUILD_PROP_OVERRIDES += BUILD_UTC_DATE=0

# Recovery/early-boot USB & FunctionFS defaults (available before /system is mounted)
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    ro.usb.vid=18d1 \
    ro.usb.pid.adb=4ee7 \
    sys.usb.ffs.aio_compat=true \
    persist.adb.nonblocking_ffs=0

# 1 GB RAM / Low-RAM tuning
# Place Dalvik heap overrides BEFORE go_defaults.mk because build.prop keeps the FIRST
# occurrence of duplicate keys. Dropped tablet-7in-hdpi-1024-dalvik-heap.mk (80m/384m),
# which previously shadowed our stock-matched 96m/256m tuning.
PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.low_ram=true \
    dalvik.vm.heapstartsize=8m \
    dalvik.vm.heapgrowthlimit=96m \
    dalvik.vm.heapsize=256m \
    dalvik.vm.heaptargetutilization=0.75 \
    dalvik.vm.heapminfree=512k \
    dalvik.vm.heapmaxfree=8m

$(call inherit-product-if-exists, build/target/product/go_defaults.mk)

# Inherit proprietary common makefile if extracted locally
$(call inherit-product-if-exists, $(VENDOR_COMMON)/mt8127-common-vendor.mk)
