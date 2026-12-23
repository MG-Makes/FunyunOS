#!/bin/sh
# Tests installing updates against a pretend card, with a throwaway key: what's
# refused, what's kept, power loss after every step, and going back.
#
# UPDATE_TEST_DIR puts the pretend cards somewhere else, such as a FAT disk.
# With 7z on this computer it uses the real one; otherwise unzip stands in.
root=$(mktemp -d) || exit 1
work=$(mktemp -d "$(cd "${UPDATE_TEST_DIR:-$root}" && pwd)/cards.XXXXXX") || exit 1
trap 'rm -rf "${root:?}" "${work:?}"' EXIT
export COPYFILE_DISABLE=1 # no ._ files on FAT, on a Mac
repo=$(pwd)
bin="$root/bin"
key="$root/key.pem"
mkdir -p "$bin"

fail() { echo "update test FAILED: $1"; touch "$root/failed"; exit 1; }

# ---- stand-ins: no waiting for the disk, and an audio server that's running
printf '#!/bin/sh\nexit 0\n' > "$bin/sync"
printf '#!/bin/sh\nexit 0\n' > "$bin/pgrep"
printf '#!/bin/sh\n[ -z "$FAKE_FREE" ] || { echo h; echo "d 1 1 $FAKE_FREE 1%% /"; exit; }\nexec /bin/df "$@"\n' > "$bin/df"
if ! command -v 7z > /dev/null; then
    cat > "$bin/7z" <<'END'
#!/bin/sh
case $1 in
l)
    printf 'Path = archive\nType = zip\n\n----------\n'
    unzip -l "$3" | awk 'NR > 3 && NF >= 4 { size = $1; sub(/^ *[0-9]+ +[^ ]+ +[^ ]+ +/, ""); print "Path = " $0 "\nSize = " size "\n" }'
    ;;
