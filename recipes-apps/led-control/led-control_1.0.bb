SUMMARY = "LED control app"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=bc79fff2fb25be656d5a280e837b9fd3"

SRC_URI = "file://led_on.cpp \
           file://LICENSE"

S = "${WORKDIR}"

do_compile() {
    ${CXX} ${CXXFLAGS} ${LDFLAGS} -o led_on led_on.cpp
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 led_on ${D}${bindir}/led_on
}
