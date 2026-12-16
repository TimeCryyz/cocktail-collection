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
3. Убедиться, что окно открывается, создаётся база и работают вкладки
   «Книга рецептов», «Погода» и «Сеть».

## Запуск готового приложения

Windows:

```bat
run_windows.bat
```

Ubuntu/Linux:

```bash
chmod +x run_linux.sh
./run_linux.sh
```

`run_windows.bat` включает UTF-8 и запускает `dist\cocktail-collection.exe`.
`run_linux.sh` задаёт UTF-8-локаль и запускает `dist/cocktail-collection`
с `LD_LIBRARY_PATH=dist`.
