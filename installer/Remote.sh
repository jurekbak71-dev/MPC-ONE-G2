# Jerzy MPC Installer - remote operations, POSIX sh / BusyBox
set -eu
export LC_ALL=C
die() { printf '%s\n' "$*" >&2; exit 1; }
encode_stream() {
  if command -v base64 >/dev/null 2>&1; then
    value=$(base64) || return 1
    printf 'b:%s' "$(printf '%s' "$value" | tr -d '
')"
  else
    value=$(od -An -v -tx1) || return 1
    printf 'h:%s' "$(printf '%s' "$value" | tr -d ' 
')"
  fi
}
enc() { printf '%s' "$1" | encode_stream; }
exists() { [ -e "$1" ] || [ -L "$1" ]; }
safe_dir() { [ ! -L "$1" ] && [ -d "$1" ] || die "Unsafe or missing directory: $1"; }
ensure_dir() { if exists "$1"; then safe_dir "$1"; else mkdir "$1"; fi; }
safe_name() {
  case "$1" in ''|.|..|*/*|*\\*|*:*|*[[:cntrl:]]*) die "Unsafe folder";; esac
}
is_guid() { [ "${#1}" = 32 ] && case "$1" in *[!0-9a-fA-F]*) false;; *) true;; esac; }
archive_original() {
  id=${1%% - *}; is_guid "$id" || return 1
  [ "$1" != "$id" ] || return 1
  original=${1#* - }; safe_name "$original"
  printf '%s' "$original"
}
stage_name() { case "$1" in Jerzy-stage-*) is_guid "${1#Jerzy-stage-}";; *) false;; esac; }
read_model() {
  model=
  for file in /sys/firmware/devicetree/base/model /proc/device-tree/model; do
    if [ -r "$file" ]; then model=$(tr '\000' ' ' <"$file" 2>/dev/null) || model=; [ -z "$model" ] || break; fi
  done
  arch=$(uname -m 2>/dev/null) || arch=
}
is_mpc() {
  case "$(printf '%s' "$model" | tr '[:upper:]' '[:lower:]')" in *mpc*|*akai*|*inmusic*) ;; *) return 1;; esac
  case "$arch" in aarch64|arm64) return 0;; *) return 1;; esac
}
check_model() {
  read_model
  is_mpc || die "Not a confirmed ARM64 MPC (model=$model, arch=$arch)"
}
list_drives() {
  while read -r dev raw fs opts rest; do
    mount=$(printf '%b' "$raw")
    case "$mount" in /storage|/nvme|/media/*) ;; *) continue;; esac
    case "$fs" in tmpfs|proc|sysfs|devtmpfs|devpts|overlay) continue;; esac
    [ -d "$mount" ] && [ ! -L "$mount" ] || continue
    # /proc/mounts uses octal escaping, so these fields never contain literal tabs.
    printf 'MOUNT\t%s\t%s\t%s\n' "$raw" "$fs" "$opts"
  done </proc/mounts
}
check_root() {
  case "$root" in /storage|/nvme|/media/*) ;; *) die "Not a user content mount";; esac
  case "$root" in */../*|*/./*|*/..|*/.|*//*|*/ ) die "Unsafe mount path";; esac
  found=0
  while read -r dev raw fs opts rest; do
    mount=$(printf '%b' "$raw")
    [ "$mount" = "$root" ] || continue
    case "$fs" in tmpfs|proc|sysfs|devtmpfs|devpts|overlay) die "Not a content drive";; esac
    found=1
    case ",$opts," in *,rw,*) ;; *) die "Read-only drive";; esac
    if [ "$op" = install ]; then case ",$opts," in *,noexec,*) die "Drive mounted noexec; select internal storage";; esac; fi
    break
  done </proc/mounts
  [ "$found" = 1 ] || die "Drive is not mounted"
  safe_dir "$root"
  [ "$(cd "$root" && pwd -P)" = "$root" ] || die "Mount path contains a symlink"
}
parent_for() {
  case "$1" in 0) printf '%s/VST2 Plugins' "$root";; 1) printf '%s/Jerzy Trash' "$root";; 2) printf '%s/Jerzy Backups' "$root";; 3) printf '%s' "$root";; *) die "Unknown area";; esac
}
tree_ok() {
  [ -d "$1" ] && [ ! -L "$1" ] || return 1
  bad=$(find "$1" ! -type d ! -type f -print) || return 1
  [ -z "$bad" ]
}
fingerprint() {
  # Verify names + content + directory/file modification timestamps; no links or special files.
  (cd "$1" && { find . -print; find . -type f -exec sha256sum {} \;; find . -exec stat -c '%Y %n' {} \;; } | sort | sha256sum) | awk '{print $1}'
}
latest() { find "$1" -exec stat -c '%Y' {} \; | awk 'BEGIN{m=0} $1>m{m=$1} END{print m}'; }
size() { find "$1" -type f -exec wc -c {} \; | awk '{n+=$1} END{printf "%.0f",n}'; }
valid_library() {
  case "$2" in ''|/*|*\\*|*:*|*/../*|../*|*/..|..|*/./*|./*|*/.|.) return 1;; esac
  [ -f "$1/$2" ] && [ ! -L "$1/$2" ]
}
inspect() {
  area=$1; folder=$2; parent=$(parent_for "$area"); path="$parent/$folder"
  safe_name "$folder"; safe_dir "$parent"
  original=$folder
  case "$area" in
    1|2) original=$(archive_original "$folder") || return 1;;
    3) stage_name "$folder" || return 1;;
  esac
  tree_ok "$path" || return 1
  bytes=$(size "$path"); mt=$(latest "$path"); fp=$(fingerprint "$path")
  [ "${#fp}" = 64 ] || return 1
  if [ "$area" = 3 ]; then
    manifest=; files=
  else
    [ -f "$path/plugin.json" ] && [ "$(wc -c <"$path/plugin.json")" -le 1048576 ] || return 1
    manifest=$(encode_stream <"$path/plugin.json") || return 1
    files=$(cd "$path" && find . -type f -print | encode_stream) || return 1
  fi
  printf 'ITEM\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$area" "$(enc "$folder")" "$(enc "$original")" "$bytes" "$mt" "$fp" "$manifest" "$files"
}
scan() {
  # df -Pk outputs KiB; paths can contain spaces
  df -Pk "$root" | awk 'NR==2 {printf "CAP\t%s\t%s\n",$2,$4}'
  printf 'NOW\t%s\n' "$(date +%s)"
  for region in 0 1 2 3; do
    p=$(parent_for "$region")
    if ! exists "$p"; then continue; fi
    if [ -L "$p" ] || [ ! -d "$p" ]; then printf 'WARN\t%s\n' "$(enc "$p: blocked")"; continue; fi
    for d in "$p"/*; do
      [ -d "$d" ] || [ -L "$d" ] || continue
      folder=${d##*/}
      if [ "$region" = 3 ]; then stage_name "$folder" || continue; fi
      # isolated subprocess: invalid external names cannot terminate the scan
      if ! (inspect "$region" "$folder"); then printf 'BAD\t%s\t%s\n' "$region" "$(enc "$folder")"; fi
    done
  done
}
unlock() { rmdir "$root/.jerzy-installer-lock" 2>/dev/null || true; }
lock() { mkdir "$root/.jerzy-installer-lock" 2>/dev/null || die "Another operation or stale lock; check MPC before removing .jerzy-installer-lock"; trap unlock EXIT; trap 'exit 1' HUP INT TERM; }
manage() {
  action=$1; area=$2; folder=$3; expected=$4; library=$5; guid=$6
  safe_name "$folder"; is_guid "$guid" || die "Bad GUID"
  parent=$(parent_for "$area"); safe_dir "$parent"; path="$parent/$folder"
  lock
  record=$(inspect "$area" "$folder") || die "Unrecognized directory"
  actual=$(printf '%s\n' "$record" | cut -f7)
  [ "$actual" = "$expected" ] || die "Contents changed; refresh"
  if [ "$area" = 3 ]; then
    [ "$action" = purge ] && stage_name "$folder" || die "Forbidden stage operation"
    mt=$(latest "$path"); [ "$mt" -lt "$(( $(date +%s)-86400 ))" ] || die "Stage is younger than 24h"
  else
    valid_library "$path" "$library" || die "Missing recognized plugin library"
  fi
  case "$action:$area" in
    trash:0) target="$root/Jerzy Trash"; ensure_dir "$target"; dest="$target/$guid - $folder";;
    restore:1|restore:2) target="$root/VST2 Plugins"; ensure_dir "$target"; original=$(archive_original "$folder") || die "Bad archive"; dest="$target/$original";;
    purge:1|purge:2|purge:3) rm -rf "$path"; printf 'OK\n'; return;;
    *) die "Forbidden operation";;
  esac
  ! exists "$dest" || die "Destination already exists"
  mv "$path" "$dest"
  printf 'OK\n'
}
install() {
  name=$1; replace=$2; id=$3; count=$4
  safe_name "$name"; is_guid "$id" || die "Bad GUID"
  vst="$root/VST2 Plugins"; stage="$root/Jerzy-stage-$id"; dest="$vst/$name"; backup=
  lock
  cleanup() {
    if [ -n "$backup" ] && exists "$backup" && ! exists "$dest"; then mv "$backup" "$dest" || printf 'Restore backup manually: %s\n' "$backup" >&2; fi
    if [ -d "$stage" ] && [ ! -L "$stage" ]; then rm -rf "$stage"; fi
    unlock
  }
  ensure_dir "$vst"
  if exists "$dest"; then
    [ "$replace" = yes ] || die "Folder exists; use Update"
    tree_ok "$dest" && [ -f "$dest/plugin.json" ] || die "Existing unknown folder protected"
  fi
  mkdir "$stage"; trap cleanup EXIT
  tar -xof - -C "$stage"
  tree_ok "$stage" || die "Invalid staged files"
  safe_dir "$stage/payload"
  [ -f "$stage/payload/plugin.json" ] && [ -f "$stage/SHA256SUMS" ] || die "Incomplete upload"
  [ "$(find "$stage/payload" -type f | wc -l | tr -d ' ')" = "$count" ] || die "Unexpected file count"
  [ "$(wc -l <"$stage/SHA256SUMS" | tr -d ' ')" = "$count" ] || die "Invalid checksum count"
  (cd "$stage" && sha256sum -c SHA256SUMS >/dev/null) || die "Checksum verification failed"
  if exists "$dest"; then
    [ "$replace" = yes ] || die "Destination appeared during upload"
    tree_ok "$dest" && [ -f "$dest/plugin.json" ] || die "Existing unknown folder protected"
    bak="$root/Jerzy Backups"; ensure_dir "$bak"; backup="$bak/$id - $name"
    ! exists "$backup" || die "Backup exists"
    mv "$dest" "$backup"
  fi
  ! exists "$dest" || die "Destination appeared"
  mv "$stage/payload" "$dest"
  sync
  printf 'OK\n'
}
main() {
  op=$1; shift
  if [ "$op" = identify ]; then
    read_model
    printf 'JERZY_MPC_PROBE_V2\n'
    printf 'MODEL_RAW\t%s\n' "$model"
    printf 'ARCH\t%s\n' "$arch"
    if is_mpc; then list_drives; fi
    printf 'JERZY_MPC_PROBE_END\n'
    return
  fi
  check_model
  for util in sha256sum stat find tar wc awk sort cut; do command -v "$util" >/dev/null || die "MPC missing tool: $util"; done
  if [ "$op" != install ]; then command -v base64 >/dev/null 2>&1 || command -v od >/dev/null 2>&1 || die "MPC missing base64 and od"; fi
  root=$1; shift; check_root
  case "$op" in scan) scan;; manage) manage "$@";; install) install "$@";; *) die "Unknown operation";; esac
}
# Entry point is added by the Windows application, separate from the functions for tests.
