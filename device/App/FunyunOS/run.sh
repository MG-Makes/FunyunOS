#!/bin/sh
# Runs FunyunOS on Onion or RedOnion.
#
# Started two ways:
# - from Onion's Apps list (launch.sh calls this), and
# - by Onion's main loop in place of AdvanceMENU, after a game, when the
#   startup script (.tmp_update/startup/funyunos.sh) has put this file over
#   .tmp_update/bin/adv/run_advmenu.sh. Onion runs that file when
#   /tmp/run_advmenu exists and no game is waiting.
#
# When you pick a game, FunyunOS writes .tmp_update/cmd_to_run.sh and exits
# with 0. Onion's main loop then runs the game. /tmp/quick_switch tells it
# to keep cmd_to_run.sh until then, and /tmp/run_advmenu brings us back here
# after the game, the same way AdvanceMENU's own scripts do it.

appdir=/mnt/SDCARD/App/FunyunOS
sysdir=/mnt/SDCARD/.tmp_update

# A fresh file each time (rm, not overwrite): when we were started from the
# Apps list, Onion's shell is still reading the old one.
rm -f "$sysdir/cmd_to_run.sh"

# Back from a game FunyunOS started: open in front of it. Turned on or
# opened from Apps: open in the overworld. (/tmp is empty after a restart.)
back=""
if [ -f /tmp/funyunos_played ]; then
    back="--back"
    rm -f /tmp/funyunos_played
fi

# Sound: start Onion's audio server and use its sound helper, the way
# Onion starts its own menu (launch_main_ui in runtime.sh). Without them
# FunyunOS can't open the sound device.
miyoodir=/mnt/SDCARD/miyoo
if ! pgrep audioserver > /dev/null; then
    defvol=$(echo $(/customer/app/jsonval vol) | awk '{ printf "%.0f\n", 48 * (log(1 + $1) / log(10)) - 60 }')
    $miyoodir/app/audioserver $defvol &
    sleep 0.5
fi

cd "$appdir"
LD_PRELOAD="$miyoodir/lib/libpadsp.so" ./funyunos $back > "$appdir/log.txt" 2>&1
picked=$?

if [ $picked -eq 0 ] && [ -f "$sysdir/cmd_to_run.sh" ]; then
    touch /tmp/quick_switch
    touch /tmp/funyunos_played
    # Come back after the game, but only when this file stands in for
    # AdvanceMENU; otherwise Onion would open AdvanceMENU itself.
    [ -f /tmp/funyunos_return ] && touch /tmp/run_advmenu
fi
sync
exit 0
