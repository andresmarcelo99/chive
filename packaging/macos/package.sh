#!/bin/bash
# Arma cHive-macos.zip y cHive-macos.dmg (Apple Silicon) con Qt incluido.
# Uso: packaging/macos/package.sh   (desde la raíz del repositorio)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$ROOT/build-release-mac"
DIST="$ROOT/dist"
STAGE="$DIST/cHive-macos"

# Reusar FTXUI si ya se descargó en build/
EXTRA=()
if [ -d "$ROOT/build/_deps/ftxui-src" ]; then
    EXTRA+=("-DFETCHCONTENT_SOURCE_DIR_FTXUI=$ROOT/build/_deps/ftxui-src")
fi

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_MACOSX_BUNDLE=ON "${EXTRA[@]}"
cmake --build "$BUILD" -j 8

rm -rf "$STAGE" "$DIST/cHive-macos.zip" "$DIST/cHive-macos.dmg"
mkdir -p "$STAGE"
cp -R "$BUILD/chive.app" "$STAGE/"

# Copia Qt dentro del bundle y firma ad hoc (en Apple Silicon todo binario debe estar firmado)
macdeployqt "$STAGE/chive.app" || true
codesign --force --deep --sign - "$STAGE/chive.app"

cp "$ROOT/packaging/macos/Servidor.command" "$ROOT/packaging/macos/Agente.command" "$STAGE/"
chmod +x "$STAGE/Servidor.command" "$STAGE/Agente.command"
cp "$ROOT/packaging/LEEME.txt" "$STAGE/"

# Comprobar que no carga nada de Homebrew
if DYLD_PRINT_LIBRARIES=1 "$STAGE/chive.app/Contents/MacOS/chive" --version 2>&1 | grep -q homebrew; then
    echo "ERROR: el bundle todavía usa librerías de Homebrew" >&2
    exit 1
fi

(cd "$DIST" && ditto -c -k --keepParent cHive-macos cHive-macos.zip)
hdiutil create -volname "cHive" -srcfolder "$STAGE" -ov -format UDZO "$DIST/cHive-macos.dmg"
echo "Listo: $DIST/cHive-macos.zip y $DIST/cHive-macos.dmg"