x) unzip -q -o "$4" -d "${3#-o}" ;;
esac
END
fi
chmod +x "$bin"/*
export PATH="$bin:$PATH"

# ---- the versions
openssl ecparam -name prime256v1 -genkey -noout -out "$key" 2> /dev/null
openssl ec -in "$key" -pubout -out "$root/public.pem" 2> /dev/null

# make_version <folder> <version>
make_version() {
    mkdir -p "$1/desk" "$1/music"
    cp "$repo"/device/App/FunyunOS/*.sh "$repo/device/App/FunyunOS/config.json" "$1/"
    cp "$root/public.pem" "$1/update_key.pem"
    printf '#!/bin/sh\necho "%s $*" >> ran.txt\nif [ -f crash ] && [ "%s" != 0.9.0 ]; then exit 139; fi\nexit 2\n' "$2" "$2" > "$1/funyunos"
    chmod +x "$1/funyunos"
    echo same > "$1/desk/same.png"
    echo "room of $2" > "$1/desk/room.png"
    echo song > "$1/music/song.ogg"
}
v1="$root/v1"
make_version "$v1" 0.9.0
echo gone > "$v1/desk/gone.png"
echo gone > "$v1/desk/mine.png"
sh tools/make_files_list.sh "$v1" 0.9.0 || fail "making a list"
v2="$root/zip/FunyunOS"
make_version "$v2" 0.10.0
echo extra > "$v2/desk/extra.png"
mkdir "$v2/new_folder"; echo x > "$v2/new_folder/x.png"
for f in run.sh update.sh setup.sh startup.sh tweak_off.sh launch.sh; do echo "# 0.10.0" >> "$v2/$f"; done
sh tools/make_files_list.sh "$v2" 0.10.0 || fail "making a list"
echo "How to install" > "$root/zip/INSTALL.txt"

# make_zip <name> [folder]: zips and signs
make_zip() {
    (cd "${2:-$root/zip}" && zip -qr "$root/$1" .)
    sign "$1"
}
sign() { openssl dgst -sha256 -sign "$key" -out "$root/$1.sig" "$root/$1"; }
make_zip good.zip

# ---- a card
personal="name.txt boot.txt colours.txt computer.txt console_order.txt music.txt volume.txt last_time.txt state.txt update.txt music/my_own_song.ogg"
# new_card <name> <on or off>: sets sd, app and FUNYUN_*
use_card() {
    sd="$work/$1/sd"
    app="$sd/App/FunyunOS"
    up="$app/.update"
    startup="$sd/.tmp_update/startup/funyunos.sh"
    tweak="$sd/.tmp_update/script/diagnostics/funyunos_off.sh"
    export FUNYUN_SD="$sd" FUNYUN_TMP="$work/$1/tmp"
}
new_card() {
    use_card "$1"
    mkdir -p "$sd/App" "$FUNYUN_TMP" "$sd/.tmp_update/bin/adv"
    cp -R "$v1" "$app"
    for f in $personal; do echo "mine: $f" > "$app/$f"; done
    echo changed > "$app/desk/mine.png" # the owner drew their own
    echo "$2" > "$app/boot.txt"
    if [ "$2" = on ]; then
        mkdir -p "$(dirname "$startup")" "$(dirname "$tweak")"
        cp "$app/startup.sh" "$startup"
        cp "$app/tweak_off.sh" "$tweak"
    fi
}
copy_card() {
    rm -rf "${work:?}/${2:?}"
    cp -R "$work/$1" "$work/$2"
    use_card "$2"
}
# download <zip>: as FunyunOS leaves it
download() {
    mkdir -p "$up"
    cp "$root/$1" "$up/FunyunOS.zip"
    cp "$root/$1.sig" "$up/FunyunOS.zip.sig"
}
size_of() { wc -c < "$1" | tr -d ' '; }
sum_of() { openssl dgst -sha256 -r "$1" | cut -c 1-64; }
prepare() { # <zip> [version] [size] [sum]
    sh "$app/update.sh" prepare "${2:-0.10.0}" "${3:-$(size_of "$root/$1")}" "${4:-$(sum_of "$root/$1")}"
}
open_app() { (cd / && sh "$app/run.sh"); }
state() { cat "$up/state" 2> /dev/null; }
last_ran() { tail -n 1 "$app/ran.txt" 2> /dev/null; }

# is_version <version> <what>: complete, with nothing personal touched
is_version() {
    [ "$(head -n 1 "$app/files.txt")" = "FunyunOS $1" ] || fail "$2: expected $1, got $(head -n 1 "$app/files.txt")"
    (cd "$app" && openssl dgst -sha256 -r $(sed 1d files.txt | cut -d '*' -f 2 | grep -vxF desk/mine.png)) > "$app/../have" 2> /dev/null
    sed 1d "$app/files.txt" | grep -v 'desk/mine.png$' > "$app/../want"
    cmp -s "$app/../want" "$app/../have" || fail "$2: wrong files in $1: $(diff "$app/../want" "$app/../have")"
    if [ "$1" = 0.9.0 ]; then
        [ -f "$app/desk/gone.png" ] && [ ! -e "$app/desk/extra.png" ] && [ ! -e "$app/new_folder/x.png" ] || fail "$2: 0.9.0 has the wrong files"
        [ ! -f "$startup" ] || cmp -s "$startup" "$v1/startup.sh" || fail "$2: startup file isn't 0.9.0's"
    else
        [ ! -e "$app/desk/gone.png" ] || fail "$2: an old file was left"
        [ ! -f "$startup" ] || cmp -s "$startup" "$v2/startup.sh" || fail "$2: startup file isn't 0.10.0's"
        [ ! -f "$tweak" ] || cmp -s "$tweak" "$v2/tweak_off.sh" || fail "$2: Tweaks file isn't 0.10.0's"
    fi
    [ "$(cat "$app/desk/mine.png")" = changed ] || fail "$2: a file changed by hand was lost"
    for f in $personal; do
        [ "$f" = boot.txt ] || [ "$(cat "$app/$f")" = "mine: $f" ] || fail "$2: $f was changed"
    done
}

# ---- what's refused, with nothing installed
refuse() { # <exit code> <what> <zip> [version] [size] [sum]
    want=$1 what=$2
    shift 2
    copy_card base refuse
    download "$1"
    prepare "$@" 2> /dev/null
    got=$?
    [ $got = "$want" ] || fail "$what: expected $want, got $got"
    open_app
    is_version 0.9.0 "$what"
    [ -z "$(state)" ] && [ ! -e "$up/FunyunOS.zip" ] && [ ! -e "$up/new" ] || fail "$what: something was left behind"
}
refusals() {
    refuse 20 "wrong size" good.zip 0.10.0 5
    refuse 21 "wrong SHA-256" good.zip 0.10.0 "$(size_of "$root/good.zip")" 0000
    cp "$root/good.zip" "$root/unsigned.zip"; echo no > "$root/unsigned.zip.sig"
    refuse 22 "bad signature" unsigned.zip
    cp "$root/good.zip" "$root/changed.zip"; echo x >> "$root/changed.zip"; cp "$root/good.zip.sig" "$root/changed.zip.sig"
    refuse 22 "changed after signing" changed.zip
    refuse 24 "an old zip under a new number" good.zip 0.11.0
    refuse 25 "a version that isn't one" good.zip '1.0.0;ls'
    export FAKE_FREE=100
    refuse 23 "full card" good.zip
    unset FAKE_FREE
    echo "not a zip" > "$root/junk.zip"; sign junk.zip
    refuse 24 "not a zip" junk.zip
    python3 - "$root" <<'END'
import sys, zipfile
root = sys.argv[1]
for name, bad in (("up", "FunyunOS/../../evil.sh"), ("abs", "/tmp/evil.sh"), ("beside", "Other/evil.sh"), ("odd", "FunyunOS/$(reboot).sh"), ("hidden", "FunyunOS/.update/state")):
    with zipfile.ZipFile(root + "/good.zip") as good, zipfile.ZipFile(f"{root}/{name}.zip", "w") as z:
        for i in good.infolist():
            z.writestr(i, good.read(i))
        z.writestr(bad, "evil")
END
    for z in up abs beside odd hidden; do sign $z.zip; refuse 24 "a path that leaves the folder ($z)" $z.zip; done
    # a signed release whose own list is wrong
    for how in personal missing damaged syntax; do
        mkdir -p "$root/bad_$how"
        cp -R "$root/zip/." "$root/bad_$how/"
        f="$root/bad_$how/FunyunOS"
        case $how in
        personal) echo x > "$f/name.txt"; sh tools/make_files_list.sh "$f" 0.10.0 ;;
        missing) rm "$f/update.sh"; sh tools/make_files_list.sh "$f" 0.10.0 ;;
        damaged) echo x >> "$f/desk/room.png" ;;
        syntax) echo 'if' >> "$f/run.sh"; sh tools/make_files_list.sh "$f" 0.10.0 ;;
        esac
        make_zip bad_$how.zip "$root/bad_$how"
        refuse 24 "a release with a $how file" bad_$how.zip 2> /dev/null
    done
}

# ---- installing
installs() { # <on or off>
    copy_card "ready_$1" "install_$1"
    is_version 0.9.0 "prepared"
    open_app
    is_version 0.10.0 "installed ($1)"
    [ "$(state)" = "done 0.10.0" ] || fail "installed: state is $(state)"
    [ "$(last_ran)" = "0.10.0 " ] && [ "$(wc -l < "$app/ran.txt" | tr -d ' ')" = 1 ] || fail "installed: $(cat "$app/ran.txt")"
    [ "$(cat "$app/boot.txt")" = "$1" ] || fail "start on boot changed"
    if [ "$1" = off ]; then [ ! -e "$startup" ] && [ ! -e "$tweak" ] || fail "start on boot was turned on"; fi
    open_app
    is_version 0.10.0 "opened again"

    # it crashes: straight back to the old one, and it opens
    copy_card "ready_$1" "crash_$1"
    touch "$app/crash"
    open_app
    is_version 0.9.0 "crashed ($1)"
    [ "$(state)" = "failed 0.10.0" ] && [ "$(last_ran)" = "0.9.0 " ] || fail "crashed: $(state), $(last_ran)"
    # and it can be tried again
    rm "$app/crash"
    download good.zip
    prepare good.zip || fail "second try: refused"
    open_app
    is_version 0.10.0 "second try"

    # it hangs: turned off twice before it says it works
    copy_card "ready_$1" "hang_$1"
    sh "$app/update.sh" start
    [ "$(state)" = "swapped 0.10.0" ] || fail "hang: $(state)"
    for n in 1 2; do
        sh "$app/update.sh" start
        [ "$(state)" = "trying 0.10.0 $n" ] || fail "hang $n: $(state)"
    done
    open_app
    is_version 0.9.0 "hung ($1)"

    # damaged on the card after it was prepared
    copy_card "ready_$1" "damaged_$1"
    echo x >> "$up/new/desk/room.png"
    open_app
    is_version 0.9.0 "damaged before installing"
    # a newer version was copied over by hand in the meantime
    copy_card "ready_$1" "byhand_$1"
    sed '1s/.*/FunyunOS 0.11.0/' "$app/files.txt" > "$app/f" && mv "$app/f" "$app/files.txt"
    open_app
    [ "$(head -n 1 "$app/files.txt")" = "FunyunOS 0.11.0" ] || fail "an older update replaced a newer version"
    # the last write before the power went never reached the card
    copy_card "ready_$1" "lost_$1"
    cut_short 16
    case $(state) in swapping*) ;; *) fail "lost write: $(state)" ;; esac
    : > "$app/desk/room.png"
    rm -f "${up:?}/new/desk/room.png"
    open_app
    is_version 0.9.0 "a lost write"
}

