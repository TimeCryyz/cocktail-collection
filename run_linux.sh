#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

APP="dist/cocktail-collection"
if [ ! -x "$APP" ] && [ -x "dist/cocktail-collection.AppImage" ]; then
    APP="dist/cocktail-collection.AppImage"
fi
if [ ! -x "$APP" ]; then
    echo "Не найден исполняемый файл dist/cocktail-collection." >&2
    echo "Сначала соберите проект: ./deploy/deploy_linux.sh" >&2
    exit 1
fi

export LANG="${LANG:-C.UTF-8}"
export LC_ALL="${LC_ALL:-C.UTF-8}"
export LD_LIBRARY_PATH="$PWD/dist${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

exec "$APP" "$@"
