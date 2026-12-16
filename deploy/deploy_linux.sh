#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="build-cmake"
DIST_DIR="dist"

cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --parallel

mkdir -p "$DIST_DIR"
cp "$BUILD_DIR/cocktail-collection" "$DIST_DIR/"

if command -v linuxdeployqt >/dev/null 2>&1; then
    linuxdeployqt "$DIST_DIR/cocktail-collection" -appimage
    echo "Готово: AppImage в каталоге dist/"
else
    echo "linuxdeployqt не найден: бинарник лежит в dist/, зависимости Qt должны быть в системе."
fi

chmod +x run_linux.sh 2>/dev/null || true
echo "Запуск из dist: ./run_linux.sh"
