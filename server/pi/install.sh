#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
if test -e /etc/tamalink || test -e /opt/tamalink || id tamalink >/dev/null 2>&1 || systemctl cat tamalink.service >/dev/null 2>&1; then
  echo "Found an existing TamaLink installation. Left it alone."
  exit 1
fi
python3 - <<'PY'
import socket, aiohttp, sys
assert sys.version_info >= (3,11)
for port in [31835,31837,31838]:
    with socket.socket() as sock: sock.bind(('127.0.0.1',port))
PY
useradd -r -s /usr/sbin/nologin -d /var/lib/tamalink tamalink
install -d /opt/tamalink /etc/tamalink
install -m644 friends.py names.py plaza.py profiles.py run.py /opt/tamalink/
install -m644 pi/tamalink.service /etc/systemd/system/
install -m640 -g tamalink /dev/null /etc/tamalink/invites
systemctl daemon-reload
systemctl enable --now tamalink.service
sleep 2
curl -fsS http://127.0.0.1:31838/
echo
