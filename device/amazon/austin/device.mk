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

# Device-specific overlay (portrait 600x1024, rot=0, DPI 160)
DEVICE_PACKAGE_OVERLAYS += device/amazon/austin/overlay

# Inherit common MT8127 product configuration
$(call inherit-product, device/amazon/mt8127-common/mt8127.mk)

# Inherit austin-specific proprietary blobs (libasp, libcjson, libcam.paramsmgr,
# libcameracustom, audio-algorithms, smartvolume/austin, thermal.policy.conf)
$(call inherit-product-if-exists, vendor/amazon/austin/austin-vendor.mk)
