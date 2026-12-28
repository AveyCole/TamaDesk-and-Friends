#!/bin/sh
set -eu
if ! tailscale status --json | python3 -c 'import sys,json; sys.exit(json.load(sys.stdin).get("BackendState")!="Running")'; then
    tailscale up --accept-dns=false
fi
# Only used on a dedicated image. Never replace an unrelated Serve configuration.
tailscale funnel status --json | python3 -c '
import sys,json
s=json.load(sys.stdin) or {}
for host,app in (s.get("Web") or {}).items():
    if host.endswith(":443") and app.get("Handlers",{}).get("/",{}).get("Proxy","").rstrip("/") != "http://127.0.0.1:31838":
        sys.exit("Port 443 is already in use.")
'
exec tailscale funnel --bg --https=443 http://127.0.0.1:31838
