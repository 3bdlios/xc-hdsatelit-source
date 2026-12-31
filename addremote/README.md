# Add Remote: teach the receiver any infrared remote

Source of the Add Remote 0.3.3 plugin for Enigma2 (Python 3), by فارس (Fares), MIT licence, with the XC changes
already applied. Please keep the copyright notice in `LICENSE`.

| File | Contents |
|---|---|
| `AddRemote/` | the plugin; goes to `/usr/lib/enigma2/python/Plugins/Extensions/AddRemote` |
| `xc-changes.diff` | the XC changes against the original 0.3.3 |
| `README-ar.md` | the original documentation, in Arabic |
| `LICENSE` | MIT |

## How it works

The user picks a button on the remote drawn on the screen, presses OK, then presses the button of the new remote
twice. Profiles are saved in `/etc/enigma2/addremote/profiles.json`; one profile is active at a time.

- `autoir.py`: finds the receivers in `/sys/class/rc`, opens `/dev/lircN` and reads raw pulses (LIRC MODE2). A button
  is stored as its timing, so the protocol does not have to be known or enabled. Keys that the kernel already maps
  are skipped, so the original remote does not act twice.
- `nativeir.py`: for receivers without LIRC, adds unmapped scancodes to the kernel key table, and restores it.
- `keyflow.py`: turns the frames into press, repeat, long and release events for `eActionMap.keyPressed()`.
- `core.py`: the profiles. `layout.py` and `plugin.py`: the screen.

## XC changes

- `keyflow.py`: a held key repeats faster (starts after 250 ms, then every 50 ms) and stops 150 ms after the last frame.
- `plugin.py`: a learned remote can also be used in the XC boot menu and recovery. This part needs
  `/usr/bin/xc-bootassets` and stays hidden without it. Its messages are in Arabic.

## Limits

- Remotes with rolling codes or toggle bits (RC5, RC6) may not be recognised by timing alone.
- A learned remote does not wake the receiver from deep standby.
