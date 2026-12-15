#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# Inherit from sdm660-common
$(call inherit-product, device/xiaomi/sdm660-common/sdm660.mk)

# Setup dalvik vm configs
$(call inherit-product, frameworks/native/build/phone-xhdpi-4096-dalvik-heap.mk)

# Overlays
DEVICE_PACKAGE_OVERLAYS += \
    $(LOCAL_PATH)/overlay \
    $(LOCAL_PATH)/overlay-custom

# Audio
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/audio/audio_platform_info.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_platform_info_intcodec.xml \
    $(LOCAL_PATH)/audio/mixer_paths.xml:$(TARGET_COPY_OUT_VENDOR)/etc/mixer_paths.xml \
    $(LOCAL_PATH)/audio/sound_trigger_mixer_paths.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_mixer_paths.xml \
    $(LOCAL_PATH)/audio/sound_trigger_platform_info.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_platform_info.xml

# Boot animation
TARGET_SCREEN_HEIGHT := 2160
TARGET_SCREEN_WIDTH := 1080

# Camera: QCamera2 HAL built from source (hardware/qcom-caf/sdm660/camera),
# with the CAF mm-camera blobs from LA.UM.9.11.r1-03900-NICOBAR.0
PRODUCT_PACKAGES += \
    camera.sdm660 \
    libmmcamera_interface \
    libmmjpeg_interface \
    libqomx_core

# Consumerir
BOARD_HAVE_IR := true

# Haters gonna hate..
PRODUCT_CHARACTERISTICS := nosdcard

# Init
PRODUCT_PACKAGES += \
    wayne-common.init.device.rc

# Sensors: hide the SSC device orientation sensor, so auto-rotate uses the
# framework's accelerometer judge (hysteresis, settle time) instead
PRODUCT_PACKAGES += \
    sensors.wayne_filter \
    sensors_hals.conf

# USB
PRODUCT_PACKAGES += \
    android.hardware.usb-service.qti

# Inherit the proprietary files
$(call inherit-product, vendor/xiaomi/wayne-common/wayne-common-vendor.mk)
