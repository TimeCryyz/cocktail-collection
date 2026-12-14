# Сборка и deploy

## Windows

```bat
deploy\deploy_windows.bat
```

Скрипт собирает проект через CMake, копирует `cocktail-collection.exe` в `dist/`
и запускает `windeployqt --release --compiler-runtime`.

## Linux

```bash
chmod +x deploy/deploy_linux.sh
./deploy/deploy_linux.sh
```

Если установлен `linuxdeployqt`, скрипт дополнительно соберёт AppImage.
Иначе бинарник останется в `dist/`; зависимости Qt нужно подготовить вручную.

## Проверка дистрибутива

1. Скопировать каталог `dist/` на машину без установленного Qt.
2. Запустить `cocktail-collection.exe` (Windows) или `cocktail-collection` (Linux).
3. Убедиться, что окно открывается, создаётся база и работает вкладка «Погода»
   (при наличии сети) или кэш погоды.
