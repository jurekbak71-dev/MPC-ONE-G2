#!/bin/sh
set -eu
cd "$(dirname "$0")"
umask 077
log=./drumlog.log
if ! ( : > "$log" ) 2>/dev/null; then log=$(mktemp /tmp/drumlog-log.XXXXXX); fi
exec >>"$log" 2>&1
echo "Jerzy Drumlog Launcher v0.10.0"
date
pwd
uname -a
case "$(uname -m)" in aarch64|arm64) ;; *) echo "ARM64 required"; exit 2;; esac
dir=$(mktemp -d /tmp/jerzy-drumlog.XXXXXX)
trap 'rm -f "$dir/drumlog-screen"; rmdir "$dir"' EXIT
cp ./drumlog-screen "$dir/"
chmod 700 "$dir/drumlog-screen"
echo "Starting SDL and ALSA. MPC stays running."
rc=0
"$dir/drumlog-screen" "${DRUMLOG_ALSA_DEVICE:-default}" || rc=$?
echo "Exit $rc"
exit "$rc"
