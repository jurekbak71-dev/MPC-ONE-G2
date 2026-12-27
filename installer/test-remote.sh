#!/bin/sh
set -eu
cd "$(dirname "$0")"
. ./Remote.sh
root=$(mktemp -d)
work=$(mktemp -d)
cleanup_test(){ rm -rf "$root" "$work"; }
trap cleanup_test EXIT
mkdir "$root/Projects" "$root/Samples"
printf '%s' project >"$root/Projects/project.xpj"
printf '%s' sample >"$root/Samples/sample.wav"
mkdir -p "$work/payload/VST" "$work/payload/Plugin Skins"
printf '{"name":"Test","version":"1","uid":"Test","file64":"VST/test.so"}' >"$work/payload/plugin.json"
printf library >"$work/payload/VST/test.so"
printf 1 >"$work/payload/Plugin Skins/TUI.json"
(cd "$work"; find payload -type f -exec sha256sum {} \; > SHA256SUMS; tar -cf "$work/one.tar" payload SHA256SUMS)
id=11111111111111111111111111111111
id2=22222222222222222222222222222222
id3=33333333333333333333333333333333
name="Test O'Name"
(install "$name" no "$id" 3 <"$work/one.tar")
path="$root/VST2 Plugins/$name"
[ "$(cat "$path/Plugin Skins/TUI.json")" = 1 ]; echo 'PASS SSH shell install and readback'
if (install "$name" no "$id" 3 <"$work/one.tar"); then exit 1; fi
echo 'PASS no overwrite'
printf 2 >"$work/payload/Plugin Skins/TUI.json"
(cd "$work"; find payload -type f -exec sha256sum {} \; > SHA256SUMS; tar -cf "$work/two.tar" payload SHA256SUMS)
(install "$name" yes "$id2" 3 <"$work/two.tar")
[ "$(cat "$path/Plugin Skins/TUI.json")" = 2 ]
[ "$(cat "$root/Jerzy Backups/$id2 - $name/Plugin Skins/TUI.json")" = 1 ]; echo 'PASS update preserves backup'
printf fake >"$work/payload/Plugin Skins/TUI.json"
(cd "$work"; tar -cf "$work/bad.tar" payload SHA256SUMS)
if (install "$name" yes "$id3" 3 <"$work/bad.tar"); then exit 1; fi
[ "$(cat "$path/Plugin Skins/TUI.json")" = 2 ]; echo 'PASS corrupted transfer rejected before commit'
fp=$(fingerprint "$path")
report=$(scan)
printf '%s\n' "$report" | grep '^ITEM' >/dev/null
printf extra >>"$path/Plugin Skins/TUI.json"
if (manage trash 0 "$name" "$fp" 'VST/test.so' "$id"); then exit 1; fi
echo 'PASS stale selection rejected'
fp=$(fingerprint "$path")
(manage trash 0 "$name" "$fp" 'VST/test.so' "$id")
[ ! -d "$path" ]; archive="$id - $name"; tr="$root/Jerzy Trash/$archive"; [ -d "$tr" ]
echo 'PASS trash'
(manage restore 1 "$archive" "$(fingerprint "$tr")" 'VST/test.so' "$id3")
[ -d "$path" ] && [ ! -d "$tr" ]; echo 'PASS restore'
if (manage purge 0 "$name" "$(fingerprint "$path")" 'VST/test.so' "$id"); then exit 1; fi
echo 'PASS no permanent installed deletion'
backup="$root/Jerzy Backups/$id2 - $name"
(manage purge 2 "$id2 - $name" "$(fingerprint "$backup")" 'VST/test.so' "$id")
[ ! -d "$backup" ]; echo 'PASS purge explicit backup'
mkdir "$root/Jerzy-stage-$id"; printf tmp >"$root/Jerzy-stage-$id/partial"
if (manage purge 3 "Jerzy-stage-$id" "$(fingerprint "$root/Jerzy-stage-$id")" "" "$id"); then exit 1; fi
touch -d '2 days ago' "$root/Jerzy-stage-$id/partial" "$root/Jerzy-stage-$id"
(manage purge 3 "Jerzy-stage-$id" "$(fingerprint "$root/Jerzy-stage-$id")" "" "$id")
[ ! -d "$root/Jerzy-stage-$id" ]; echo 'PASS old stage only'
ln -s "$root/Projects" "$root/VST2 Plugins/Link"
if (manage trash 0 Link x 'project.xpj' "$id"); then exit 1; fi
[ "$(cat "$root/Projects/project.xpj")" = project ] && [ "$(cat "$root/Samples/sample.wav")" = sample ]
echo 'PASS symlink and user data protection'
echo 'REMOTE POSIX SHELL PASS (local fixture, no real MPC)'
