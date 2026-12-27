# XC X-CYBER: the Amlogic frame input decoder and the kernel AV sync (lib/dvb/videoswdemux, avsync_core), with the
# Amlogic uapi headers of the kernel (amvideo.h, amvdec_ioc.h)
CPPFLAGS:append:xcyber = " -DGTX_DVB_AV -idirafter ${STAGING_KERNEL_DIR}/common_drivers/include/uapi/amlogic"
do_compile[depends] += "${@'virtual/kernel:do_shared_workdir' if d.getVar('MACHINE') == 'xcyber' else ''}"
PR:append:xcyber = ".xc1"

# XC: the version of the package must grow with every XC update. The recipe sets git60 (its UPD2 rule) and the git hash
# after it compares as a number or text, so a later XC commit can come out older (7bac5ff226 < 05592f019d). As the recipe
# does for its own updates, the number before the hash grows: 6001, 6002, ... at each XC update (the beta image has git60).
XC_E2_UPDATE = "6003"
python package_setup_pkgv:append:xcyber() {
    v = d.getVar('PKGV', False)
    d.setVar('PKGV', v.replace('+git60+', '+git%s+' % d.getVar('XC_E2_UPDATE'), 1))
}
