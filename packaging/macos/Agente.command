#!/bin/bash
# Abre un agente de cHive en la Terminal. Pide la IP del servidor y el ID del nodo
DIR="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$HOME/cHive"
cd "$HOME/cHive" || exit 1
read -r -p "IP del servidor [127.0.0.1]: " HOST
read -r -p "ID del agente [agente-01]: " ID
"$DIR/chive.app/Contents/MacOS/chive" --agent --host "${HOST:-127.0.0.1}" --id "${ID:-agente-01}"