# ---- power loss after every step, once and twice in a row
cut_short() { { FUNYUN_STOP_AT=$1 sh "$app/update.sh" start; } 2> /dev/null; }
power() { # <card to start from> <version it should end with> <first step> <every>
    n=$3
    while :; do
        copy_card "$1" "power_$1_$3"
        cut_short $n
        [ $? = 137 ] || break
        copy_card "power_$1_$3" "again_$1_$3"
        for m in 1 2; do cut_short $m; done
        # two tries used up can also end in the old version, which is right too
        open_app
        case $(state) in
        failed*) is_version 0.9.0 "$1, power lost at $n and twice more" ;;
        *) is_version "$(sed -n '1s/^FunyunOS //p' "$app/files.txt")" "$1, power lost at $n and twice more" ;;
        esac
        use_card "power_$1_$3"
        open_app
        is_version "$2" "$1, power lost at step $n"
        n=$((n + $4))
    done
    [ $n -gt 10 ] || fail "$1: only $n steps were tried"
}

# ---- run it: the parts side by side
new_card base off
for b in on off; do
    new_card ready_$b $b
    download good.zip
    prepare good.zip || fail "a good update was refused ($?)"
    [ "$(state)" = "ready 0.10.0" ] || fail "prepared: $(state)"
done
copy_card ready_on undo_on
sh "$app/update.sh" start; sh "$app/update.sh" start; sh "$app/update.sh" start
[ "$(state)" = "trying 0.10.0 2" ] || fail "undo: $(state)"
use_card base

(refusals) &
(installs on) &
(installs off) &
for lane in 1 2 3; do (power ready_on 0.10.0 $lane 3) & done
(power undo_on 0.9.0 1 1) &
wait
[ ! -e "$root/failed" ] || exit 1
echo "update test passed"
