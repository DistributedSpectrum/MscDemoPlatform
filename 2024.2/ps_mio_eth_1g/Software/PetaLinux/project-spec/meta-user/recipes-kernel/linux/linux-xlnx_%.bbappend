FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " file://bsp.cfg"
KERNEL_FEATURES:append = " bsp.cfg"
SRC_URI += "file://user_2025-07-28-18-46-00.cfg \
            file://user_2025-07-28-19-40-00.cfg \
            "

