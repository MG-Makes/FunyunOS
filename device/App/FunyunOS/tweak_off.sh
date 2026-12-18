#!/bin/sh
menulabel="FunyunOS: turn off start on boot"
tooltip="Also stops returning to FunyunOS\nafter games. Turn it back on in\nFunyunOS, under Profile."
setup="${FUNYUN_SD:-/mnt/SDCARD}/App/FunyunOS/setup.sh"
# FunyunOS was deleted: just take this entry away.
[ -f "$setup" ] || { rm -f "$0"; exit 0; }
exec sh "$setup" off
