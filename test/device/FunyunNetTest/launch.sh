#!/bin/sh
# A one-off test for the Miyoo: can Onion's curl reach GitHub, with its
# certificates checked against the list FunyunOS ships (cacert.pem)?
#
# It asks GitHub for the latest FunyunOS release and downloads the first
# 64 KB of its zip. It writes only result.txt, in its own folder.
# FUNYUN_SD can be overridden to try it on a computer.
SD="${FUNYUN_SD:-/mnt/SDCARD}"
here="$SD/App/FunyunNetTest"
bin="$SD/.tmp_update/bin"
out="$here/result.txt"
part="/tmp/funyun_nettest.$$"
api=https://api.github.com/repos/MG-Makes/FunyunOS/releases/latest
zip=https://github.com/MG-Makes/FunyunOS/releases/download/v0.3.1/FunyunOS-0.3.1.zip

# Onion starts apps with its sound helper loaded; curl doesn't need it.
unset LD_PRELOAD
trap 'rm -f "$part"' EXIT

panel() { [ -x "$bin/infoPanel" ] && "$bin/infoPanel" "$@" > /dev/null 2>&1; }

# get <name> <curl options...>: runs curl, writes down how it went and sets
# $code (curl's own result, 0 is good) and $http (GitHub's answer).
get() {
    name=$1; shift
    rm -f "$part"
    said=$("$bin/curl" -sS --proto =https --connect-timeout 15 --max-time 45 \
        -o "$part" -w '\n%{http_code} %{time_total}' "$@" 2>&1)
    code=$?
    last=$(echo "$said" | tail -n 1)
    http=${last%% *}
    size=$(wc -c 2> /dev/null < "$part" | tr -d ' ')
    {
        echo "$name: curl $code, http $http, ${last##* } s, ${size:-0} bytes"
        [ $code -eq 0 ] || echo "$said" | sed '$d' | sed 's/^/    /'
    } >> "$out"
}

# This panel stays until it finds /tmp/dismiss_info_panel.
rm -f /tmp/dismiss_info_panel
"$bin/infoPanel" -t "FunyunOS net test" -m "Asking GitHub...\nThis can take a minute." --persistent > /dev/null 2>&1 &
waiting=$!

{
    echo "FunyunOS net test"
    echo "onion: $(cat "$SD/.tmp_update/onionVersion/version.txt" 2> /dev/null)"
    echo "model: $(cat /tmp/deviceModel 2> /dev/null)"
    echo "date: $(date)"
    [ -e /dev/rtc0 ] && echo "clock chip: yes" || echo "clock chip: no"
    echo "wifi: $(cat /sys/class/net/wlan0/operstate 2> /dev/null)"
    echo "curl: $("$bin/curl" --version 2>&1 | head -n 1)"
} > "$out"

get "release check" --cacert "$here/cacert.pem" "$api"
api_code=$code; api_http=$http
grep -o '"tag_name": *"[^"]*"' "$part" 2> /dev/null | head -n 1 >> "$out"

get "download" --cacert "$here/cacert.pem" -L --proto-redir =https -r 0-65535 "$zip"
zip_code=$code; zip_http=$http; zip_size=${size:-0}

# Without our list. A failure (curl 60 or 77) shows the certificates really
# are being checked, and that we need to ship the list.
get "without our list (should fail)" "$api"

if [ $api_code -eq 0 ] && [ "$api_http" = 200 ] && [ $zip_code -eq 0 ] &&
    [ "$zip_http" = 206 ] && [ "$zip_size" -eq 65536 ]; then
    verdict="PASSED"
else
    verdict="FAILED"
fi
echo "$verdict" >> "$out"
sync

touch /tmp/dismiss_info_panel
sleep 2
kill -9 $waiting 2> /dev/null
wait $waiting 2> /dev/null
rm -f /tmp/dismiss_info_panel
panel -t "FunyunOS net test" -m "$verdict\nRelease check: curl $api_code, http $api_http\nDownload: curl $zip_code, http $zip_http\n$(date '+%Y-%m-%d %H:%M')"
exit 0
