#!/bin/sh
# FunyunOS: "start on boot and return after games", on or off.
#
#   setup.sh on     add our startup file and Tweaks entry, remember "on"
#   setup.sh off    remove both, remember "off"
#   setup.sh mount  stand in for AdvanceMENU until the device turns off
#   setup.sh refresh  after an update: bring our two files up to date, if they're there
#
# No Onion file is changed. SD and TMP can be overridden for testing.
SD="${FUNYUN_SD:-/mnt/SDCARD}"
TMP="${FUNYUN_TMP:-/tmp}"
app="$SD/App/FunyunOS"
sysdir="$SD/.tmp_update"
target="$sysdir/bin/adv/run_advmenu.sh"
startup="$sysdir/startup/funyunos.sh"
tweak="$sysdir/script/diagnostics/funyunos_off.sh"

do_mount() {
    [ -f "$TMP/funyunos_return" ] && return 0
    [ -f "$target" ] || return 1
    # AdvanceMENU's script finds its program from its own folder. We keep a
    # copy of it with the folder written in, to run it from anywhere.
    grep -q '^progdir=' "$target" || return 1
    sed "s|^progdir=.*|progdir=$sysdir/bin/adv|" "$target" > "$TMP/funyunos_advmenu_orig.sh" || return 1
    mount -o bind "$app/advmenu.sh" "$target" || return 1
    touch "$TMP/funyunos_return"
}

case "$1" in
mount)
    do_mount
    ;;
refresh)
    # The mount keeps showing the old advmenu.sh until a restart, which works.
    renew() {
        [ -f "$2" ] || return 0
        cmp -s "$1" "$2" || { cp "$1" "$2.tmp" && mv -f "$2.tmp" "$2"; }
    }
    renew "$app/startup.sh" "$startup"
    renew "$app/tweak_off.sh" "$tweak"
    ;;
on)
    do_mount || exit 1
    mkdir -p "$sysdir/startup" "$sysdir/script/diagnostics" || exit 1
    cp "$app/startup.sh" "$startup" || exit 1
    # Tweaks lists it under Advanced > Diagnostics, if this Onion has that.
    cp "$app/tweak_off.sh" "$tweak" || exit 1
    echo on > "$app/boot.txt" || exit 1
    sync
    ;;
off)
    echo off > "$app/boot.txt" || exit 1
    rm -f "$startup" "$tweak"
    if [ -f "$TMP/funyunos_return" ]; then
        # If it can't be undone now, advmenu.sh still opens AdvanceMENU,
        # and a restart clears it.
        umount "$target" 2> /dev/null
        rm -f "$TMP/funyunos_return" "$TMP/funyunos_next"
    fi
    sync
    ;;
*)
    exit 2
    ;;
esac
