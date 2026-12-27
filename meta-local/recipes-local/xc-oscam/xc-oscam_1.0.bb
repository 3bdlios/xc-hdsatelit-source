SUMMARY = "XC: OSCam 11.726 and OSCam emu for the XCONN X-CYBER"
DESCRIPTION = "The softcams of the XC images (OpenATV slot): OSCam 11.726 ICAM and OSCam emu, the emulator keys, \
the web interface on port 8888 and a clean configuration without any server account. One instance per softcam."
LICENSE = "GPL-3.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-3.0-only;md5=c79ff39f19dfec6d293b95dea7b07891"
PR = "r0"

SRC_URI = "file://usr/bin/OSCam_11.726-r798 file://usr/bin/oscam-emu \
	file://usr/lib/libcrypto.so.1.0.2 file://usr/lib/libssl.so.1.0.2 \
	file://init/softcam.OSCam_11.726-r798 file://init/softcam.oscamemu \
	file://etc/tuxbox/config/oscam.conf file://etc/tuxbox/config/oscam.dvbapi file://etc/tuxbox/config/oscam.server \
	file://etc/tuxbox/config/oscam.user file://etc/tuxbox/config/oscam.services file://etc/tuxbox/config/oscam.provid \
	file://etc/tuxbox/config/oscam.srvid2 file://etc/tuxbox/config/SoftCam.Key"
S = "${UNPACKDIR}"

# prebuilt aarch64 binaries
INHIBIT_PACKAGE_STRIP = "1"
INHIBIT_SYSROOT_STRIP = "1"
INSANE_SKIP:${PN} = "already-stripped ldflags file-rdeps"
RDEPENDS:${PN} = "libcurl libusb1"

do_install() {
	install -d ${D}${bindir} ${D}${libdir}/xc-oscam ${D}${sysconfdir}/init.d ${D}${sysconfdir}/tuxbox/config
	install -m 0755 ${S}/usr/bin/OSCam_11.726-r798 ${S}/usr/bin/oscam-emu ${D}${bindir}/
	# the old OpenSSL of the OSCam build, away from the libraries of the system
	install -m 0755 ${S}/usr/lib/libcrypto.so.1.0.2 ${S}/usr/lib/libssl.so.1.0.2 ${D}${libdir}/xc-oscam/
	ln -sf libcrypto.so.1.0.2 ${D}${libdir}/xc-oscam/libcrypto.so.1.0.0
	ln -sf libssl.so.1.0.2 ${D}${libdir}/xc-oscam/libssl.so.1.0.0
	install -m 0755 ${S}/init/softcam.OSCam_11.726-r798 ${S}/init/softcam.oscamemu ${D}${sysconfdir}/init.d/
	for f in oscam.conf oscam.dvbapi oscam.server oscam.user oscam.services oscam.provid oscam.srvid2 SoftCam.Key; do
		install -m 0644 ${S}/etc/tuxbox/config/$f ${D}${sysconfdir}/tuxbox/config/
	done
}

FILES:${PN} = "${bindir} ${libdir}/xc-oscam ${sysconfdir}/init.d ${sysconfdir}/tuxbox/config"
CONFFILES:${PN} = "${sysconfdir}/tuxbox/config/oscam.conf ${sysconfdir}/tuxbox/config/oscam.dvbapi \
	${sysconfdir}/tuxbox/config/oscam.server ${sysconfdir}/tuxbox/config/oscam.user ${sysconfdir}/tuxbox/config/SoftCam.Key"
# the libraries of the OSCam build are private: not a provider for the rest of the image
PRIVATE_LIBS:${PN} = "libcrypto.so.1.0.0 libssl.so.1.0.0 libcrypto.so.1.0.2 libssl.so.1.0.2"

# the first install picks OSCam 11.726 when no softcam was chosen; a choice made by the user stays
pkg_postinst:${PN}() {
	if [ -z "$D" ]; then
		[ "$(readlink /etc/init.d/softcam)" = softcam.None ] || [ ! -e /etc/init.d/softcam ] && ln -sf softcam.OSCam_11.726-r798 /etc/init.d/softcam
	else
		[ "$(readlink $D/etc/init.d/softcam)" = softcam.None ] || [ ! -e $D/etc/init.d/softcam ] && ln -sf softcam.OSCam_11.726-r798 $D/etc/init.d/softcam
	fi
	true
}
