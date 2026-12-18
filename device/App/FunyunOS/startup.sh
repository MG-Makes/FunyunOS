#!/bin/sh
# FunyunOS: start in FunyunOS, and come back to it after games.
#
# Onion and RedOnion run every .tmp_update/startup/*.sh when the device
# starts, before they decide what to open. FunyunOS put this file there
# because you said yes to it. To undo: FunyunOS > Profile, or delete it.
SD="${FUNYUN_SD:-/mnt/SDCARD}"
TMP="${FUNYUN_TMP:-/tmp}"
app="$SD/App/FunyunOS"

[ -f "$app/funyunos" ] || exit 0
[ "$(cat "$app/boot.txt" 2> /dev/null)" = on ] || exit 0

sh "$app/setup.sh" mount || exit 0
# Onion opens AdvanceMENU's script when run_advmenu exists; funyunos_next
# tells it that this time it's for FunyunOS.
touch "$TMP/funyunos_next" "$TMP/run_advmenu"
