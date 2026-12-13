# praxivara-ps4-test-payload

A tiny PS4 homebrew payload built with John Tornblom's open-source
[ps4-payload-sdk](https://github.com/ps4-payload-dev/sdk). When it runs on a
jailbroken PS4 it shows a system notification popup that says:

> **Test from praxivara**

and then exits. It is meant as a simple "hello world" to check that your
loading chain works.

The build produces **two files** with the same behaviour:

| File | Type | Load it with |
| --- | --- | --- |
| `praxivara-test.bin` | raw binary payload | **Payload Guest** or GoldHEN's BinLoader (port 9090) |
| `praxivara-test.elf` | ELF payload | an ELF loader: elfldr (port 9021), or GoldHEN's BinLoader if your version accepts ELFs |

> **Setup note: getting the .bin into the release.** CI runs from `.github/workflows/build.yml`.
> The up-to-date workflow (builds **and publishes both files**) is
> [`workflow-template/build.yml`](workflow-template/build.yml). If `.github/workflows/build.yml`
> is the older ELF-only version, open it on GitHub, click the pencil (Edit), replace everything with
> the contents of `workflow-template/build.yml`, and commit to `main`. The build then runs
> automatically (or from **Actions** > *Build PS4 payload* > *Run workflow*) and attaches
> `praxivara-test.elf` and `praxivara-test.bin` to release `v1.0`.

## 1. Download

Open the **[Releases](../../releases)** page (release `v1.0`) and download:

- `https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/download/v1.0/praxivara-test.bin`
- `https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/download/v1.0/praxivara-test.elf`

## 2a. Load the .bin with Payload Guest (easiest)

Payload Guest lists every `.bin` it finds in `/data/payloads/` (internal drive) or in a
`payloads` folder on a USB drive, and sends the one you pick to GoldHEN's BinLoader
(127.0.0.1:9090).

1. Jailbreak the console and start **GoldHEN**. Then go to **Settings > GoldHEN** and turn on **Enable BinLoader Server**.
2. Copy `praxivara-test.bin` to the console, either way works:
   - **USB:** on a FAT32 or exFAT USB drive, create a folder named `payloads` at the root, put the file in it, and plug the drive into the PS4.
   - **Internal drive:** upload the file over FTP (e.g. GoldHEN's FTP server) to `/data/payloads/`.
3. Open **Payload Guest**. *praxivara-test* shows up in the list. Select it.
4. The notification **"Test from praxivara"** pops up.

## 2b. Or send the .bin from a PC

With GoldHEN's BinLoader enabled (step 1 above), send the file from a PC on the same network:

```sh
socat -t 99999999 - TCP:<PS4-IP>:9090 < praxivara-test.bin
# or: nc -q0 <PS4-IP> 9090 < praxivara-test.bin
# or, with the SDK installed: make test-bin PS4_HOST=<PS4-IP>
```

You can find the PS4's IP under Settings > Network > View Connection Status.

## 2c. Run the .elf through an ELF loader

Payload Guest itself only lists `.bin` files. To run the `.elf`:

- **GoldHEN:** recent GoldHEN releases' BinLoader (port 9090) also accepts ELF payloads. With the BinLoader enabled, run
  `socat -t 99999999 - TCP:<PS4-IP>:9090 < praxivara-test.elf`.
  If your GoldHEN version rejects it, use elfldr instead.
- **elfldr:** first load the [elfldr](https://github.com/ps4-payload-dev/elfldr) payload (`elfldr.bin`, e.g. through
  Payload Guest or the BinLoader). It then listens on **port 9021**:
  `socat -t 99999999 - TCP:<PS4-IP>:9021 < praxivara-test.elf` (or `make test PS4_HOST=<PS4-IP>`).

## How the .bin is made

SDK ELFs are position independent, split into page-aligned segments and need
relocations, so a plain `objcopy -O binary` of the ELF would not start at the entry
point and would not run. Instead the build follows the method the SDK author uses
to ship `elfldr.bin`:

1. `praxivara-test.elf` is built normally.
2. The ELF is embedded as a byte array (`payload_elf.c`, generated with `od`).
3. `bootstrap-bin.c`, a tiny in-memory ELF loader, maps the segments, applies the
   relocations and calls the ELF entry point.
4. It is linked with `bin_x86_64.x` so `bin_entry()` is at byte 0, then
   `objcopy -O binary --only-section=.text` writes the flat `praxivara-test.bin`.

## Build it yourself

```sh
sudo apt-get install clang-18 lld-18 make unzip curl
wget https://github.com/ps4-payload-dev/sdk/releases/latest/download/ps4-payload-sdk.zip
sudo unzip -d /opt ps4-payload-sdk.zip
export PS4_PAYLOAD_SDK=/opt/ps4-payload-sdk
make          # -> praxivara-test.elf + praxivara-test.bin
```

## Files

| File | Purpose |
| --- | --- |
| `main.c` | The payload: sends the notification (commented) |
| `Makefile` | Builds the `.elf` and the `.bin` |
| `bootstrap-bin.c` | Stub that turns the ELF into a raw `.bin` (adapted from elfldr) |
| `bin_x86_64.x` | Linker script for the flat `.bin` (entry at offset 0) |
| `workflow-template/build.yml` | Current CI workflow. Copy it into `.github/workflows/build.yml`. It builds both files, uploads them as artifacts and attaches them to release `v1.0` |

## Notes

- Not yet run on a console. Running it requires a jailbroken PS4 on a firmware supported by the SDK (see its README).
- Use only on your own console. Not affiliated with Sony.
- The SDK, and the `bootstrap-bin.c` and `bin_x86_64.x` adapted from elfldr, are GPLv3+.
