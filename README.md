# HD Satelit 0.8.0 for the XCONN X-CYBER (unofficial port)

Source of an unofficial port of HD Satelit 0.8.0 (Update 6, tag `v0.8.0-s4`) to the XCONN X-CYBER
(Amlogic S905X3, MACHINE `xcyber`), built on the XC drivers. It is not an HD Satelit release: it is offered to the
HD Satelit team for review, with the request that the receiver be supported officially.

The current beta image built from this source (2026-12-12) is `hdsatelit-0.8.0-xcyber-20261212_multiboot.zip`
(SHA-256 `09793486cd290425f86e8dfed26ffbcc4265c5fe5bf9be553211384e84d72caf`).

## Contents

| Directory | Contents |
|---|---|
| `enigma2/` | HD Satelit enigma2 (`enigma2-hdsatelit`) with the XC changes (branch `xc-gtx`) |
| `patches/enigma2/` | the XC changes as 30 patches (`git format-patch`) on the published `v0.8.0-s4` |
| `meta-local/` | the HD Satelit layer with the XC additions (recipes for the `xcyber` machine) |
| `patches/meta-local.diff` | the XC additions to the layer, against the published `meta-local/` |
| `meta-xc-gtx/` | the board support layer of the XCONN X-CYBER: machine `xcyber`, kernel, drivers, boot tools |
| `addremote/` | the Add Remote plugin (MIT): teaches the receiver any infrared remote |
| `skin/` | the HDSatelit skin, unchanged |
| `conf/` | `local.conf` and `bblayers.conf` of the build (local paths replaced by `/path/to/...`) |
| `tools/xc-hds-feed.py` | publishes the beta feed in the Software update layout with a signed `stare.json` |
| `CHANGES.md` | every change, file by file, and the points for the HD Satelit team |

The base of `enigma2/` is the published HD Satelit source at `v0.8.0-s4`: tree
`ed6391e28695f514413fdefd969a5ce73ffe571e` (`git rev-parse HEAD:enigma2` of the published repository), the same
files, no difference. The beta image was built from commit `2183d70`; the source here is `4938892`, one commit more
that only adds the notice of change to `data/menu.xml`.

Left out of this archive: the prebuilt OSCam programs and the emulator key file of the beta (third-party files,
see `CHANGES.md`), and the configuration file of `xc-report` (it holds an upload token; the recipe is not part of
this image).

## Building

As the published HD Satelit 0.8.0 (OE-Alliance `6.0`, Ubuntu 24.04), with these differences:

1. Environment: OE-Alliance `build-enviroment` 6.0, submodules at

   | Submodule | Commit |
   |---|---|
   | `bitbake` | `1763256342ae4d7f8028e8222400c6fc8c24d4a3` |
   | `meta-oe-alliance` | `0f92c5164c97df1b08a4f09b9c15d8003ebb38ff` |
   | `meta-openembedded` | `533d0a63ac2a38e77746e32458e09461f12737b6` |
   | `meta-qt5.15` | `1da7e2dd0b88ad95e4e3bab84d765d4f7efdb6e9` |
   | `openembedded-core` | `ae5cafacec8e99c5a27fa5b3b378eefc595910ef` |

   (`meta-oe-alliance` is newer than the commit of the published 0.8.0; the other submodules are the same.)

2. Layers: `meta-local/` of this archive in place of `meta-local`, and `meta-xc-gtx/` next to it, as in
   `conf/bblayers.conf`. The directory of the HD Satelit layer must keep a name that starts with `meta-local`
   (the BBMASK of `conf/distro/hdsatelit.conf`).

3. `make MACHINE=xcyber DISTRO=hdsatelit init`, then `conf/local.conf` of this archive in the build directory
   (`builds/hdsatelit/release/xcyber`). It points `enigma2-hdsatelit` to a git repository of `enigma2/` (branch
   `xc-gtx`) and `hdsatelit-skin` to `skin/`, as the published README does with `/hds`. It also sets the beta feed
   (`HDS_FEED_PROPRIU = "1"`, `DISTRO_FEED_URI:hdsatelit`); remove those two lines for the official feed.

4. `bitbake hdsatelit-image`. The result is `hdsatelit-0.8.0-xcyber-<date>.tar.zst`. The XC multiboot zip holds
   `xcyber/rootfs.tar.bz2`, `xcyber/kernel.bin` (the kernel of the machine, shared by the XC slots) and
   `xcyber/imageversion`.

## Closed components

The XC drivers use closed parts of the board maker (Amlogic and GTMedia firmware and libraries: video and audio
firmware, Mali, Wi-Fi firmware). The recipes of `meta-xc-gtx/` fetch or install them; their sources are not here.

## Licence

`enigma2/` is GPL-2.0-only, as the published HD Satelit source. Each recipe states its licence. The XC changes are
under the same licence as the files they change, and every changed or added file carries a notice of the change.

## Contact

XC: 3bdlios (GitHub). HD Satelit: contact@hdsatelit.com
