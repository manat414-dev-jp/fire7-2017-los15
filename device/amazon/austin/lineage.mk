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

# Inherit AOSP base tablet configuration (32-bit)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base.mk)

# Inherit austin device configuration (includes mt8127-common)
$(call inherit-product, device/amazon/austin/device.mk)

# Inherit LineageOS 15.1 Wi-Fi-only tablet configuration
$(call inherit-product, vendor/lineage/config/common_full_tablet_wifionly.mk)

PRODUCT_CHARACTERISTICS := tablet
TARGET_SCREEN_WIDTH := 600
TARGET_SCREEN_HEIGHT := 1024

PRODUCT_NAME := lineage_austin
PRODUCT_DEVICE := austin
PRODUCT_BRAND := Amazon
PRODUCT_MANUFACTURER := Amazon
# Stock Fire OS 55.6.5.9 build.prop omits ro.product.model (init.mt8127usb.rc uses "Fire";
# retail SKU name "KFAUWI" is non-stock). Override here only if desired.
PRODUCT_MODEL := Fire
PRODUCT_RELEASE_NAME := austin

# Match stock Fire OS 55.6.5.9 fingerprint (LVY48F)
PRODUCT_BUILD_PROP_OVERRIDES += \
    PRIVATE_BUILD_DESC="austin-user 5.1.1 LVY48F 55.6.5.9_user_659664620 release-keys"

BUILD_FINGERPRINT := Amazon/austin/austin:5.1.1/LVY48F/55.6.5.9_user_659664620:user/release-keys
