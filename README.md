# praxivara-ps4-test-payload

A tiny PS4 homebrew **ELF payload** built with John Tornblom's open-source
[ps4-payload-sdk](https://github.com/ps4-payload-dev/sdk). When it runs on a
jailbroken PS4 it shows a system notification popup that says:

> **Test from praxivara**

and then exits. It is meant as a simple "hello world" to check that your
loading chain works.

The ELF is compiled with GitHub Actions (workflow: `build.yml`) and published as a
workflow artifact and as a Release asset (`praxivara-test.elf`, release `v1.0`).

> **Setup note:** the workflow file lives in [`workflow-template/build.yml`](workflow-template/build.yml).
> GitHub only runs workflows from `.github/workflows/`, and the tool that created this repo was not
> allowed to write there. To enable CI, move the file: on GitHub click **Add file > Create new file**,
> name it `.github/workflows/build.yml`, paste the contents of `workflow-template/build.yml`, and commit.
> The workflow then runs automatically (or start it from the **Actions** tab > *Build PS4 payload* > *Run workflow*).

## 1. Download

Go to the **[Releases](../../releases)** page and download `praxivara-test.elf`
(direct link once released: `https://github.com/kkaixzz/praxivara-ps4-test-payload/releases/download/v1.0/praxivara-test.elf`).

## 2. Load it on the PS4

**PS4 Payload Guest only serves `.bin` payloads, not `.elf` files.** So the console
first needs an *ELF loader* running, which then accepts `.elf` files over the network.

1. Jailbreak the console with an exploit for your firmware and make sure the PS4 and
   your PC are on the same network. Find the PS4's IP address (Settings > Network > View Connection Status).
2. Start an ELF loader on the PS4, for example send the
   [elfldr](https://github.com/ps4-payload-dev/elfldr) payload (or GoldHEN, which
   also includes a loader) using Payload Guest or your usual payload sender.
   The ELF loader listens on **TCP port 9021**.
3. From a PC on the same network, send the ELF to the loader:

   ```sh
   socat -t 99999999 - TCP:<PS4-IP>:9021 < praxivara-test.elf
   ```

   (or `nc -w1 <PS4-IP> 9021 < praxivara-test.elf`, or `make test PS4_HOST=<PS4-IP>` if you have the SDK installed).
4. The notification **"Test from praxivara"** should pop up on the PS4 screen.

> Which ELF loader and port you use depends on your exploit/firmware setup. Some setups
> listen on 9020 instead (binloader, which expects `.bin` files) - this project ships an
> ELF only.

## Build it yourself

```sh
sudo apt-get install clang-18 lld-18 make unzip curl
wget https://github.com/ps4-payload-dev/sdk/releases/latest/download/ps4-payload-sdk.zip
sudo unzip -d /opt ps4-payload-sdk.zip
export PS4_PAYLOAD_SDK=/opt/ps4-payload-sdk
make
```

## Files

| File | Purpose |
| --- | --- |
| `main.c` | The payload: sends the notification (heavily commented) |
| `Makefile` | Builds `praxivara-test.elf` with the SDK |
| `workflow-template/build.yml` | CI workflow (copy to `.github/workflows/build.yml`): builds, uploads artifact, publishes Release `v1.0` |

## Notes

- The code has not been run on a console; running it requires a jailbroken PS4 on a firmware supported by the SDK and your loader.
- Use only on your own console. Not affiliated with Sony.
- The SDK is GPLv3+; see its repository for details.
