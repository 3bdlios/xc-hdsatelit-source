SUMMARY = "XC X-CYBER names on the receiver information files for HD Satelit"
DESCRIPTION = "Binds /etc/xc/boxtype, model and compatible over /proc/stb/info and the device tree compatible list \
at the start, so HD Satelit shows the XC X-CYBER names; the drivers keep the kernel values."
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"
PR = "r0"
COMPATIBLE_MACHINE = "xcyber"
SRC_URI = "file://xc-identity"
S = "${UNPACKDIR}"
inherit update-rc.d
INITSCRIPT_NAME = "xc-identity"
INITSCRIPT_PARAMS = "start 03 S ."
do_install() {
	install -Dm0755 ${S}/xc-identity ${D}${sysconfdir}/init.d/xc-identity
	install -d ${D}${sysconfdir}/xc
	echo xcyber > ${D}${sysconfdir}/xc/boxtype
	echo xcyber > ${D}${sysconfdir}/xc/model
	printf 'xconn,x-cyber\0amlogic,g12a\0' > ${D}${sysconfdir}/xc/compatible
}
FILES:${PN} = "${sysconfdir}/init.d/xc-identity ${sysconfdir}/xc"
