#!/bin/sh
# Installs FunyunOS updates, and goes back to the old version if the new one
# doesn't open.
#
#   update.sh prepare <version> <size> <sha256>
#       FunyunOS runs this after downloading .update/FunyunOS.zip and its
#       signature. It checks both, unpacks the zip beside the app and checks
#       every file. Nothing of the installed version changes yet.
#   update.sh start
#       run.sh runs this before opening FunyunOS. It installs a prepared
#       update, finishes one that was cut short, or goes back.
#   update.sh ended <exit code>
#       run.sh runs this after FunyunOS closes: did the new version work?
#
# "start" and "ended" exit with 10 when they changed the app's files, so run.sh
# must start over.
#
# Everything happens in App/FunyunOS/.update, and .update/state says how far it
# got. The power can go at any moment, so each step can be done again:
#   ready V       new/ holds a checked version V
#   swapping V    moving files from new/ into the app; old/ holds the old ones
#   swapped V     done, not opened yet
#   trying V N    opened N times, and it hasn't said it works
#   undoing V     moving the old files back
#   failed V      V didn't work, and the old version is back
#   done V        V works (FunyunOS writes this itself after a few seconds)
#
# Only files on a release's own list (files.txt) are ever replaced or removed.
# Your name, settings and songs aren't on it.
SD="${FUNYUN_SD:-/mnt/SDCARD}"
TMP="${FUNYUN_TMP:-/tmp}"
app="$SD/App/FunyunOS"
up="$app/.update"
new="$up/new"
old="$up/old"
plan="$old/plan.txt"
PATH="$SD/.tmp_update/bin:$PATH"
# grep, sed, awk and sh are the Miyoo's own, which act like BusyBox 1.20 from
# 2012. Its "grep -x" never matches, so don't use that.
unset LD_PRELOAD # Onion's sound helper

WRONG_SIZE=20 WRONG_SUM=21 WRONG_SIGNATURE=22 CARD_FULL=23 WRONG_FILES=24 BROKEN=25

# For the tests: lose the power after the Nth step.
steps=0
step() {
    steps=$((steps + 1))
    [ "$steps" != "${FUNYUN_STOP_AT:-0}" ] || kill -9 $$
}

say() {
    { echo "$*" > "$up/state.tmp" && sync && mv -f "$up/state.tmp" "$up/state" && sync; } || return 1
    step
}

showing=""
panel() {
    [ -x "$SD/.tmp_update/bin/infoPanel" ] || return 0
    rm -f "${TMP:?}/dismiss_info_panel"
    "$SD/.tmp_update/bin/infoPanel" -t "FunyunOS" -m "$1" --persistent > /dev/null 2>&1 &
    showing=$!
}
panel_off() {
    [ -n "$showing" ] || return 0
    touch "$TMP/dismiss_info_panel"
    sleep 1
    kill -9 "$showing" 2> /dev/null
    wait "$showing" 2> /dev/null
    rm -f "${TMP:?}/dismiss_info_panel"
    showing=""
}

# The names on a files.txt. Its first line is "FunyunOS <version>", then
# "<sha256> *<name>" for each file.
names() { sed -n 's/^[0-9a-f]\{64\} \*//p' "$1"; }

# Is it a list we can trust to only touch FunyunOS's own files?
good_list() {
    [ -f "$1" ] || return 1
    sed 1d "$1" | grep -qvE '^[0-9a-f]{64} \*[A-Za-z0-9_][A-Za-z0-9_+-]*([./][A-Za-z0-9_+-]+)*$' && { echo "files.txt has a line it shouldn't" >&2; return 1; }
    names "$1" | grep -qE '^(name|boot|colours|computer|console_order|music|volume|last_time|room|state|log|update|testing)\.txt$' && { echo "files.txt names a personal file" >&2; return 1; }
    [ "$(names "$1" | grep -cE '^(funyunos|(launch|run|setup|update)\.sh|update_key\.pem)$')" = 6 ] || { echo "files.txt misses one of the main files" >&2; return 1; }
}

