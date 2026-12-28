#!/bin/sh
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
port=22222
me=$(id -un)
cleanup() { if [ -f "$work/pid" ]; then sudo kill "$(cat "$work/pid")" 2>/dev/null || true; fi; rm -rf "$work"; }
trap cleanup EXIT
ssh-keygen -q -t ed25519 -N '' -f "$work/host"
ssh-keygen -q -t ed25519 -N '' -f "$work/client"
cp "$work/client.pub" "$work/authorized_keys"
printf '[127.0.0.1]:%s %s\n' "$port" "$(cat "$work/host.pub")" > "$work/known"
cat > "$work/sshd.conf" <<EOF
Port $port
ListenAddress 127.0.0.1
HostKey $work/host
PidFile $work/pid
AuthorizedKeysFile $work/authorized_keys
PubkeyAuthentication yes
PasswordAuthentication no
KbdInteractiveAuthentication no
UsePAM yes
StrictModes no
AllowUsers $me
PermitRootLogin no
LogLevel ERROR
EOF
sudo mkdir -p /run/sshd
sudo /usr/sbin/sshd -f "$work/sshd.conf"
mkdir "$work/storage" "$work/local"
dotnet run --project Tests.csproj -- "$work/storage" "$work/local" "$me" "$work/known" "$work/client" "$port"
