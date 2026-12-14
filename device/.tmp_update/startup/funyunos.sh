#!/bin/sh
# FunyunOS: come back to FunyunOS after a game.
#
# Onion and RedOnion run every .tmp_update/startup/*.sh when the device
# starts. After a game, Onion returns to AdvanceMENU when /tmp/run_advmenu
# exists. This puts FunyunOS's run.sh in AdvanceMENU's place with a bind
# mount (the way Onion itself swaps in MainUI), so it returns to FunyunOS
# instead. No file on the card is changed; the mount lasts until the device
# turns off. Delete this file to undo it.
#
# To start in FunyunOS: Tweaks > System > Startup > Application > AdvanceMENU.

app=/mnt/SDCARD/App/FunyunOS
target=/mnt/SDCARD/.tmp_update/bin/adv/run_advmenu.sh

[ -f "$app/funyunos" ] || exit 0
[ -f "$target" ] || exit 0

mount -o bind "$app/run.sh" "$target" && touch /tmp/funyunos_return
