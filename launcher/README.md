# Praxivara Launcher

A raw PS4 homebrew launcher using the same standalone entry and PS4 notification endpoint as the v1.0 notification test. It does not install a loader, take over the framebuffer, or intercept the foreground app's controls. Notifications fade; the session itself stays active until you exit, unless the controller APIs fail. The new controller path has not yet been tested on PS4 hardware.

## Load with Payload Guest

1. Download `praxivara-launcher.bin` from [Releases](https://github.com/kkaixzz/praxivara-ps4-test-payload/releases) and copy it to `/data/payloads/` using your existing transfer method. Keep the known-good v1.0 `payload.bin` separately as a comparison.
2. Sign in with a DualShock 4 and run `praxivara-launcher.bin` in Payload Guest. Release Cross after launch. Do not launch another copy until you have exited.
3. Use **D-pad Up/Down** to move, **Cross** to select, **Options** to show the current item again, and **Circle** to exit from any item. Use one press at a time and wait for the selected item to appear before pressing Cross, since popups can be delayed. If the foreground screen also responds to the buttons, that is expected; the launcher does not take exclusive input.

| Item | Action |
|---|---|
| System info | Shows firmware, free MiB on `/data`, and the local IPv4 address when available. Unavailable fields are labeled. |
| Test notification | Shows exactly `Test from praxivara`. |
| Write test file | Creates `/data/praxivara-launcher-test.txt` with `Test from praxivara`. Leaves any existing file untouched. |
| Exit | Returns to the loader without terminating its process. |

If the controller path reports an error, the launcher tries to show a diagnostic and then returns. If only the first notification appears and the pad never responds, the loader may not expose usable input or a platform API may be blocked in that process; that behavior requires console testing.

## Build

Set `PS4_PAYLOAD_SDK` to your installed SDK and run `make launcher`. That builds the flat `praxivara-launcher.bin` (no ELF wrapper, runtime relocations, or SDK startup) and runs the host menu tests. The file named `launcher-bin-link.elf` is a linker intermediate; do not send it to the console. The existing `make` CI build also produces the old test files and publishes only the new BIN to the launcher release. No changes to workflow YAML are needed. Menu entries live in `menu.h`; add their actions in `launcher.c`.

API references: [OpenOrbis PS4 toolchain headers](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/include/orbis) and the [PS4 payload SDK](https://github.com/ps4-payload-dev/sdk).
