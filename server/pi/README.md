# TamaLink Pi · hardware preview

[Illustrated setup and player instructions](https://aveycole.github.io/TamaDesk-and-Friends/host.html) · [Downloads](https://github.com/AveyCole/TamaDesk-and-Friends/releases/tag/link-v1)

The downloadable image is intended for a dedicated Raspberry Pi 3B+, 4 or 5. The owner wizard runs on Windows x64 with .NET Framework and OpenSSH Client. Each invited app can have its own display name, contacts and identity. The guest list controls the whole Plaza. Direct messages require a separately accepted friend request. Pair Connection V3 only. Internet latency may affect IR games. Internet save sync is outside this release.

## What gets installed

- Raspberry Pi OS Lite arm64 (Trixie), with NetworkManager, Avahi and SSH key generation. The image retains the base system's automatic resize. The wizard replaces cloud-init and interactive user setup. Only the dedicated TamaLink configuration file is read on boot.
- The PC creates an Ed25519 key under %LOCALAPPDATA%\TamaLinkPi. Keep the owner file private. The first SSH connection trusts the first host key seen on your home network. Use a trusted network. On an identity warning check the Pi before replacing any known host entry. The app uses SSH for a fixed management command. Passwords, port forwarding and interactive shells are disabled. The card owner can pair a different PC by repeating the card setup. This preserves an existing invite list. The boot partition temporarily contains the entered Wi-Fi password. Keep the card private even after the file is removed.
- Tailscale runs in userspace. Go online starts sign-in and then requests Funnel on port 443. Use the browser approval button only on the host PC. The approval log stays on the Pi under /run until reboot or Go offline. Funnel persists across restarts. No sign-in, account keys or server address are supplied. [Funnel prerequisites, policy and public exposure](https://tailscale.com/docs/features/tailscale-funnel) · [Funnel commands](https://tailscale.com/docs/reference/tailscale-cli/funnel)
- The gateway listens at 127.0.0.1:31838. Only the health response is public without a matching bearer token. Private services listen on 127.0.0.1 ports 31835 and 31837. Do not forward those ports. The standalone installer uses the same gateway and skips all owner, network and OS setup. See [existing Pi steps](../README.md).
- Keep /var/lib/tamalink/.tamadesk-server and /etc/tamalink/invites private. The former contains SQLite account, name, contact and message data. Back up the powered-off card before changes. Removing a device blocks subsequent requests. An open IR socket may continue until it disconnects. Only trust hosts who can handle credentials and chat data. This is experimental software for small groups.
- The image has no automatic application or Tailscale updater. For long-term maintenance use the existing-Pi instructions on a managed Pi, or back up offline and move to an updated card. Never flash a working card to update it. Take care to keep file permissions and the original Tailscale device registration when migrating. Never boot two copies of one identity.

## Source and rebuild

From the repository root on a Linux machine with a private ext4 staging directory, run `sudo bash /path/to/server/pi/image.sh` from inside the empty staging directory. This requires loop mounts, curl, Python, xz, systemd tooling and either an ARM64 machine or binfmt with static qemu-aarch64. Allow 6 GB free. The script verifies the base archive and Tailscale checksums, uses the base image’s Debian package index, and writes out/TamaLink-Pi-arm64.img.xz plus a checksum. Packages in historical archives may move. Review pinned inputs before rebuilding.

This is an independent modified image. Retain OS notices and package licenses under /usr/share/doc and on the boot partition. [Base release and package manifest](https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2026-12-24/) · [Raspberry Pi OS build sources](https://github.com/RPi-Distro/pi-gen) · [Raspberry Pi package sources](https://archive.raspberrypi.com/debian/pool/) · [Debian package sources](https://sources.debian.org/) · [Tailscale 1.106.6 sources](https://github.com/tailscale/tailscale/tree/v1.106.6) and [license](tailscale-LICENSE).

On Windows run `server\pi\build.ps1` from PowerShell for the helper. For the console clients compile mbedTLS 3.6.8 using console_tls.py before the Wii and 3DS build scripts. Console TLS uses the ISRG trust roots. Android uses the standard Java libraries OkHttp 3.14.9 and Okio 1.17.5 plus the Android SDK. See the build scripts for tool paths. Each builder supplies their own Android signing key.

## Verification

Run test_household.py, test_gateway.py, testfriends.py and testnames.py individually while the service is stopped. The first test creates five simulated devices, verifies the live guest list, exchanges chat messages and relays binary data in both directions. These tests exercise the protocol. Hardware testing still needs a first boot on a Pi, real Funnel login and cross-device play on the target machines.
