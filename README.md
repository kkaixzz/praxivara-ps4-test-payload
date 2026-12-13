# Praxivara PS4 test payload

A small user-mode homebrew test for an already configured PS4. It first tries to write `/data/praxivara-test.txt` containing exactly `Test from praxivara`, then tries to display **Test from praxivara** as a system notification. It does not install or configure a loader.

## Downloads

- [GitHub Release v1.0](https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/tag/v1.0)
- [`payload.bin`](https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/download/v1.0/payload.bin) — raw binary for a compatible BinLoader, e.g. the one Payload Guest commonly sends to on local port 9090.
- [`praxivara-test.elf`](https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/download/v1.0/praxivara-test.elf) — ELF for a compatible ELF loader. The filename is `praxivara-test.elf`, not `payload.elf`.

## Retest `payload.bin` using Payload Guest

1. Replace `/data/payloads/payload.bin` with the fresh download. If `/data/praxivara-test.txt` already exists, move it aside so it cannot be mistaken for a fresh result.
2. In Payload Guest, refresh the list if necessary and run `payload.bin` with your existing BinLoader active.
3. Look for the toast `Test from praxivara`, then use your usual file browser or FTP connection to check `/data/praxivara-test.txt`. A fresh marker confirms the binary reached the file write even if no toast appears. No marker does not distinguish between the binary never running and the loader context denying file access. “Payload received from 127.0.0.1” is a receive acknowledgment, not execution confirmation.

For the ELF, start an already configured compatible ELF loader (e.g., elfldr). From a computer on the same network, send it to the ELF loader, not the BinLoader:

```sh
socat -t 99999999 - TCP:PS4_IP:9021 < praxivara-test.elf
```

Replace `PS4_IP` with the console's actual address and use the actual port if your ELF loader is configured differently. Payload Guest lists `.bin` files; seeing `elfldr.bin` in its list does not show whether that loader is running.

## Build and compatibility

Install the open-source [PS4 Payload SDK](https://github.com/ps4-payload-dev/sdk) and its dependencies, plus GNU `readelf` (from binutils), then run:

```sh
export PS4_PAYLOAD_SDK=/opt/ps4-payload-sdk
make
```

Both formats come from `main.c`. The ELF uses SDK startup and the libkernel `sceKernelSendNotificationRequest` function. The raw `.bin` no longer embeds an ELF or starts the SDK runtime. It performs ordinary user-mode file I/O, sending the same request format to `/dev/notification0`, the user-mode toast endpoint described by [PS4-Notify](https://github.com/OSM-Made/PS4-Notify). The linker asserts that entry is at byte zero, and the build rejects non-relative input relocations and any remaining linked relocations. It assumes a callable x86-64 entry and the loader process's existing access to the file and notification device; it does not change permissions.

Compilation and layout checks do not prove runtime behavior. Firmware 14.00 is listed but not marked confirmed by the SDK upstream. The revised raw build needs a hardware retest on the actual loader.
