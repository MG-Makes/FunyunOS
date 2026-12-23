#!/bin/sh
# FunyunOS runs this to help Onion get the time right. See src/clock.h.
#   clock.sh sync   asks Onion to set the time over the internet again
#   clock.sh save   writes the time to the clock chip, as UTC
SD="${FUNYUN_SD:-/mnt/SDCARD}"
TMP="${FUNYUN_TMP:-/tmp}"
net="$SD/.tmp_update/script/network/update_networking.sh"

case "$1" in
save)
    exec hwclock -u -w
    ;;
sync)
    # Only with Wi-Fi on: otherwise Onion's script would turn it off.
    [ "$("${FUNYUN_JSONVAL:-/customer/app/jsonval}" wifi)" = 1 ] && [ -f "$net" ] || exit 1
    # 75: it's still busy with its own try. FunyunOS asks again later.
    pgrep -f update_networking.sh > /dev/null && exit 75
    rm -f "$TMP/ntp_failed" # it makes Onion skip a try
    sh "$net" check
    exit 0
    ;;
esac
exit 2
