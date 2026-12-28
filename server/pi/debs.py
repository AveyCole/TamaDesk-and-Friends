"""Download ARM dependencies using the base image's authenticated package index."""
from pathlib import Path
import hashlib, subprocess, os

def arm(*args):
    return subprocess.check_output(['chroot', 'root', *args],text=True)

for line in arm("apt-get","--print-uris","-y","--no-install-recommends","install","python3-aiohttp").splitlines():
    if not line.startswith("'"): continue
    url, name, *_ = line.split()
    package = name.split("_")[0]
    hashes = [s.split()[1] for s in arm('apt-cache','show',package).splitlines() if s.startswith("SHA256:")]
    deb = Path(os.environ["cache"]) / name
    if not deb.exists():
        subprocess.run(["curl","--retry","3","-fsSL",url.strip("'").replace("http:", "https:"),"-o",str(deb)],check=True)
    if hashlib.sha256(deb.read_bytes()).hexdigest() not in hashes:
        raise ValueError("Package checksum failed for "+name)
    (Path("root/var/cache/apt/archives") / name).write_bytes(deb.read_bytes())