# Do the files in folder $1 match the list $2?
files_match() {
    sed 1d "$2" > "$up/want.tmp"
    # the names have no spaces: good_list saw to that
    (cd "$1" && openssl dgst -sha256 -r $(names "$2")) > "$up/have.tmp" 2> /dev/null
    cmp -s "$up/want.tmp" "$up/have.tmp"
    match=$?
    rm -f "${up:?}/want.tmp" "${up:?}/have.tmp"
    return $match
}

free_kb() { df -kP "$app" | awk 'NR==2 {print $4}'; }

version_ok() { echo "$1" | grep -qE '^[0-9]{1,4}\.[0-9]{1,4}\.[0-9]{1,4}$'; }

# Is version $1 newer than $2?
newer() {
    echo "$1.$2" | awk -F. '{ for (i = 1; i <= 3; i++) if ($i + 0 != $(i + 3) + 0) exit !($i + 0 > $(i + 3) + 0); exit 1 }'
}

good_unpacked() {
    [ "$(head -n 1 "$new/files.txt" 2> /dev/null)" = "FunyunOS $version" ] || { echo "its files.txt isn't for $version" >&2; return 1; }
    good_list "$new/files.txt" || return 1
    files_match "$new" "$new/files.txt" || { echo "its files don't match its files.txt" >&2; return 1; }
    for f in "$new"/*.sh; do sh -n "$f" || return 1; done
}

prepare() {
    said=""
    version=$1 size=$2 sum=$3 zip="$up/FunyunOS.zip"
    version_ok "$version" || return $BROKEN
    [ -f "$app/update_key.pem" ] && command -v 7z > /dev/null && command -v openssl > /dev/null || return $BROKEN
    [ "$(wc -c < "$zip" | tr -d ' ')" = "$size" ] || return $WRONG_SIZE
    [ "$(openssl dgst -sha256 -r "$zip" | cut -c 1-64)" = "$sum" ] || return $WRONG_SUM
    openssl dgst -sha256 -verify "$app/update_key.pem" -signature "$zip.sig" "$zip" > /dev/null 2>&1 || return $WRONG_SIGNATURE

    # What's in it: only FunyunOS/... and INSTALL.txt, and no way out of there.
    7z l -slt "$zip" 2> /dev/null | tr -d '\r' | sed '1,/^----------/d' > "$up/listing.tmp"
    sed -n 's/^Path = //p' "$up/listing.tmp" > "$up/names.tmp"
    [ -s "$up/names.tmp" ] || return $WRONG_FILES
    grep -qvE '^(INSTALL\.txt|FunyunOS(/[A-Za-z0-9_+-]+([./][A-Za-z0-9_+-]+)*)?/?)$' "$up/names.tmp" && { echo "a name in the zip isn't allowed" >&2; return $WRONG_FILES; }
    # room for the new files and a copy of the old ones
    need=$(awk '/^Size = / { n += $3 } END { print int(n / 1024) * 2 + 4096 }' "$up/listing.tmp")
    [ "$(free_kb)" -ge "$need" ] || return $CARD_FULL

    rm -rf "${new:?}" "${up:?}/unpacked"
    # 7z can end with an error only because FAT has no permissions to set, so
    # what counts is whether every file is right.
    7z x -y -o"$up/unpacked" "$zip" > "$up/unpack.tmp" 2>&1 || said="7z ended with $?: $(grep -iE 'error|warning|denied|permitted' "$up/unpack.tmp" | head -n 3)"
    if ! mv "$up/unpacked/FunyunOS" "$new" || ! good_unpacked; then
        echo "$said" >&2
        [ "$(free_kb)" -lt 1024 ] && return $CARD_FULL
        return $WRONG_FILES
    fi
    rm -rf "${up:?}/unpacked" "${zip:?}" "${zip:?}.sig"
    say "ready $version" || return $CARD_FULL
}

# The start on boot files outside our folder are copies: bring them up to date.
refresh() { sh "$app/setup.sh" refresh; }

undo() {
    say "undoing $version"
    [ -f "$app/log.txt" ] && cp "$app/log.txt" "$up/failed_log.txt" # to find out why
    # what the new version added goes first, to make room
    while read -r kind f; do
        [ "$kind" = add ] && rm -f "${app:?}/${f:?}" && step
    done < "$plan"
    while read -r kind f; do
        [ "$kind" != add ] && [ -e "$old/$f" ] || continue
        mkdir -p "$(dirname "$app/$f")"
        mv -f "$old/$f" "$app/$f"
        step
    done < "$plan"
    sync
    refresh
    say "failed $version"
    rm -rf "${new:?}" "${old:?}"
    return 10
}

swap() {
    while read -r kind f; do
        case $kind in
        add | change)
            [ -e "$new/$f" ] || continue # moved before the power went
            mkdir -p "$(dirname "$app/$f")"
            mv -f "$new/$f" "$app/$f"
            ;;
        remove) rm -f "${app:?}/${f:?}" ;;
        esac
        step
    done < "$plan"
    sync
    files_match "$app" "$app/files.txt" || { undo; return; }
    refresh
    say "swapped $version"
    rm -rf "${new:?}"
    return 10
}

forget() { rm -rf "${up:?}/state" "${new:?}" "${old:?}"; }

# Copies the old files to old/, then swaps.
install() {
    now=$(sed -n '1s/^FunyunOS //p' "$app/files.txt" 2> /dev/null)
    if ! good_list "$new/files.txt" || ! files_match "$new" "$new/files.txt" ||
        { [ -n "$now" ] && ! newer "$version" "$now"; }; then
        forget # damaged since, or somebody copied a newer version by hand
        return 0
    fi
    rm -rf "${old:?}"
    mkdir -p "$old"
    step
    { names "$new/files.txt"; echo files.txt; } | while read -r f; do
        if [ ! -e "$app/$f" ]; then echo "add $f"
        elif ! cmp -s "$new/$f" "$app/$f"; then echo "change $f"; fi
    done > "$plan"
    # files the new version no longer has, unless they were changed by hand
    if good_list "$app/files.txt"; then
        names "$new/files.txt" > "$up/names.tmp"
        names "$app/files.txt" | awk -v list="$up/names.tmp" 'BEGIN { while ((getline name < list) > 0) kept[name] = 1 } !($0 in kept)' | while read -r f; do
            [ -f "$app/$f" ] || continue
            sum=$(openssl dgst -sha256 -r "$app/$f" | cut -c 1-64)
            awk -v want="$sum *$f" '$0 == want { found = 1 } END { exit !found }' "$app/files.txt" && echo "remove $f"
        done >> "$plan"
    fi
    while read -r kind f; do
        [ "$kind" = add ] && continue
        mkdir -p "$(dirname "$old/$f")"
        cp "$app/$f" "$old/$f" && cmp -s "$app/$f" "$old/$f" || { forget; return 0; }
        step
    done < "$plan"
    sync
    say "swapping $version" || { forget; return 0; }
    swap
}

start() {
    [ -d "$up" ] || return 0
    word="" version="" tries=""
    [ -f "$up/state" ] && read -r word version tries < "$up/state"
    version_ok "$version" || word=""
    # what's left of a download that was cut short
    rm -rf "${up:?}"/*.tmp "${up:?}/unpacked" "${up:?}/FunyunOS.zip" "${up:?}/FunyunOS.zip.sig"
    case $word in
    ready)
        panel "Installing version $version...\nDon't turn off."
        install
        ;;
    swapping)
        panel "Installing version $version...\nDon't turn off."
        swap
        ;;
    swapped) say "trying $version 1" ;;
    trying)
        # turned off before it said it works: give it one more go
        [ "$tries" = 1 ] && { say "trying $version 2"; return 0; }
        panel "Version $version didn't open.\nPutting the old one back..."
        undo
        ;;
    undoing)
        panel "Putting the old version back...\nDon't turn off."
        undo
        ;;
    done | failed) rm -rf "${new:?}" ;;
    *) forget ;;
    esac
}

ended() {
    [ -f "$up/state" ] || return 0
    read -r word version tries < "$up/state"
    [ "$word" = trying ] && version_ok "$version" || return 0
    case $1 in
    0 | 2 | 3) say "done $version" ;;    # closed the normal way
    137 | 143) ;;                        # ended by Onion, turning off
    *)
        panel "Version $version didn't open.\nPutting the old one back..."
        undo
        ;;
    esac
}

case "$1" in
prepare | start | ended)
    what=$1
    shift
    $what "$@"
    result=$?
    panel_off
    exit $result
    ;;
*) exit $BROKEN ;;
esac
