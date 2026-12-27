# Report of the XC fixes to HD Satelit 0.8.0 for the XCONN X-CYBER

This is an unofficial port of HD Satelit 0.8.0 (Update 6, `v0.8.0-s4`) to the XCONN X-CYBER (Amlogic S905X3,
`MACHINE=xcyber`), built on the XC drivers.

Every change is limited to this receiver:
- in C++, behind `#ifdef GTX_DVB_AV`;
- in the rules file, behind `machine=xcyber`;
- in Python and `menu.xml`, behind the XC boot drive.

The other receivers build and run as before.

**Where the changes are:**
- The changed enigma2: `enigma2/` (branch `xc-gtx`, last commit `4938892`).
- The same changes as patches: `patches/enigma2/` (30 patches on `v0.8.0-s4`).
- The changes to the HD Satelit layer: `patches/meta-local.diff`.
- File-by-file details: `CHANGES.md`.

---

## 1. Picture and sound (the largest part)

| Problem | Cause | Fix | Files |
|---|---|---|---|
| Channels play with no picture and no sound | HDS enigma2 is written for Dream receivers (2011 code). The Amlogic decoder needs frame input from the demux. | Ported `videoswdemux` and `avsync_core` from enigma2-bh. The main decoder takes the video from a TS tap of the demux, and the kernel AV sync runs in PCR master mode. | `lib/dvb/videoswdemux.*`, `lib/dvb/avsync_core.*` (new) |
| The decoder opens `video0` | Decoder 0 on this board is a frame input decoder | Decoder 0 runs without `video0`. Picture attributes are polled from sysfs, pause uses `AMSTREAM_IOC_VPAUSE`, and the PCR stays on decoder 0. | `lib/dvb/decoder.*` |
| Channel preview window in the wrong place | There is no `/proc/stb/vmpeg/0/dst_*` | The window is set on `/sys/class/video/axis`, in pixels of the HDMI mode. | `lib/gui/evideo.cpp` |
| HDMI mode and zap mode do not work | There is no `/proc/stb/video/videomode` | HDMI mode is set by `xc-hdmimode`. Zap mode (black screen or last picture) is set by `blackout_policy`. | `Components/VideoOutput.py` |

## 2. Volume and mute

- **Problem:** The volume does not respond.
- **Cause:** HDS sends `AUDIO_SET_MIXER`, but the audio daemon of the board (dreamaudiod) applies the ALSA `Master` control.
- **Fix:** `volume.cpp` writes `Master` directly through `SNDRV_CTL_IOCTL_ELEM_WRITE`, without libasound. Mute switches off the HDMI and SPDIF outputs.
- **Measured on the receiver:** 100 gives 255, and 50 gives 224.

## 3. Timeshift (3 root causes)

| Problem | Cause | Fix |
|---|---|---|
| Timeshift took ~30 s to start | A blocking read on the PAT alone held the filter lock for ~26 s | The recording PIDs are added before the read thread starts (`demux.cpp`). |
| Timeshift reached its end in one second and went back to live | The memory DVR accepted the file at memory speed | The file is fed at its own rate, from its PCRs (`dvb.cpp`, paceByPcr from BH). |
| Rewind jumped straight to the start | Winding steps had no pacing | Each step is paced by the stream time it covers (`getNextSourceSpan`). |

Two more timeshift changes:
- Pause and seek work on the frame input decoder (`servicedvb.cpp`).
- Fast forward and rewind from 2x to 8x skip through the stream, with trick mode (key frames only, free run) in `decoder.cpp`.

## 4. Scrambled channels with audio plugins

- **Problem:** When an audio plugin gives the TV sound back, a scrambled channel loses its sound.
- **Cause:** The descrambler lost the audio PID.
- **Fix:** `reregisterCAService()` in `pmt.*` registers the service with the softcam again (`servicedvb.cpp`).

## 5. Audio plugins (IPAudioPro and others)

- **Problem:** IPAudioPro radio plays with no sound.
- **Cause:** The plugin opens ALSA device 0, which does not reach HDMI on this board.
- **Fix:**
  - `tools/enigma2.sh.in` preloads `libxc-alsa-hdmi`.
  - The library falls back to `dlopen("libasound.so.2")`, because HDS enigma2 does not link libasound. Without that fallback it crashed with PC=0.

