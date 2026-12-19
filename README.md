# oxygen-bridge

Make the **M-Audio Oxygen Pro Preset Editor** find the keyboard when it runs under Wine (or Bottles) on Linux.

## The problem

The editor starts fine under Wine but never connects to the keyboard. It only opens MIDI devices with the exact Windows names:

- `MIDIIN4 (Oxygen Pro 61)`
- `MIDIOUT4 (Oxygen Pro 61)`

On Linux the keyboard's fourth port is called `Oxygen Pro 61 Editor`, and Wine passes the ALSA port name straight through as the device name. The names never match, so the editor acts as if no keyboard is connected.

This has nothing to do with HID, USB passthrough or udev rules. The editor talks to the keyboard over plain MIDI SysEx on the Editor port.

## The fix

`oxygen-bridge` is a tiny ALSA sequencer client. It creates two ports with the Windows names and passes MIDI through, unchanged, to and from the keyboard's Editor port. Wine then lists them, and the editor connects.

```
Preset Editor (Wine) ──> "MIDIOUT4 (Oxygen Pro 61)" ──> Oxygen Pro 61 Editor port
Preset Editor (Wine) <── "MIDIIN4 (Oxygen Pro 61)"  <── Oxygen Pro 61 Editor port
```

## Install

You need a C compiler and the ALSA headers (`libasound2-dev` on Debian/Ubuntu, `alsa-lib-devel` on Fedora, `alsa-lib` on Arch).

```bash
make
make install            # binary to ~/.local/bin, unit to ~/.config/systemd/user
systemctl --user daemon-reload
systemctl --user enable --now oxygen-bridge.service
```

Or run it by hand with the keyboard plugged in: `./oxygen-bridge`

Check that it worked:

```bash
aconnect -l    # look for client "Oxygen Pro 61 (Windows names)"
```

Then start the Preset Editor in Wine/Bottles. No Wine settings need to change.

## Other models

```
oxygen-bridge [MODEL] [ALSA_PORT]
```

`MODEL` defaults to `Oxygen Pro 61` and `ALSA_PORT` to `<MODEL>:3`. For another Oxygen Pro model, pass its name, e.g. `oxygen-bridge "Oxygen Pro 49"`. To confirm the exact names your editor wants, run `strings -el` on its .exe and look for `MIDIIN`. Only the Oxygen Pro 61 has been tested. Reports for other models are welcome.

If you use the systemd unit with another model, edit `ExecStart` in `~/.config/systemd/user/oxygen-bridge.service`.

## Tested with

- Oxygen Pro 61 (USB 0763:003a), Preset Editor 1.0.2
- Bottles 67 (flatpak) with the soda-9.0-1 runner, and system Wine 11.0
- Linux Mint 22.3, kernel 6.8

## Notes

- If you unplug the keyboard, restart the bridge (`systemctl --user restart oxygen-bridge`). When the keyboard isn't present at login, the service retries every 5 seconds until it is.
- Run only one copy. Two copies would show duplicate device names in Wine.
- Unrelated, but common: if the Bottles window never appears and its log shows `BadDrawable`, run
  `flatpak override --user --env=GSK_RENDERER=cairo com.usebottles.bottles`.

## License

MIT
