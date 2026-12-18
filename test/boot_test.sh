#!/bin/sh
# Tests the start-on-boot scripts against a pretend card. mount, umount and
# the programs are stand-ins, so this runs on any computer.
set -e
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
export FUNYUN_SD="$root/sd" FUNYUN_TMP="$root/tmp"
app="$FUNYUN_SD/App/FunyunOS"
adv="$FUNYUN_SD/.tmp_update/bin/adv"
startup="$FUNYUN_SD/.tmp_update/startup/funyunos.sh"
tweak="$FUNYUN_SD/.tmp_update/script/diagnostics/funyunos_off.sh"
mkdir -p "$app" "$adv" "$FUNYUN_TMP" "$root/bin"
cp device/App/FunyunOS/*.sh "$app/"
touch "$app/funyunos"
echo 'echo funyunos' > "$app/run.sh"
# like Onion's: finds its program from its own folder
printf 'progdir=`dirname "$0"`\ncd $progdir\n./advmenu\n' > "$adv/run_advmenu.sh"
printf '#!/bin/sh\necho advancemenu\n' > "$adv/advmenu"
chmod +x "$adv/advmenu"
# a bind mount, as a swap of the two files
printf '#!/bin/sh\ncp "$4" "$4.real"; cp "$3" "$4"\n' > "$root/bin/mount"
printf '#!/bin/sh\nmv "$1.real" "$1"\n' > "$root/bin/umount"
chmod +x "$root/bin/mount" "$root/bin/umount"
export PATH="$root/bin:$PATH"

fail() { echo "boot test FAILED: $1"; exit 1; }
main_loop() { sh "$adv/run_advmenu.sh"; }                  # Onion, by full path
from_apps() { (cd "$adv" && sh ./run_advmenu.sh); }        # AdvanceMENU in Apps
reboot() {
    [ -f "$adv/run_advmenu.sh.real" ] && umount "$adv/run_advmenu.sh"
    rm -rf "$FUNYUN_TMP"; mkdir "$FUNYUN_TMP"
    if [ -f "$startup" ]; then sh "$startup"; fi
}

reboot
[ ! -f "$FUNYUN_TMP/run_advmenu" ] || fail "did something before being asked"

sh "$app/setup.sh" on
[ -f "$startup" ] && [ -f "$tweak" ] || fail "on: files missing"
[ "$(main_loop)" = advancemenu ] || fail "on, no game picked: AdvanceMENU expected"

reboot
[ -f "$FUNYUN_TMP/run_advmenu" ] || fail "boot: Onion not asked to open us"
[ "$(main_loop)" = funyunos ] || fail "boot: FunyunOS expected"
[ "$(from_apps)" = advancemenu ] || fail "Apps: AdvanceMENU expected"
[ "$(main_loop)" = advancemenu ] || fail "after an AdvanceMENU game: AdvanceMENU expected"
touch "$FUNYUN_TMP/funyunos_next"
[ "$(from_apps)" = advancemenu ] || fail "Apps with a leftover marker: AdvanceMENU expected"
[ "$(main_loop)" = funyunos ] || fail "after a FunyunOS game: FunyunOS expected"

sh "$tweak"
[ ! -f "$startup" ] && [ ! -f "$tweak" ] || fail "off: files left behind"
[ "$(cat "$app/boot.txt")" = off ] || fail "off: not remembered"
[ "$(main_loop)" = advancemenu ] || fail "off: AdvanceMENU not restored"
reboot
[ ! -f "$FUNYUN_TMP/run_advmenu" ] || fail "off: still boots"

sh "$app/setup.sh" on
rm "$app/funyunos"
reboot
[ ! -f "$FUNYUN_TMP/run_advmenu" ] || fail "program deleted: still boots"
cp "$tweak" "$root/tweak"; rm "$app/setup.sh"; sh "$root/tweak"
[ ! -f "$root/tweak" ] || fail "app deleted: Tweaks entry should remove itself"

# a script we don't recognise: leave it alone and say it didn't work
reboot
cp device/App/FunyunOS/setup.sh "$app/"
echo 'echo other' > "$adv/run_advmenu.sh"
if sh "$app/setup.sh" on; then fail "unknown script: should refuse"; fi
echo "boot test passed"
