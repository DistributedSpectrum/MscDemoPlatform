SUMMARY = "Set MTU 9000 and rename eth0->end1 via systemd .link"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://10-jumbo-end1.link \
           file://10-jumbo-end2.link \
          "

S = "${WORKDIR}"

inherit allarch

do_install() {
    install -d ${D}${sysconfdir}/systemd/network
    install -m 0644 ${WORKDIR}/10-jumbo-end1.link ${D}${sysconfdir}/systemd/network/10-jumbo-end1.link
    install -m 0644 ${WORKDIR}/10-jumbo-end2.link ${D}${sysconfdir}/systemd/network/10-jumbo-end2.link
}

FILES:${PN} += "${sysconfdir}/systemd/network/10-jumbo.link"

