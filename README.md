# praxivara-ps4-test-payload

A minimal PS4 homebrew payload. On a jailbroken PS4 it pops up the system
notification **"Test from praxivara"** and exits.

Built automatically by GitHub Actions with the open-source
[ps4-payload-sdk](https://github.com/ps4-payload-dev/sdk).

## Download

**payload.bin** (for Payload Guest):
https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/download/v1.0/payload.bin

All files: [Releases → v1.0](https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/tag/v1.0)

## Load payload.bin with Payload Guest

1. Jailbreak the PS4 with GoldHEN and enable **Settings → GoldHEN → BinLoader Server**
   (Payload Guest sends payloads to GoldHEN's BinLoader on 127.0.0.1:9090).
2. Put `payload.bin` where Payload Guest looks for payloads:
   - USB drive (FAT32/exFAT): a folder named `payloads` in the root → `/payloads/payload.bin`, or
   - internal drive: `/data/payloads/payload.bin` (e.g. copy it over FTP).
3. Open **Payload Guest**, pick **payload** from the list and run it.
4. The notification "Test from praxivara" appears.

Without Payload Guest you can send it from a PC on the same network:

```sh
socat -t 99999999 - TCP:<PS4-IP>:9090 < payload.bin
# or: nc -q0 <PS4-IP> 9090 < payload.bin
```

## How the .bin is made (not a naive objcopy)

A `.bin` payload is raw code: the bin loader copies it into memory and jumps to
byte 0. SDK ELFs are position-independent, split into page-aligned segments
and need relocations, so `objcopy -O binary` on the ELF alone would not run.
Instead (the same method the SDK author uses to ship `elfldr.bin`):

1. `main.c` is built into `praxivara-test.elf` with the SDK.
2. The ELF is embedded as a byte array into `bootstrap-bin.c`, a tiny
   loader that maps memory, copies the ELF segments, applies relocations and
   calls the ELF's entry point (the SDK start-up code then resolves
   `sceKernelSendNotificationRequest`).
3. `bin_x86_64.x` links the bootstrap so its entry `bin_entry()` is at
   offset 0, and `objcopy -O binary --only-section=.text` writes `payload.bin`.

## The .elf (optional)

`praxivara-test.elf` runs through an ELF loader (elfldr on port 9021):
`socat -t 99999999 - TCP:<PS4-IP>:9021 < praxivara-test.elf`

## Build locally

```sh
export PS4_PAYLOAD_SDK=/opt/ps4-payload-sdk   # unzip the SDK release here
make                                           # -> payload.bin, praxivara-test.elf
make test-bin PS4_HOST=<PS4-IP>                # send payload.bin to port 9090
```

## Files

- `main.c` – the payload (sends the notification)
- `bootstrap-bin.c`, `bin_x86_64.x` – turn the ELF into a raw `payload.bin`
- `Makefile` – build rules
- `ci-publish-bin.sh` – in GitHub Actions, attaches `payload.bin` to release v1.0
- `.github/workflows/build.yml` – CI build; `workflow-template/build.yml` is an optional updated version

Untested on real hardware. Use at your own risk.

`bootstrap-bin.c` and `bin_x86_64.x` are adapted from ps4-payload-dev/elfldr (GPLv3+).
