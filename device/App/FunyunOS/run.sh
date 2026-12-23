#!/bin/sh
# Runs FunyunOS on Onion or RedOnion.
#
# Started two ways:
# - from Onion's Apps list (launch.sh calls this), and
# - by advmenu.sh, at boot or after a game, when start on boot is on
#   (setup.sh puts advmenu.sh in AdvanceMENU's place).
#
# When you pick a game, FunyunOS writes .tmp_update/cmd_to_run.sh and exits
# with 0. Onion's main loop then runs the game. /tmp/quick_switch tells it
# to keep cmd_to_run.sh until then, and /tmp/run_advmenu brings us back here
# after the game, the same way AdvanceMENU's own scripts do it.
# /tmp/funyunos_next marks that return as ours, not AdvanceMENU's.

SD="${FUNYUN_SD:-/mnt/SDCARD}" # these two can be overridden for testing
TMP="${FUNYUN_TMP:-/tmp}"
appdir="$SD/App/FunyunOS"
sysdir="$SD/.tmp_update"

# Install an update that's ready, or go back from one that doesn't open. It
# runs from a copy, because it may replace itself. When it changed something
# (10), start over with the run.sh that's there now.
update() {
    [ -d "$appdir/.update" ] && cp "$appdir/update.sh" "$TMP/funyunos_update.sh" || return 0
    sh "$TMP/funyunos_update.sh" "$@"
    [ $? -ne 10 ] || exec sh "$appdir/run.sh"
}
update start

# A fresh file each time (rm, not overwrite): when we were started from the
# Apps list, Onion's shell is still reading the old one.
rm -f "$sysdir/cmd_to_run.sh"

# Back from a game FunyunOS started: open in front of it. Turned on or
# opened from Apps: open in the overworld. (/tmp is empty after a restart.)
back=""
if [ -f "$TMP/funyunos_played" ]; then
    back="--back"
    rm -f "$TMP/funyunos_played"
fi

# Sound: start Onion's audio server and use its sound helper, the way
# Onion starts its own menu (launch_main_ui in runtime.sh). Without them
# FunyunOS can't open the sound device.
miyoodir="$SD/miyoo"
if ! pgrep audioserver > /dev/null; then
    defvol=$(echo $(/customer/app/jsonval vol) | awk '{ printf "%.0f\n", 48 * (log(1 + $1) / log(10)) - 60 }')
    $miyoodir/app/audioserver $defvol &
    sleep 0.5
fi

cd "$appdir"
LD_PRELOAD="$miyoodir/lib/libpadsp.so" ./funyunos $back > "$appdir/log.txt" 2>&1
picked=$?
update ended $picked
# 3: "install it now", from the Updates screen
[ $picked -ne 3 ] || exec sh "$appdir/run.sh"

if [ $picked -eq 0 ] && [ -f "$sysdir/cmd_to_run.sh" ]; then
    touch "$TMP/quick_switch"
    touch "$TMP/funyunos_played"
    # Come back after the game, but only when we're standing in for
    # AdvanceMENU; otherwise Onion would open AdvanceMENU itself.
    [ -f "$TMP/funyunos_return" ] && touch "$TMP/funyunos_next" "$TMP/run_advmenu"
fi
sync
exit 0
