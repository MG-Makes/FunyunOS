#!/bin/sh
# Tests clock.sh with stand-ins for Onion's script and the Miyoo's programs.
set -e
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
export FUNYUN_SD="$root/sd" FUNYUN_TMP="$root/tmp" FUNYUN_JSONVAL="$root/bin/jsonval" LOG="$root/log"
net="$FUNYUN_SD/.tmp_update/script/network"
mkdir -p "$net" "$FUNYUN_TMP" "$root/bin"
echo 'echo "net $1 $([ -f "$FUNYUN_TMP/ntp_failed" ] && echo skipped)" >> "$LOG"' > "$net/update_networking.sh"
printf '#!/bin/sh\ncat "%s/wifi"\n' "$root" > "$root/bin/jsonval"
printf '#!/bin/sh\necho "hwclock $*" >> "$LOG"\n' > "$root/bin/hwclock"
printf '#!/bin/sh\n[ -f "%s/busy" ]\n' "$root" > "$root/bin/pgrep"
chmod +x "$root"/bin/*
export PATH="$root/bin:$PATH"

fail() { echo "clock test FAILED: $1"; exit 1; }
run() { : > "$LOG"; code=0; sh device/App/FunyunOS/clock.sh "$1" || code=$?; }

run save
[ $code = 0 ] && [ "$(cat "$LOG")" = "hwclock -u -w" ] || fail "save"
echo 0 > "$root/wifi"
run sync
[ $code = 1 ] && [ ! -s "$LOG" ] || fail "Wi-Fi off: Onion's script must not run"
echo 1 > "$root/wifi"
touch "$root/busy" "$FUNYUN_TMP/ntp_failed"
run sync
[ $code = 75 ] && [ ! -s "$LOG" ] && [ -f "$FUNYUN_TMP/ntp_failed" ] || fail "Onion busy: leave it alone"
rm "$root/busy"
run sync
[ $code = 0 ] && [ "$(cat "$LOG")" = "net check " ] || fail "sync: $(cat "$LOG")"
run other
[ $code = 2 ] && [ ! -s "$LOG" ] || fail "an unknown word does nothing"
rm "$net/update_networking.sh"
run sync
[ $code = 1 ] || fail "without Onion's script"
echo "clock test passed"
