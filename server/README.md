# Run your own TamaLink

The Windows build's Friends menu supports this server. This does not enable hosted chat on the local-only ports. Nearby virtual IR does not require it.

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

## Troubleshooting

A 403 means check the invite list and restart. For TLS errors check the hostname, certificate chain and system time. Run testfriends.py, testnames.py and test_gateway.py with the virtual environment's Python while the server is stopped. The gateway test uses the two internal ports.
