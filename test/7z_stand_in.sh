#!/bin/sh
# Does what update.sh needs from 7z, with unzip, for a Mac without 7z.
case $1 in
l)
    printf 'Path = archive\nType = zip\n\n----------\n'
    unzip -l "$3" | awk 'NR > 3 && NF >= 4 { size = $1; sub(/^ *[0-9]+ +[^ ]+ +[^ ]+ +/, ""); print "Path = " $0 "\nSize = " size "\n" }'
    ;;
x) unzip -q -o "$4" -d "${3#-o}" ;;
esac
