To: contact@hdsatelit.com
Subject: Request for official support of the XCONN X-CYBER (Amlogic S905X3) in HD Satelit, with a working port and its source

Dear HD Satelit team,

We are XC, the maintainers of the XC multiboot images for the XCONN X-CYBER receiver. We ported HD Satelit 0.8.0
(Update 6, `v0.8.0-s4`) to this receiver, and our testers are using it as a beta. We would like to ask you to support
the receiver officially and, if you agree, to host the image and its updates on your servers.

## The receiver

- XCONN X-CYBER: Amlogic S905X3 (SM1), 2 GB RAM, 32 GB eMMC, DVB-S2/S2X tuner (Montage M88RS6060), HDMI 2.0 (4K),
  Wi-Fi and Bluetooth, front panel display, IR remote with wake-up.
- Linux kernel 5.15, OE-Alliance machine `xcyber` (board support layer `meta-xc-gtx`, included in the source).
- The images run from a USB stick or SD card next to the factory Android, in up to 8 slots, started by the XC boot
  menu; the kernel is shared by the slots.

## What works in the port (tested on the receiver)

- Live TV in HD and 4K (H.264, H.265) with sound in sync, zap in about 2 s, black screen or last picture on zap.
- Your model guard passes, and the start diagnostics show the slot, kernel, partitions, label, board and model.
- Timeshift: pause at once, resume, rewind; recordings and their playback.
- The media player (MKV, MP4, TS) with pause and jumps; the calibration video.
- Volume and mute; the audio plugins (IPAudioPro installed from its author), with the TV sound back after them.
- OSCam through dvbapi; the channel list preview window; screen capture in the web interface (HD channels).
- HDMI mode, Arabic interface, the web interface and the browser.
- Restart into another slot or Android from Power & Restart.
- Software update: the beta updates from our feed, signed with our own key, through your Software update screen.

Known limits: screen capture of 4K HEVC channels is garbled (the same with the upstream capture program); winding
at every speed in timeshift is still being tested; full power off with wake-up by the remote is not checked yet.

## Your conditions, and how the port follows them

- Source: the source has the same layout as your published source (`enigma2/`, `meta-local/`, `skin/`), plus the
  board support layer `meta-xc-gtx/`, the build configuration and the exact build steps (`README.md`).
- The base of `enigma2/` is your published `v0.8.0-s4`, the same files (tree `ed6391e2`); our changes are 30 commits
  on it, also as patches. All of them are limited to this receiver (`#ifdef GTX_DVB_AV`, `machine=xcyber`, or the XC
  boot drive): the other receivers build and run unchanged.
- GPL-2.0 section 2a: every file we changed or added carries a notice of the change and its date.
- Names of other images: our enigma2 changes and our recipes in your layer carry none. The XC multiboot tools shared
  by all XC images (boot menu, image installer) name the other images of the slots; we will make variants without any
  name for an official HD Satelit image, as your rule requires.
- Third-party programs: the beta image has prebuilt OSCam programs; they are not in the source we send, and for an
  official image we will leave them out or build them from their source. IPAudioPro is not in the image or the feed;
  your installer fetches it from its author, unchanged.
- Updates: the beta uses our own feed and key only because the receiver is not on your server. For an official image
  your feed, server and keys apply, and our feed and key are removed (two lines of `local.conf` and two small
  changes, listed in `CHANGES.md`).
- Closed parts: the board firmware and libraries of Amlogic/GTMedia, fetched by the recipes of `meta-xc-gtx/`, as the
  closed vendor parts of your other receivers.

## The beta

Until your answer, the beta is offered to our testers as "HD Satelit 0.8.0 (XC unofficial beta)" in our XC Image
Installer, with updates from our own feed. It is announced as an unofficial port, not an HD Satelit release. If you
prefer another name or wording, or that we stop, we will follow your decision.

Source: [link to the source archive]
Beta image: hdsatelit-0.8.0-xcyber-20261212_multiboot.zip (SHA-256 09793486cd290425f86e8dfed26ffbcc4265c5fe5bf9be553211384e84d72caf)

## What we ask

1. Official support of the XCONN X-CYBER (machine `xcyber`) in HD Satelit.
2. If you agree, hosting the image and its updates on your servers, built from your tree with our changes.
3. Your conditions for that, in particular for the board support layer and the names in the XC multiboot tools.

We can send a receiver for testing, give remote access to ours, and make any change you ask for.

Kind regards,
XC (3bdlios)
