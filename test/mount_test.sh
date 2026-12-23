#!/bin/sh
# Linux only, as root: can the updater replace advmenu.sh while setup.sh has it
# mounted over Onion's script? GitHub runs this on a FAT disk, like the card.
# Usage: sudo sh test/mount_test.sh <an empty folder on that disk>
set -e
dir="$1"
echo old > "$dir/advmenu.sh"
echo onion > "$dir/run_advmenu.sh"
echo new > "$dir/new.sh"
mount -o bind "$dir/advmenu.sh" "$dir/run_advmenu.sh"
mv -f "$dir/new.sh" "$dir/advmenu.sh"
mounted=$(cat "$dir/run_advmenu.sh")
now=$(cat "$dir/advmenu.sh")
umount "$dir/run_advmenu.sh"
[ "$now" = new ] || { echo "mount test FAILED: the file wasn't replaced"; exit 1; }
[ "$mounted" = old ] || { echo "mount test FAILED: Onion's side shows: $mounted"; exit 1; }
[ "$(cat "$dir/run_advmenu.sh")" = onion ] || { echo "mount test FAILED: Onion's script changed"; exit 1; }
echo "mount test passed"
