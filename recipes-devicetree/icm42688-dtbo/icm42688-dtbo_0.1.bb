SUMMARY = "ICM-42688 Device Tree Overlay"
DESCRIPTION = "Compiles the device tree overlay for the InvenSense ICM-42688 IMU"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://icm42688-overlay.dts"

S = "${WORKDIR}"

DEPENDS += "dtc-native"

do_compile() {
    dtc -@ -O dtb -o ${S}/icm42688-overlay.dtbo ${S}/icm42688-overlay.dts
}

do_install() {
    install -d ${D}/boot/devicetree
    install -m 0644 ${S}/icm42688-overlay.dtbo ${D}/boot/devicetree/
}

FILES:${PN} += "/boot/devicetree/icm42688-overlay.dtbo"
