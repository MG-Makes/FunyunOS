#!/bin/sh
# Makes a FunyunOS release. Run it from the FunyunOS folder.
#
#   sh tools/release.sh make
#       Takes the Miyoo build GitHub made from the commit you're on, packs and
#       signs it (it asks for your key's password), tries installing it on a
#       pretend card, and puts everything in build/release/<version>/.
#       Nothing is published.
#   sh tools/release.sh publish
#       Shows what would be published and asks. Then puts it on GitHub, where
#       every FunyunOS with Wi-Fi will offer it.
#   sh tools/release.sh publish-test
#       The same, to the test repo. Only a FunyunOS with a testing.txt
#       in its folder looks there.
#
# Before "make": put the new number in VERSION, write release/<version>.md, and
# commit and push. Before "publish": merge into main and push.
repo="${FUNYUN_REPO:-MG-Makes/FunyunOS}"
test_repo="${FUNYUN_TEST_REPO:-MG-Makes/FunyunOS-update-test}"
key="${FUNYUN_KEY:-$HOME/FunyunOS-signing-key.pem}"
public=device/App/FunyunOS/update_key.pem
export COPYFILE_DISABLE=1 # no ._ files in the zip

stop() { echo "Stopped: $1"; exit 1; }

[ -f VERSION ] && [ -f "$public" ] || stop "run this from the FunyunOS folder"
version=$(cat VERSION)
echo "$version" | grep -qE '^[0-9]{1,4}\.[0-9]{1,4}\.[0-9]{1,4}$' || stop "VERSION doesn't hold a version"
out="build/release/$version"
name="FunyunOS-$version.zip"
notes="release/$version.md"

# The zip as a Miyoo would check it: size, sum, signature, paths, every file.
try_it() {
    card=$(mktemp -d) || return 1
    app="$card/App/FunyunOS"
    mkdir -p "$app/.update" "$card/bin"
    cp device/App/FunyunOS/*.sh "$public" "$app/"
    cp "$out/$name" "$app/.update/FunyunOS.zip"
    cp "$out/$name.sig" "$app/.update/FunyunOS.zip.sig"
    command -v 7z > /dev/null || { cp test/7z_stand_in.sh "$card/bin/7z"; chmod +x "$card/bin/7z"; }
    PATH="$card/bin:$PATH" FUNYUN_SD="$card" FUNYUN_TMP="$card" sh "$app/update.sh" prepare "$version" \
        "$(wc -c < "$out/$name" | tr -d ' ')" "$(openssl dgst -sha256 -r "$out/$name" | cut -c 1-64)"
    tried=$?
    rm -rf "${card:?}"
    return $tried
}

make_it() {
    [ -f "$notes" ] || stop "write what's new in $notes first"
    [ -z "$(git status --porcelain --untracked-files=no)" ] || stop "there are changes that aren't committed"
    [ -s "$key" ] || stop "your signing key isn't at $key"
    [ ! -e "$out" ] || stop "$out is already there. Delete that folder to make it again."
    commit=$(git rev-parse HEAD)
    build="${FUNYUN_BUILD:-}" # for trying this script: a finished App folder
    if [ -z "$build" ]; then
        for what in "Device build" Tests; do
            [ "$(gh run list -R "$repo" --workflow "$what" --commit "$commit" --event push --limit 1 --json conclusion --jq '.[0].conclusion')" = success ] ||
                stop "GitHub has no finished, passing \"$what\" for this commit. Push it, or wait a minute."
        done
        run=$(gh run list -R "$repo" --workflow "Device build" --commit "$commit" --event push --limit 1 --json databaseId --jq '.[0].databaseId')
    fi
    part="$out.part"
    rm -rf "${part:?}"
    mkdir -p "$part/zip"
    if [ -z "$build" ]; then
        echo "Downloading GitHub's build of $(git rev-parse --short HEAD)..."
        gh run download "$run" -R "$repo" -n FunyunOS-miyoo -D "$part/build" || stop "the download didn't work"
        build="$part/build/App"
    fi
    cp -R "$build/FunyunOS" "$part/zip/FunyunOS" || stop "the build isn't where it should be"
    app="$part/zip/FunyunOS"
    [ "$(head -n 1 "$app/files.txt")" = "FunyunOS $version" ] || stop "the build says it's $(head -n 1 "$app/files.txt")"
    cmp -s "$app/update_key.pem" "$public" || stop "the build has another key"
    chmod +x "$app/funyunos" "$app"/*.sh
    sed "s/@VERSION@/$version/" release/INSTALL.txt > "$part/zip/INSTALL.txt"
    (cd "$part/zip" && zip -q -X -r "../$name" FunyunOS INSTALL.txt -x '*/.*') || stop "zip didn't work"
    echo "Signing. Type or paste your key's password (nothing shows):"
    openssl dgst -sha256 -sign "$key" -out "$part/$name.sig" "$part/$name" || stop "it wasn't signed. Was that the right password?"
    openssl dgst -sha256 -verify "$public" -signature "$part/$name.sig" "$part/$name" > /dev/null ||
        stop "the signature doesn't fit the public key in the app"
    cp "$notes" "$part/notes.md"
    echo "$commit" > "$part/commit.txt"
    rm -rf "${part:?}/zip" "${part:?}/build"
    mv "$part" "$out"
    echo "Trying it on a pretend card..."
    if ! try_it; then
        mv "$out" "$part"
        stop "the updater refused it"
    fi
    echo
    show
    echo
    echo "Nothing is published yet. Next: sh tools/release.sh publish-test, or publish."
}

