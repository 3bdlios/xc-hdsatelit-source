# XC X-CYBER (aarch64): the browser plays video through the board decoder like the arm receivers.
# The arm patch set and GStreamer options, without the 32-bit JIT patches and without hds-ocdm/Thunder (arm only).
# Patch 0037 is applied on every target but changes GStreamerQuirkHdsDvb, which only these patches add.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI:append:aarch64 = " \
    file://0008-GStreamer-require-gl-and-mpegts-only-when-their-options-are-on.patch \
    file://0009-GStreamer-add-the-hdsdvb-quirk-for-the-board-decoder-of-satellite-receivers.patch \
    file://0010-GStreamer-punch-the-video-hole-when-painting-without-compositing.patch \
    file://0011-GStreamer-hdsdvb-stops-decodebin3-at-the-caps-of-the-board-sinks.patch \
    file://0012-GStreamer-hdsdvb-board-sinks-preroll-e2-async-for-playbin3-and-MSE.patch \
    file://0036-GStreamer-hdsdvb-keep-the-position-at-the-seek-target-until-the-board-shows-a-new-picture.patch \
    file://xc-0037-GStreamer-shared-decoder-registry.patch \
    file://0038-GStreamer-stop-board-pipelines-before-browser-exit.patch \
    file://0013-GStreamer-hdsdvb-no-preroll-in-legacy-playbin-and-no-pause-for-buffering.patch \
"
# 0037 needs the hdsdvb files of 0009-0013: it comes again (under another name) after them, in the arm order.
SRC_URI:remove:aarch64 = "file://0037-GStreamer-shared-decoder-registry.patch"
DEPENDS:append:aarch64 = " gstreamer1.0 gstreamer1.0-plugins-base"
EXTRA_OECMAKE:remove:aarch64 = "-DUSE_GSTREAMER=OFF -DENABLE_VIDEO=OFF"
EXTRA_OECMAKE:append:aarch64 = " \
    -DUSE_GSTREAMER=ON \
    -DENABLE_VIDEO=ON \
    -DENABLE_MEDIA_SOURCE=ON \
    -DUSE_GSTREAMER_GL=OFF \
    -DUSE_GSTREAMER_MPEGTS=OFF \
    -DUSE_GSTREAMER_WEBRTC=OFF \
"
RDEPENDS:${PN}:append:aarch64 = " \
    gstreamer1.0-plugins-base-app \
    gstreamer1.0-plugins-base-playback \
    gstreamer1.0-plugins-base-typefindfunctions \
    gstreamer1.0-plugins-base-audioconvert \
    gstreamer1.0-plugins-base-audioresample \
    gstreamer1.0-plugins-base-volume \
    gstreamer1.0-plugins-good-isomp4 \
    gstreamer1.0-plugins-good-matroska \
    gstreamer1.0-plugins-good-audioparsers \
    gstreamer1.0-plugins-good-id3demux \
    gstreamer1.0-plugins-bad-videoparsersbad \
"
PR:append:aarch64 = ".xc1"
# The recipe's do_install removes ${libdir}/cmake (left by the bundled mimalloc on the other targets); on aarch64 it is
# never created and rmdir fails: create it empty first, the recipe removes it again.
do_install:prepend:aarch64() {
    install -d ${D}${libdir}/cmake
}
