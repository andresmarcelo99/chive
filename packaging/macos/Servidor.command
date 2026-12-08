#!/bin/bash
# Abre el servidor de cHive en la Terminal. chive.conf, chive.log y blacklist.txt quedan en ~/cHive
DIR="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$HOME/cHive"
cd "$HOME/cHive" || exit 1
"$DIR/chive.app/Contents/MacOS/chive" --server