show() {
    echo "FunyunOS $version, from commit $(cut -c 1-7 "$out/commit.txt")"
    for f in "$name" "$name.sig"; do echo "  $f  $(wc -c < "$out/$f" | tr -d ' ') bytes"; done
    echo "  sha256 $(openssl dgst -sha256 -r "$out/$name" | cut -c 1-64)"
    echo
    cat "$out/notes.md"
}

publish() {
    to=$1
    [ -f "$out/$name.sig" ] || stop "make it first: sh tools/release.sh make"
    commit=$(cat "$out/commit.txt")
    try_it || stop "the updater refuses what's in $out"
    if [ "$to" = "$repo" ]; then
        git fetch -q origin main || stop "can't reach GitHub"
        git merge-base --is-ancestor "$commit" origin/main || stop "this commit isn't in main on GitHub yet. Merge and push first."
    fi
    ! gh release view "v$version" -R "$to" > /dev/null 2>&1 || stop "$to already has v$version"
    show
    echo
    if [ "$to" = "$repo" ]; then echo "This goes PUBLIC on $to. Every FunyunOS with Wi-Fi will offer it."
    else echo "This goes to the test repo, $to."; fi
    printf 'Type the version to publish it, or just press Return to stop: '
    read -r answer
    [ "$answer" = "$version" ] || stop "nothing was published"
    [ "$to" = "$repo" ] && set -- --target "$commit" || set --
    gh release create "v$version" "$out/$name" "$out/$name.sig" -R "$to" --title "FunyunOS $version" \
        --notes-file "$out/notes.md" "$@" || stop "GitHub didn't take it. Look at the releases page for a leftover draft."
    # GitHub worked out the sum by itself: is it ours?
    theirs=$(gh api "repos/$to/releases/tags/v$version" --jq ".assets[] | select(.name == \"$name\") | .digest")
    [ "$theirs" = "sha256:$(openssl dgst -sha256 -r "$out/$name" | cut -c 1-64)" ] || stop "it's published, but GitHub's copy has another SHA-256"
    echo "Published."
}

case "$1" in
make) make_it ;;
publish) publish "$repo" ;;
publish-test) publish "$test_repo" ;;
*) sed -n '2,/^repo=/p' "$0" | grep '^#' | sed 's/^# \{0,1\}//'; exit 2 ;;
esac
