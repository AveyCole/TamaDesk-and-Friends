#!/bin/bash
# Build in a fresh, private Linux directory as root. Requires native arm64 or binfmt QEMU.
set -euo pipefail
src=$(realpath "$(dirname "$0")/..")
export cache=${cache:-"$PWD/cache"}
build=${build:-"$PWD/out"}
mkdir -p "$cache" "$build" root boot
test ! -e base.img
fetch(){
  if ! test -f "$cache/$1"; then curl -fSL --retry 3 "$2" -o "$cache/$1"; fi
  echo "$3  $cache/$1" | sha256sum -c -
}
fetch base.img.xz https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2026-12-24/2026-12-24-raspios-trixie-arm64-lite.img.xz 32c714792587ada27dc9fb56fce9fe6f5232705d2321635ee6866078427e8e34
fetch ts.tgz https://pkgs.tailscale.com/stable/tailscale_1.106.6_arm64.tgz 76acc25127c51ea02241030e996e986144d8b9e1097140bba84bd37853ed0c28
xz -dc "$cache/base.img.xz" > base.img
trap 'mountpoint -q boot && umount boot; mountpoint -q root && umount root' EXIT
mkdir -p root boot
mountpoint -q root || mount -t ext4 -o loop,offset=$((1064960*512)),sizelimit=$((5029888*512)),noatime base.img root
mountpoint -q boot || mount -t vfat -o loop,offset=$((16384*512)),sizelimit=$((1048576*512)),noatime base.img boot
python3 "$src/pi/debs.py"
chroot root env DEBIAN_FRONTEND=noninteractive apt-get --no-download -y --no-install-recommends install python3-aiohttp
# Install
mountpoint -q boot && mountpoint -q root || exit 1
tar -xzf "$cache/ts.tgz" --no-same-owner
install -m755 tailscale_1.106.6_arm64/tailscale root/usr/bin/
install -m755 tailscale_1.106.6_arm64/tailscaled root/usr/sbin/
install -d root/opt/tamalink root/etc/tamalink root/usr/share/doc/tailscale
install -m644 "$src"/{friends,names,plaza,profiles,run}.py "$src/pi"/{control.py,online.sh} root/opt/tamalink/
install -m644 "$src/pi"/*.service root/etc/systemd/system/
install -m644 "$src/pi"/tailscale-LICENSE root/usr/share/doc/tailscale/copyright
chroot root id tamalink >/dev/null 2>&1 || chroot root useradd -r -s /usr/sbin/nologin -d /var/lib/tamalink tamalink
chroot root usermod -s /bin/bash pi
sed -i s/raspberrypi/tamalink/g root/etc/hostname root/etc/hosts
touch root/etc/cloud/cloud-init.disabled
rm -f root/etc/ssh/sshd_config.d/rename_user.conf
cat > root/etc/ssh/sshd_config.d/tama.conf <<'EOF'
PasswordAuthentication no
PermitRootLogin no
AllowUsers pi
AuthenticationMethods publickey
AuthorizedKeysFile /etc/ssh/tamalink.pub
DisableForwarding yes
PermitTTY no
ForceCommand /usr/bin/sudo -n /usr/bin/python3 -I /opt/tamalink/control.py
EOF
echo 'pi ALL=(root) NOPASSWD: /usr/bin/python3 -I /opt/tamalink/control.py' > root/etc/sudoers.d/090_tamalink
chmod 440 root/etc/sudoers.d/090_tamalink
chroot root visudo -cf /etc/sudoers.d/090_tamalink
systemctl --root="$PWD/root" disable userconfig.service sshswitch.service
systemctl --root="$PWD/root" enable tama-card.service tamalink.service tailscaled.service ssh.service
test ! -e root/var/lib/tailscale/tailscaled.state
test ! -e root/etc/ssh/tamalink.pub
test ! -e root/etc/tamalink/invites
test ! -e boot/tamalink.json
test "$(cat root/etc/machine-id)" = uninitialized
! compgen -G 'root/etc/ssh/ssh_host*' >/dev/null || exit 1
install -m644 "$src/pi/TAMALINK.TXT" boot/TAMALINK.TXT
# Seal
sync
umount boot root
trap - EXIT
xz -T3 -3 -c base.img > "$build/TamaLink-Pi-arm64.img.xz"
(cd "$build"; sha256sum TamaLink-Pi-arm64.img.xz > TamaLink-Pi-arm64.img.xz.sha256)
