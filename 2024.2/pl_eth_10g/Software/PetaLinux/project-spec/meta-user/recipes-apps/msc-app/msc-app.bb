SUMMARY = "msc-services app"
LICENSE = "CLOSED"
LIC_FILES_CHKSUM = "file://LICENSE.txt;md5=59905deb64d89847d5ab59abaaee4558"

SRC_URI = "gitsm://git@github.com/DistributedSpectrum/msc-services.git;protocol=ssh;branch=dev/bradigration;"
SRC_URI += "file://LICENSE.txt"

CONFFILES:${PN} += "${sysconfdir}/msc-gps/config.json"
CONFFILES:${PN} += "${sysconfdir}/msc-sdr/config.json"

#SRCREV = "${AUTOREV}"
SRCREV = "ae145639c4c073102dc04463799e17c595e77e67"

S = "${WORKDIR}/git"

inherit cmake pkgconfig systemd

DEPENDS += "protobuf protobuf-native zeromq protobuf czmq libeigen"

EXTRA_OECMAKE += "-DYOCTO=ON"

SYSTEMD_SERVICE:${PN} = "msc-sdr.service msc-gps.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/gps/msc-gps ${D}${bindir}/msc-gps
    install -m 0755 ${B}/sdr/sdr_main ${D}${bindir}/msc-sdr

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/sdr/systemd/msc-sdr.service ${D}${systemd_system_unitdir}/msc-sdr.service
    install -m 0644 ${S}/gps/msc-gps.service ${D}${systemd_system_unitdir}/msc-gps.service

    install -d ${D}${sysconfdir}/msc-sdr
    install -m 0644 ${S}/sdr/config/config.json ${D}${sysconfdir}/msc-sdr/config.json
    install -m 0644 ${S}/sdr/config/mission.json ${D}${sysconfdir}/msc-sdr/mission.json

    install -d ${D}${sysconfdir}/msc-gps
    install -m 0644 ${S}/gps/config.json ${D}${sysconfdir}/msc-gps/config.json

    
}

