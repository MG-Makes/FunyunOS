#!/bin/sh
# Stands in for .tmp_update/bin/adv/run_advmenu.sh while FunyunOS start on
# boot is on. Onion's main loop runs it by its full path, at boot and after
# games. AdvanceMENU's own entry in Apps runs it as ./run_advmenu.sh.
TMP="${FUNYUN_TMP:-/tmp}"
app="${FUNYUN_SD:-/mnt/SDCARD}/App/FunyunOS"

case "$0" in
/*)
    if [ -f "$TMP/funyunos_next" ]; then
        rm -f "$TMP/funyunos_next"
        exec sh "$app/run.sh"
    fi
    ;;
esac
# Everything else is AdvanceMENU's: run its own script.
exec sh "$TMP/funyunos_advmenu_orig.sh"
