# XC X-CYBER: the gtxcombo decoder ABI (/dev/amvideo_poll) needs the dvbmediasink with "add gtxcombo support",
# newer than the commit HD Satelit pins; the same commit as the XC OpenATV image. The HD Satelit patches are applied
# as one patch rebased on that commit (files/xc-hds-dvbmediasink-on-146a09a.patch).
FILESEXTRAPATHS:prepend:xcyber := "${THISDIR}/files:"
SRCREV:pn-gstreamer1.0-plugin-dvbmediasink:xcyber = "146a09a5032523c02c5b7ddf03cb4a67dee38ced"
SRC_URI:remove:xcyber = "file://0011-dvbaudiosink-aac-config-sbr.patch file://0001-dvbvideosink-evenimente-video-dupa-eos.patch \
    file://0002-dvbvideosink-avc3-fara-parametri-in-avcc.patch file://0012-dvbvideosink-avcc-complet-verificat.patch \
    file://0001-dvbaudiosink-dts-recodat-in-ac3.patch file://0011-dvbaudiosink-rate-standard.patch \
    file://0007-dvbvideosink-lungimi-nal-si-fara-pts.patch file://0008-dvbvideosink-camp-fara-pts-pastrat.patch"
SRC_URI:append:xcyber = " file://xc-hds-dvbmediasink-on-146a09a.patch"
PR:append:xcyber = ".xc2"
