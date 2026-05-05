SUMMARY = "ICM-42688 I2C Linux Kernel Driver"
DESCRIPTION = "Out-of-tree kernel module driver for InvenSense ICM-42688 6-axis IMU sensor over I2C bus"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

inherit module

SRC_URI = " \
    file://icm42688.c \
    file://icm42688.h \
    file://Makefile \
"

S = "${WORKDIR}"

# The module will be auto-loaded at boot
KERNEL_MODULE_AUTOLOAD += "icm42688"

RM_WORK_EXCLUDE += "icm42688"
