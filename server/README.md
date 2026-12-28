# Run your own TamaLink

**[Start here for the prebuilt Pi image, Windows setup helper and client downloads](https://aveycole.github.io/TamaDesk-and-Friends/host.html)**

Use Windows Friends or the Android, Wii, 3DS and Apple Silicon **Link** builds. Pick one host and enter the same address everywhere. Add each installation’s code to the host list. Your two devices can even be friends with each other. Every device has independent saves, messages and contacts. Local IR and save transfers remain separate features.

### Keep an existing Pi installation

Skip the image. Back up first. On Raspberry Pi OS Bookworm or newer, open Terminal and run these commands. If you already run TamaLink or have something listening on 31835, 31837, 31838 or Tailscale HTTPS 443, stop here and keep your existing setup. This guide needs those ports to itself. If you use Tailscale already, run `tailscale serve status` and `tailscale funnel status` to check before making changes.

```sh
sudo apt update
sudo apt install -y python3-aiohttp curl unzip
curl -fL https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.1.0/TamaLink-Server.zip -o TamaLink-Server.zip
unzip TamaLink-Server.zip -d TamaLink-Server
cd TamaLink-Server
sudo bash pi/install.sh
```

If needed, follow the [Tailscale Linux instructions](https://tailscale.com/docs/install/linux) to install it. On a new installation run `sudo tailscale up` and open its sign-in link. Skip this on an already connected Pi. Run the following command, follow any approval link shown and copy the final HTTPS address.

```sh
sudo tailscale funnel --bg --https=443 http://127.0.0.1:31838
```

To allow players, run `sudo nano /etc/tamalink/invites`. Put one 12-digit code per line, with no dashes or spaces. Save with Ctrl+O, Enter, Ctrl+X. Everyone is blocked until there is a valid list. A malformed entry blocks the whole list. Changes apply to new requests. Restart the service to close existing IR connections immediately, which also clears Plaza. Use `sudo systemctl status tamalink` to check, `sudo systemctl restart tamalink` to restart, and `sudo tailscale funnel --https=443 off` to turn off that public route. Keep the host up to date, including Tailscale. The Windows owner controls are for the dedicated image only.

[Image sources, owner setup, limitations and rebuild steps](pi/README.md)

## Try it on one computer

Use Python 3.11 or newer. Download the source from the repository's **Code → Download ZIP** menu, extract it and open a terminal in the server folder.

On Windows run

```powershell
py -m venv .venv
.\.venv\Scripts\python -m pip install "aiohttp>=3.10,<4"
.\.venv\Scripts\python run.py
```

On Linux, macOS or Raspberry Pi OS run

```sh
python3 -m venv .venv
.venv/bin/python -m pip install 'aiohttp>=3.10,<4'
.venv/bin/python run.py
```

On that same PC open Friends, enter http://127.0.0.1:8443 and connect. Stop the server with Ctrl+C. This test mode accepts anyone on the host computer.

## Share over Wi-Fi

1. Give the server a stable LAN address. Choose a DNS name you control that resolves to it on your Wi-Fi. Obtain a matching TLS certificate trusted by the PCs, for example through DNS validation. You need a full certificate chain and a private key in PEM format. Keep the key on the server.
2. Each player opens Friends and copies their own code. In a private folder outside the project create invites.txt with one 12-digit code per line, including yours, without spaces or hyphens. Never exchange account keys.
3. Start the server with the following command, replacing the example paths. On Windows use the Python executable from the Windows steps above.

```sh
.venv/bin/python run.py --host 0.0.0.0 --port 8443 --cert /path/fullchain.pem --key /path/privkey.pem --invites /path/invites.txt
```

4. Allow TCP 8443 from your trusted network. Leave ports 31835 and 31837 on loopback. Have everyone enter your HTTPS address including the port, for example https://pets.example.org:8443. Set a display name, add a friend's code, and have them accept. Everyone invited to this server can read Tama Plaza.
5. For friends outside your Wi-Fi use a shared private VPN with the same DNS name pointing at the server's VPN address and allow 8443 through that interface. No public port forwarding is needed. The host must stay running.

Restart after changing invites or renewing certificates. Keep the entire .tamadesk-server folder under your home directory private. Stop the server before backing it up. Plaza posts are in memory and disappear on restart. The server can read messages and receives client credentials. Connect only to a server you trust. This is experimental software for small trusted groups.

## Upgrading an existing server

The v1.1.0 server adds [optional shared profiles and manual saves](https://aveycole.github.io/TamaDesk-and-Friends/host.html#sync). Only invite people you trust. The server can read messages and saves. Keep temporary linking codes private.

For a manual installation, download and extract the new server ZIP. Skip the fresh installer. Stop the tamalink service (this clears the public room). Back up /opt/tamalink, /var/lib/tamalink and /etc/tamalink privately. Install friends.py, names.py, plaza.py, profiles.py and run.py from the new ZIP into /opt/tamalink with mode 0644. Start the tamalink service and check its status.

The dedicated Pi image restricts remote shell access. With the Pi off, back up the entire card and use a Linux computer to mount its root partition. Update only the five Python files above in that partition’s opt/tamalink directory with mode 0644. Preserve the configuration, owner files and data. Safely unmount the card before booting. Flash the new image only on a fresh card.

## Troubleshooting

A 403 means check the invite list and restart. For TLS errors check the hostname, certificate chain and system time. Run testfriends.py, testnames.py and test_gateway.py with the virtual environment's Python while the server is stopped. The gateway test uses the two internal ports.
