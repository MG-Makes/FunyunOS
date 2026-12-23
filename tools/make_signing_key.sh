#!/bin/sh
# Makes the key that signs FunyunOS releases. Run it once: sh tools/make_signing_key.sh
#
# The secret half goes in your home folder, locked with a password you choose.
# It must never go in this repo. The public half goes in the app, so a Miyoo
# can check that an update was signed with the secret half.
secret="${FUNYUN_KEY:-$HOME/FunyunOS-signing-key.pem}"
public="${FUNYUN_PUBLIC:-$(dirname "$0")/../device/App/FunyunOS/update_key.pem}"

for f in "$secret" "$public"; do
    if [ -s "$f" ]; then # an empty file is from a try that was stopped
        echo "There's already a key at $f, so I stopped. Nothing was changed."
        exit 1
    fi
done
umask 077
key=$(openssl ecparam -name prime256v1 -genkey -noout) || exit 1
echo "Choose a password for the key, and type it twice. Nothing shows while you type."
if ! printf '%s\n' "$key" | openssl ec -aes256 -out "$secret" 2> /dev/null || ! grep -q ENCRYPTED "$secret"; then
    rm -f "$secret"
    echo "That didn't work: the two passwords have to match, and be at least 4 letters. Run it again."
    exit 1
fi
printf '%s\n' "$key" | openssl ec -pubout -out "$public" 2> /dev/null || { rm -f "$secret" "$public"; echo "Couldn't write $public"; exit 1; }
chmod 644 "$public"
echo
echo "Done. Your secret key is $secret"
echo "Save that file and its password in your password manager now."
