#!/bin/sh
# Development launcher: no firmware writes, no host service changes.
set -eu
cd "$(dirname "$0")"
exec ./drumlog-screen "${DRUMLOG_ALSA_DEVICE:-default}"
