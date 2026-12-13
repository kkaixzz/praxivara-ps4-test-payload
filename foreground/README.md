# Praxivara Launcher · v1.2 foreground app

An installable PS4 homebrew app, not a Payload Guest `.bin`. The first action in `main` calls `sceKernelSendNotificationRequest` with **Praxivara Launcher starting**. Only then does the app open the log and set up the screen and controller. It does not install a jailbreak, modify the console's security settings, listen on a network port, or send diagnostics anywhere.

## Install on your already homebrew-enabled PS4 (FW 14.00)
1. Once the package is published, open this repository's Releases → **v1.2** on iPhone. Under Assets download `praxivara-launcher-v1.2.pkg`, not the source ZIP. The existing v1.0 `payload.bin` and `praxivara-test.elf`, and v1.1 `praxivara-launcher.bin`, are separate tests.
2. With your existing homebrew environment active, enable its FTP server on your trusted LAN. In FTP Manager on iPhone, use the IP and port displayed **by the console**. Copy the entire `.pkg` into `/data/pkg/` (create `pkg` if necessary). Turn FTP off when done.
3. In your console's homebrew Package Installer, select **HDD** (`hdd:/data/pkg/`) as the source and install the file. The menu location varies by setup. If your setup does not expose a Package Installer with HDD support, stop here; Payload Guest sends raw payloads, not installable apps. Do not rename the `.pkg` to `.bin` or put it in `/data/payloads/`.
4. Launch **Praxivara Launcher** from the PS4 home screen. Look for **Praxivara Launcher starting**, then the menu. D-pad Up/Down moves, Cross selects, and Circle or Exit closes. **Test notification** must display exactly `Test from praxivara`.

## Menu and diagnostics
- **System info:** firmware string, local IP if NetCtl supplies it, and `/data` free space only when supported by the SDK and filesystem. `unavailable` is not a fabricated value.
- **Test notification:** calls the same notification API as the startup message.
- **Write test file:** creates `/data/praxivara-launcher-test.txt` without replacing an existing file.
- **Exit:** logs shutdown and closes the app. With no controller the app runs the first three actions on an eight-second timer; it never picks Exit automatically. Reconnect your controller or use the system's Close Application command.
- The app appends startup, module loads, symbol lookup, user lookup, pad initialization/open results, pressed buttons, selected items and exit to `/data/praxivara-launcher.log`. Read the **last run** over FTP. A negative result is shown in hex. No log can exist if the system never enters `main` or denies the file; a denied file open is reported via popup. If video setup fails, selection changes are also announced by popup. For a failed test, note whether the tile opened and the startup popup appeared, and share the last log lines with any local IP removed.

## Build & release
- `menu.hpp` is host-testable; `main.cpp` is the app, and `display.hpp` draws its own font without external assets. Build with LLVM 18 and the OpenOrbis v0.5.4 SDK. `bash foreground/ci-build.sh` runs host tests, checks the SDK archive's published SHA-256, builds the package and checks its magic and title metadata. Outputs: `foreground/dist/praxivara-launcher-v1.2.pkg` and `SHA256SUMS`.
- The separate `launcher-v1.2` branch avoids the old workflow that publishes v1.0. **One-time GitHub setup:** on this branch copy `workflow-template/launcher-v1.2.yml` verbatim to `.github/workflows/launcher-v1.2.yml` and commit directly to this branch, not `main`. The push starts the build; a passing build uploads an Actions artifact, then creates **only v1.2**. It does not replace an existing release or update v1.0/v1.1.
- [OpenOrbis SDK release](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4) · [SDK's SDL2 sample](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/v0.5.4/samples/SDL2). Compilation and even a clean package validation do not establish FW 14.00 runtime compatibility; the startup popup and the local log are the console checks.
