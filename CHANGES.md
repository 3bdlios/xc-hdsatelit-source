# XC changes to HD Satelit 0.8.0 (XCONN X-CYBER)

All changes are limited to this receiver: behind `#ifdef GTX_DVB_AV` (C/C++, set by the `enigma2-hdsatelit` bbappend
of the `xcyber` machine), behind `machine=xcyber` in the rules file (shell), or behind the XC boot drive
(`/run/xc-boot/xc/raw-kernel-v1`, Python and `menu.xml`). The other receivers build and run as before. Every changed
or added file carries the notice "Modified for the XCONN X-CYBER (XC drivers, Amlogic S905X3), December 2026".

## enigma2 (`patches/enigma2/`, 30 commits on `v0.8.0-s4`)

Video and audio on the Amlogic decoder of the XC drivers:

- `lib/dvb/videoswdemux.*`, `lib/dvb/avsync_core.*` (new): the main decoder takes the video from a TS tap of the
  demux (frame input of the Amlogic decoder), the kernel AV sync runs in PCR master mode.
- `lib/dvb/decoder.*`: decoder 0 without `video0` (frame input), picture attributes polled from sysfs, pause by
  `AMSTREAM_IOC_VPAUSE`, the PCR kept on decoder 0, trick mode (key frames in free run) while winding.
- `lib/dvb/demux.*`: the recording PIDs are added before the read thread starts (the start of the timeshift took
  ~26 s: a blocking read on the PAT alone held the filter lock).
- `lib/dvb/dvb.*`: a file is fed to the memory DVR at its own rate, from its PCRs (the timeshift ran to its end in a
  second and went live); winding steps paced by the stream time they cover; pause of the file push.
- `lib/service/servicedvb.cpp`: timeshift pause and seek on the frame input decoder; 2x..8x winding by skipping (no
  decoder fast forward); a scrambled live service is registered again with the softcam when an audio plugin gives the
  TV sound back (the descrambler lost the audio PID).
- `lib/dvb/pmt.*`: `reregisterCAService()` for the line above.
- `lib/dvb/volume.cpp`: volume and mute on the ALSA `Master` control and the mute switches of the chip outputs
  (the audio daemon of the board applies `Master`; `AUDIO_SET_MIXER` does not reach it).
- `lib/gui/evideo.cpp`: the window of the main picture (channel list preview) on `/sys/class/video/axis`, in pixels
  of the HDMI mode (no `/proc/stb/vmpeg/0/dst_*`).
- `lib/python/Components/VideoOutput.py`: HDMI mode by `xc-hdmimode`, zap mode (black screen or last picture) by
  `/sys/class/video/blackout_policy` (no `/proc/stb/video/videomode`).
- `lib/driver/rcmapper.cpp`, `data/keymap.xml`: the play/pause key of the XC remotes.

Start, multiboot and updates:

- `tools/enigma2.sh.in`: the model guard reads the slot, kernel, partitions, label, board and model of the XCONN
  X-CYBER (it starts from a USB/SD drive with `root=UUID=` and the kernel on `kernel_part=`); the audio plugins get
  `libxc-alsa-hdmi` (they open ALSA device 0, which does not reach HDMI on this board).
- `data/menu.xml`, `lib/python/Components/SystemInfo.py` (`XCBootDrive`): on the XC boot drive, "Restart in another
  image" (Power & Restart: any slot or Android), "XC boot options" (System) and "Multiboot (XC Image Installer)"
  (Software). They are written in `menu.xml` because the menus do not show the entries of plugins that are part of the
  image.
- `lib/python/Components/HdsPornireMultipla.py`: the HD Satelit multiboot list is not offered on the XC boot drive (it
  asked for the kernel of the slot; the XC slots share one kernel and are started by the XC boot menu).
- `lib/python/Components/HdsSemnatura.py`, `lib/python/Components/HdsActualizari.py`: on the XC boot drive, Software
  update reads `stare.json` from the XC beta feed (same layout `<canal>/<baza>/<arh>`) and trusts the XC key in
  addition to the HD Satelit keys. For an official image these two changes are not needed: the HD Satelit server and
  keys apply.

## HD Satelit layer (`patches/meta-local.diff`)

- `recipes-local/images/hdsatelit-modele/xcyber`: the rules of the receiver for the model guard.
- `recipes-local/enigma2-hdsatelit/enigma2-hdsatelit.bbappend`: `-DGTX_DVB_AV`, the Amlogic kernel headers, and the
  number of the XC update in the package version (`+git6003+`, after the `+git60+` of the recipe), so that every beta
  update is newer for opkg.
- `recipes-local/hdsatelit-feed/hdsatelit-feed.bbappend`: a new revision for the beta feed address.
- `recipes-local/xc-dvbmediasink/`: dvbmediasink at 146a09a (support of this board), the HD Satelit patches rebased
  on it (media player, calibration video).
- `recipes-local/aio-grab/`: video capture of the board (OE-Alliance aio-grab 93d3a36 on the pinned aea30841, the
  capture at the end of the vsync, the box type `xcyber`). Known limit: 4K HEVC frames come out garbled, as with the
  upstream program.
- `recipes-local/wpewebkit/`: the web browser on aarch64 as on arm (GStreamer and video).
- `recipes-local/xc-hds-identity/`: `/proc/stb/info/boxtype` and `model` read `xcyber`, the device tree compatible
  the board.
- `recipes-local/xc-oscam/`: softcams of the beta image (the programs are not in this archive, see below).

## Board support layer (`meta-xc-gtx/`)

Machine `xcyber`, kernel 5.15, the XC drivers and firmware, the audio daemon of the board, `xc-hdmimode`, the XC
multiboot (boot menu, `STARTUP_N` slots on the boot drive, Android), `xc-system` (boot options, "Restart in another
image"), XC Image Installer, front panel, remote and wake-up.

## Points for the HD Satelit team

1. Names of other images: the XC multiboot tools shared by all the XC images (`xc-system`, XC Image Installer,
   `xc-multiboot`, `xc-boot-files`, `xc-rc-keymap`) name the other images of the slots. HD Satelit does not allow that
   in what goes into its image (`hds-fara-nume`). We will make variants of them without any name for an official
   HD Satelit image.
2. OSCam: the beta image has prebuilt OSCam programs of other authors (`xc-oscam`) with a clean configuration (the
   emulator only, no account). They are not in this archive; for an official image they are left out or built from
   their source.
3. Feed and updates: the beta updates from our own feed signed with our own key. For an official image the default
   HD Satelit feed, server and keys apply (`conf/local.conf` without the two feed lines, and without the XC address
   and key in `HdsActualizari.py` and `HdsSemnatura.py`).
4. Not checked yet on the receiver: full power off and wake up by the remote.
