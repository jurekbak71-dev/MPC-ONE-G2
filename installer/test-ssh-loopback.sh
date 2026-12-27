#!/bin/sh
# Real OpenSSH transport on an isolated CI runner. Fixture is NOT an MPC.
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
port=22222
me=$(id -un)
cleanup() {
  if [ -f "$work/pid" ]; then sudo kill "$(cat "$work/pid")" 2>/dev/null || true; fi
  rm -rf "$work"
}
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
remote() {
  ssh -T -p "$port" -o BatchMode=yes -o StrictHostKeyChecking=yes -o UserKnownHostsFile="$work/known" -o IdentitiesOnly=yes -i "$work/client" "$me@127.0.0.1" "$@"
}
(cat Remote.sh; printf '\nmain "$@"\n') >"$work/probe"
answer=$(remote "sh -s -- 'identify'" < "$work/probe")
printf '%s\n' "$answer" | grep -Fx JERZY_MPC_PROBE_V2 >/dev/null
printf '%s\n' "$answer" | grep -Fx JERZY_MPC_PROBE_END >/dev/null
printf '%s\n' "$answer" | grep -F 'ARCH' >/dev/null
echo 'PASS real SSH stdin probe with host key and batch authentication'
# Same stdin staging and binary transfer pattern as the app, confined to a temporary fixture.
mkdir -p "$work/root" "$work/build/payload/VST"
printf '{"name":"Test","version":"1","uid":"Test","file64":"VST/test.so"}' >"$work/build/payload/plugin.json"
printf 'binary\000data\377' >"$work/build/payload/VST/test.so"
(cd "$work/build"; find payload -type f -exec sha256sum {} \; > SHA256SUMS; tar -cf "$work/package.tar" payload SHA256SUMS)
# Call tested install function against fixture; never alter production check_model.
(cat Remote.sh; printf '\nroot=%s/root; install "$@"\n' "$work") > "$work/helper"
mkdir "$work/remote"
remote "umask 077; cat > '$work/remote/helper.sh'; sha256sum '$work/remote/helper.sh'" < "$work/helper" > "$work/hash"
[ "$(cut -d' ' -f1 "$work/hash")" = "$(sha256sum "$work/helper" | cut -d' ' -f1)" ]
remote "sh '$work/remote/helper.sh' 'Test Plugin' no 11111111111111111111111111111111 2" < "$work/package.tar" | grep -Fx OK
cmp "$work/build/payload/VST/test.so" "$work/root/VST2 Plugins/Test Plugin/VST/test.so"
echo 'PASS real SSH verified helper and binary TAR transfer into fixture'
remote "rm -f '$work/remote/helper.sh'; rmdir '$work/remote'"
[ ! -e "$work/remote" ]
echo 'PASS real SSH private helper cleanup'