## 6. Remote

The play/pause key of the XC remotes (`rcmapper.cpp`, `data/keymap.xml`).

## 7. Start and model guard

- **Problem:** Error E290 at start, because the HDS model guard rejected the receiver.
- **Fix:**
  - The rules file `hdsatelit-modele/xcyber` has `familie=broadcom`. That is the only guard branch that reads `/proc/stb/info`; `meson64` or `model_id=xcyber` gives E290.
  - `enigma2.sh.in` fills in the slot, kernel, partitions, label and model of the receiver. The receiver starts from USB or SD with `root=UUID=`, and the kernel is on `kernel_part=`.
  - `xc-hds-identity` makes `/proc/stb/info/boxtype` and `model` read `xcyber`.

## 8. Multiboot and menus

- **Problem:** The HDS menus do not show the entries of plugins that are part of the image.
- **Fix:** The XC entries are written in `data/menu.xml`, behind `SystemInfo["XCBootDrive"]`:
  - "Restart in another image" (Power): any slot or Android.
  - "XC boot options" (System).
  - "Multiboot (XC Image Installer)" (Software).
- The HDS multiboot screen (`HdsPornireMultipla`) asks for a kernel for each slot, but the XC slots share one kernel. It is therefore hidden on the XC boot drive.

## 9. Software update from the XC feed

- **Before:** The HDS update screen reads a signed `stare.json` from the HD Satelit server, which has no XC packages.
- **Fix:**
  - On the XC boot drive, the feed address is `raw.githubusercontent.com/3bdlios/xc-images-hdsatelit/main/feed`, in the same layout as the HD Satelit feed.
  - The XC public key (`id d730d7f65a4b14d8`) is added to the trusted keys, in `HdsSemnatura.py` and `HdsActualizari.py`.
  - The feed is published with `tools/xc-hds-feed.py`. The private key is not in this repository.
- **Versioning:** The package version carries `+git6003+` after `+git60+`, so opkg sees every update as newer.
- **Tested:** the update search answers "la-zi".

## 10. HD Satelit layer (`meta-local`)

- `xc-dvbmediasink`: dvbmediasink at 146a09a (support of this board), with the HDS patches rebased on it. The media player plays mp4, mkv and ts with picture and sound, and the calibration video works.
- `aio-grab`: screen capture for this board. Known limit: 4K HEVC frames come out garbled.
- `wpewebkit`: the web browser on aarch64 as on arm (GStreamer and video).
- `xc-oscam`: OSCam and oscam-emu with a clean configuration (emulator only, no account). The prebuilt programs are not in this repository.
- `enigma2-hdsatelit.bbappend`: `-DGTX_DVB_AV` and the Amlogic kernel headers.
- `hdsatelit-feed.bbappend`: the beta feed address.

## 11. Build fixes (`conf/local.conf`)

- `BBMASK` for our `enigma2.bbappend` and `aio-grab`, so they do not clash with HDS.
- `MACHINE_EXTRA_RDEPENDS:remove` for quadpip and addremote.
- `RDEPENDS:hdsatelit-base:remove kernel-module-tun`, because it is built into the kernel.
- `IMAGE_INSTALL` adds `xc-dreamaudiod` and `xc-hdmimode`.
- The directory of the HDS layer must keep a name that starts with `meta-local`, because of their BBMASK.

---

## Tested on the receiver

- Live TV in HD and 4K (H.264/H.265), with the sound in sync.
- Zapping.
- Volume.
- IPAudioPro.
- Timeshift (tested through the API).
- Media player.
- Software update from the feed.
- Switching to another slot from the menu.

## Open issues and untested items

- **Rewind on `.ts` files in the GStreamer player:** tsdemux estimates the position wrongly. Normal recordings open in the DVB player and are not affected.
- **Scrambled TravelXP 4K:** the CW arrives, but `CA_SET_DESCR_MODE` returns -25.
- **Not yet confirmed on screen:**
  - 2x–8x winding.
  - Full power off and wake-up by the remote.
  - PiP.

## Published builds

- **Image:** release `hdsatelit-xcyber-20261212` in `3bdlios/xc-images` (built from commit `2183d70`).
- **Feed:** `3bdlios/xc-images-hdsatelit`.
