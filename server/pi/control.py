"""TamaLink Pi control plane. Only accessible over the card owner's SSH key."""
import json, os, re, subprocess, sys, tempfile
from pathlib import Path

codes = Path('/etc/tamalink/invites')
boot = Path('/boot/firmware/tamalink.json')
log = Path('/run/tamalink-online.log')


def save(path, text, mode=0o600):
    with tempfile.NamedTemporaryFile(dir=path.parent, mode="w", delete=False) as tmp:
        tmp.write(text)
        os.fchmod(tmp.fileno(), mode)
    os.replace(tmp.name, path)


def members(items):
    if not isinstance(items, list) or len(items) > 200 or any(
            not isinstance(c, str) or not re.fullmatch('[0-9]{12}', c) for c in items):
        raise ValueError("Invalid codes")
    return ''.join(c+'\n' for c in sorted(set(items)))


def network(config):
    ssid, password, country = (config[s] for s in ('wifi','password','country'))
    if not re.fullmatch('[A-Z]{2}',country) or not 1 <= len(ssid.encode()) <= 32:
        raise ValueError("Check Wi-Fi name or country")
    if not 8 <= len(password) <= 63 or not password.isascii() or not password.isprintable():
        raise ValueError("Check WPA password")
    # GLib key file escaping, including leading/trailing spaces.
    key = password.replace('\\', '\\\\').replace(' ', '\\s')
    octets = ''.join(str(b)+';' for b in ssid.encode())
    return f"""[connection]
id=TamaLink
type=wifi
autoconnect=true
[wifi]
mode=infrastructure
ssid={octets}
hidden=true
[wifi-security]
key-mgmt=wpa-psk
psk={key}
[ipv4]
method=auto
[ipv6]
method=auto
"""


def provision():
    if not boot.exists():
        return
    config = json.loads(boot.read_text(encoding='utf-8-sig'))
    public = config["public"]
    if not re.fullmatch(r'ssh-ed25519 [A-Za-z0-9/+]{68}',public):
        raise ValueError("Check owner key")
    invited = members(config['codes'])
    if config.get('wifi'):
        profile = network(config)
        subprocess.run(['raspi-config','nonint','do_wifi_country',config['country']],check=True)
        save(Path('/etc/NetworkManager/system-connections/TamaLink.nmconnection'),profile)
        subprocess.run(['nmcli','connection','reload'],check=True)
        subprocess.run(['rfkill','unblock','wifi'],check=True)
        subprocess.run(['nmcli','radio','wifi','on'],check=True)
    if not codes.exists():
        save(codes,invited,0o644)
    save(Path('/etc/ssh/tamalink.pub'),'restrict '+public+'\n',0o644)
    boot.unlink()


def result(*args):
    p = subprocess.run(args,capture_output=True,text=True,timeout=6)
    return p.stdout if p.returncode == 0 else ''


def link(info):
    for domain, enabled in ((info or {}).get('AllowFunnel') or {}).items():
        handler = ((info.get('Web') or {}).get(domain) or {}).get('Handlers') or {}
        if enabled and re.fullmatch(r'[a-z0-9.-]+\.ts\.net:443',domain) and (
                handler.get('/') or {}).get('Proxy','').rstrip('/') == 'http://127.0.0.1:31838':
            return 'https://' + domain[:-4]
    return ''


def manage(request):
    action = request.get('action')
    if action == 'save':
        save(codes, members(request['codes']), 0o644)
    elif action == 'start':
        if result('systemctl','show','--property=ActiveState','--value','tamalink-online').strip() not in ('active','activating'):
            subprocess.run(['systemctl','start','--no-block','tamalink-online'],check=True)
    elif action == 'stop':
        subprocess.run(['systemctl','stop','tamalink-online'],check=True)
        if link(json.loads(result('tailscale','funnel','status','--json') or '{}')):
            subprocess.run(['tailscale','funnel','--https=443','off'],check=True)
        log.unlink(missing_ok=True)
    elif action != 'status':
        raise ValueError("Unknown action")
    address = link(json.loads(result('tailscale','funnel','status','--json') or '{}'))
    state = result('systemctl','show','--property=ActiveState','--value','tamalink-online').strip()
    output = log.read_text(errors='ignore') if log.exists() else ''
    links = re.findall(r'https://login\.tailscale\.com/[\w./?%=&_+-]+', output)
    if result('systemctl','is-active','tamalink').strip() != 'active':
        raise RuntimeError('Server offline')
    online = json.loads(result('tailscale','status','--json') or '{}').get('BackendState') == 'Running'
    return dict(codes=codes.read_text().split(), url=address if online else '',
                approve=links[-1] if links and not (address and online) and state in ('activating','active','failed') else '',
                state=state)


if __name__ == '__main__':
    os.umask(0o077)
    if sys.argv[1:] == ['provision']:
        provision()
    else:
        print(json.dumps(manage(json.loads(sys.stdin.readline(16384)))))
