SUMMARY = "Simple /dev/mem peek and poke utilities"
DESCRIPTION = "Minimal tools to read/write physical addresses via /dev/mem"
SECTION = "utils"
LICENSE = "CLOSED"

SRC_URI = " \
    file://peek.c \
    file://poke.c \
"

S = "${WORKDIR}"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} -o peek peek.c
    ${CC} ${CFLAGS} ${LDFLAGS} -o poke poke.c
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 peek ${D}${bindir}/msc-peek
    install -m 0755 poke ${D}${bindir}/msc-poke
}

FILES:${PN} += "${bindir}/peek ${bindir}/poke"
