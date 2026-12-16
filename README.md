# Сквозной проект: Коллекция рецептов коктейлей

**Студент:** Филатов Вячеслав Викторович  
**Дисциплина:** Основы кроссплатформенного программирования  
**Тема проекта:** Коллекция рецептов коктейлей (Вариант 15)  
**Технология:** Qt 6 (C++), qmake + CMake

---

## 1. Описание проекта

Данный проект представляет собой полноценное десктопное приложение для ведения личной коллекции рецептов. В книге рецептов хранятся не только коктейли, но и обычные блюда: для каждой записи указываются название, тип, ингредиенты, крепость/объём (для коктейлей) и способ приготовления. Данные сохраняются в SQLite, коллекцию можно экспортировать в JSON/CSV/XML, резервировать и обменивать рецептами по UDP. Рецепты можно добавлять вручную или подтягивать из интернета через TheCocktailDB и TheMealDB. Дополнительно доступны погода и сетевой обмен.

Проект разрабатывается поэтапно (всего 6 этапов) и параллельно дополняется знаниями из лабораторных работ (всего 18 ЛР).

**Ключевые сущности:**
*   Рецепт (Название, Тип «Коктейль»/«Блюдо», Ингредиенты, Приготовление, Крепость в %, Объём в мл).

---

## 2. Общий план этапов сквозного проекта

- [x] **Этап 1. Каркас приложения** (Главное окно, меню, панель инструментов).
- [x] **Этап 2. Model-View и базовая работа с данными** (Список сущностей, добавление/удаление).
- [x] **Этап 3. Графика, анимации, кастомизация** (Кастомный виджет на QPainter, QTimer, адаптивные формы).
- [x] **Этап 4. Хранение данных** (SQLite, экспорт в JSON/CSV, резервные копии).
- [x] **Этап 5. Сеть, API, многопоточность** (многопоточность — ЛР9, UDP — ЛР12, HTTP/API — ЛР13).
- [x] **Этап 6. Финализация и защита** (CMake — ЛР16, кроссплатформенность — ЛР17).

---

## 3. Внедренные лабораторные работы

В рамках развития сквозного проекта были интегрированы следующие работы:

### ЛР2: Дерево объектов QObject
*   **Что внедрено:** Создание виджетов с явными родителями (иерархия памяти). Использование умного указателя `QPointer` для безопасной работы с удаляемым рабочим объектом фонового импорта.
*   **Код:** `QPointer<CocktailImportWorker> m_importWorker`; `AddCocktailDialog` создаётся с родителем `this`.

### ЛР3: QTimer, лямбда-слоты и динамические соединения
*   **Что внедрено:** `QTimer` используется для автосохранения; анимация цвета графика и «мигание» убраны — график отображается стабильно. Использованы лямбда-функции с контекстом `this` для обработки сигналов.
*   **Код (фрагмент из `mainwindow.cpp`):**
    ```cpp
    m_autosaveTimer = new QTimer(this);
    m_autosaveTimer->setInterval(60 * 1000);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::onAutosave);
    m_autosaveTimer->start();
    ```

### ЛР4: Размерные политики и адаптивные интерфейсы
*   **Что внедрено:** Создано адаптивное диалоговое окно `AddCocktailDialog`. Применены `QFormLayout`, `QSizePolicy` и пружины `addStretch()`.
*   **Код (фрагмент из `addcocktaildialog.cpp`):**
    ```cpp
    m_nameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    formLayout->addRow("Название:", m_nameEdit);
    
    QHBoxLayout *spinLayout = new QHBoxLayout();
    spinLayout->addWidget(m_strengthSpin);
    spinLayout->addStretch(); // Пружина для фиксации ширины
    formLayout->addRow("Крепость:", spinLayout);
    ```

### ЛР5: Model-View + кастомный делегат
*   **Что внедрено:** Создан делегат `CocktailDelegate` для редактирования названия коктейля по двойному клику. В методе `paint()` использован протокол `save()/restore()` для безопасной отрисовки маркера.
*   **Код (фрагмент из `cocktaildelegate.cpp`):**
    ```cpp
    void CocktailDelegate::paint(QPainter *painter, ...) const {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        painter->save(); // Сохраняем состояние пера
        QRect markerRect = opt.rect;
        markerRect.setWidth(6);
        painter->fillRect(markerRect, QColor("#3498db"));
        painter->restore(); // Восстанавливаем
        opt.rect.adjust(20, 0, 0, 0);
        QStyledItemDelegate::paint(painter, opt, index);
    }
    ```

### ЛР6: Пользовательское рисование, QPainter и события мыши
*   **Что внедрено:** Существующий график `StrengthChartWidget` превращён в интерактивный кастомный виджет. У него два режима: крепость коктейлей и калорийность блюд. При наведении столбец подсвечивается, показывается подсказка; по клику выбирается соответствующий рецепт в списке. Добавлены `mousePressEvent()`, `mouseMoveEvent()`, `leaveEvent()`, сигнал `barClicked(int)` и вызовы `update()`.
*   **Код (фрагмент из `strengthchartwidget.cpp`):**
    ```cpp
    void StrengthChartWidget::mousePressEvent(QMouseEvent *event)
    {
        const int index = barIndexAt(event->position().toPoint());
        if (index < 0)
            return;

        m_selected = index;
        update();
        emit barClicked(index);
    }
    ```
*   **Код (фрагмент отрисовки):**
    ```cpp
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(barColor);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(QRect(x, y, w, barHeight), 3, 3);
    ```

### ЛР7: Фильтр событий и глобальные горячие клавиши
*   **Что внедрено:** В диалог добавления коктейля добавлено поле «Объём» с фильтром `DigitFilter`: в него можно вводить только цифры, служебные клавиши и стандартные `Ctrl+C/X/V/A/Z` не ломаются. В главном окне добавлены горячие клавиши: `Ctrl+N` — добавить, `Ctrl+D` — удалить, `Ctrl+S` — сохранить, `Ctrl+O` — импорт CSV, `Ctrl+E` — экспорт JSON, `Ctrl+Q` — выход. `Ctrl+F` перехватывается фильтром на `qApp` и переводит фокус в поиск.
*   **Код (фрагмент из `digitfilter.cpp`):**
    ```cpp
    if (event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (isDigitsOnly(ke->text()))
            return false;
        emit inputBlocked(QStringLiteral("символ «%1»").arg(ke->text()));
        return true;
    }
    ```
*   **Код (фрагмент из `mainwindow.cpp`):**
    ```cpp
    m_addAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    m_addAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_addAction, &QAction::triggered, this, &MainWindow::onAddCocktail);
    ```

### ЛР8: Анимация свойств и кастомный спиннер
*   **Что внедрено:** Добавлен `SpinnerWidget` с собственным свойством `angle` (`Q_PROPERTY` + `QPropertyAnimation`, `loopCount(-1)`), который показывается в статус-баре во время импорта. Добавлен `NotificationWidget` — всплывающая плашка с цепочкой «выезд → пауза → исчезновение» (`QSequentialAnimationGroup`, `QPauseAnimation`, `QPropertyAnimation`). Уведомления появляются после добавления, удаления, импорта, экспорта и резервного копирования.
*   **Код (фрагмент из `spinnerwidget.h`):**
    ```cpp
    Q_PROPERTY(int angle READ angle WRITE setAngle)
    ```
*   **Код (фрагмент из `notificationwidget.cpp`):**
    ```cpp
    m_group->addAnimation(slide);   // geometry
    m_group->addAnimation(pause);   // QPauseAnimation
    m_group->addAnimation(fade);    // opacity
    m_group->start();
    ```

### ЛР9: Парсинг большого файла в отдельном потоке
*   **Что внедрено:** Импорт CSV выполняется в фоновом потоке. Рабочий объект `CocktailImportWorker` создаётся без родителя и переносится в `QThread` через `moveToThread()`. Запуск — сигналом `startCsvImport(path)`, прогресс и результат приходят через `Qt::QueuedConnection`. Поддерживаются прогресс-бар, отмена (`QMutex`-флаг) и корректное завершение потока при выходе.
*   **Код (фрагмент из `mainwindow.cpp`):**
    ```cpp
    m_importWorker->moveToThread(m_importThread);
    connect(this, &MainWindow::startCsvImport,
            m_importWorker, &CocktailImportWorker::parseCsv);
    connect(m_importWorker, &CocktailImportWorker::progressChanged,
            this, &MainWindow::onImportProgress, Qt::QueuedConnection);
    ```
*   **Код (фрагмент из `cocktailimportworker.cpp`):**
    ```cpp
    while (!file.atEnd()) {
        const QByteArray raw = file.readLine();
        readBytes += raw.size();
        const int percent = int(readBytes * 100 / total);
        if (percent != lastPercent) {
            lastPercent = percent;
            emit progressChanged(percent);
        }
        // ...
    }
    ```

### ЛР10: Файлы, JSON/CSV и резервные копии
*   **Что внедрено:** Добавлен слой `CocktailIO`: экспорт/импорт JSON, экспорт CSV, атомарная запись через `QSaveFile`, резервная копия SQLite через `VACUUM INTO`. Данные размещаются в `QStandardPaths::AppDataLocation`. В главном окне появилась вкладка «Файлы» на `QFileSystemModel`/`QTreeView` с метаданными и `QFileSystemWatcher`, которая показывает базу, экспорт и резервные копии.
*   **Код (фрагмент из `cocktailio.cpp`):**
    ```cpp
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { /* ошибка */ }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    file.write(bytes);
    if (!file.commit()) { /* ошибка записи */ }
    ```
*   **Код (резервная копия):**
    ```cpp
    QSqlQuery query(db);
    query.exec(QStringLiteral("VACUUM INTO '%1'").arg(sqlPath));
    ```

### ЛР11: SQLite и QSqlTableModel
*   **Что внедрено:** Данные коллекции перенесены в SQLite. `CocktailRepository` создаёт схему `cocktails`, выполняет CRUD, начальное наполнение и пакетную вставку в транзакции. Основной список по-прежнему использует `CocktailModel` (Model-View из ЛР5), но загружается из базы. Вкладка «База данных» показывает `QSqlTableModel` в `QTableView` со стратегией `OnManualSubmit`: правки можно сохранить или отменить, после чего список и график перечитываются.
*   **Код (фрагмент из `cocktailrepository.cpp`):**
    ```cpp
    CREATE TABLE IF NOT EXISTS cocktails (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        name TEXT NOT NULL,
        ingredients TEXT,
        strength INTEGER NOT NULL DEFAULT 0,
        volume INTEGER NOT NULL DEFAULT 0,
        created_at TEXT NOT NULL
    )
    ```
*   **Код (фрагмент из `mainwindow.cpp`):**
    ```cpp
    m_sqlModel = new QSqlTableModel(this, m_repository.connection());
    m_sqlModel->setTable(QStringLiteral("cocktails"));
    m_sqlModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_sqlModel->select();
    m_sqlView->setModel(m_sqlModel);
    ```

### ЛР12: Чат-клиент по UDP (QUdpSocket)
*   **Что внедрено:** Вкладка «Сеть» и класс `CocktailShare`: два UDP-сокета (чат и обнаружение), широковещательный поиск соседей, подтверждения доставки, таймаут 3 секунды, отправка текущего рецепта. Протокол — компактный JSON с полями `type`, `id`, `name`, `port`, `msgId`, `text`, `ack`; размер датаграммы ограничен 1400 байт.
*   **Код (фрагмент из `cocktailshare.cpp`):**
    ```cpp
    if (!m_chatSocket->bind(QHostAddress::AnyIPv4, chatPort,
                            QUdpSocket::DontShareAddress)) {
        // порт занят — возвращаем понятную ошибку
    }
    m_discoverySocket->bind(QHostAddress::AnyIPv4,
                            ShareProtocol::kDiscoveryPort,
                            QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    discover();
    ```
*   **Код (фрагмент отправки):**
    ```cpp
    const QByteArray datagram = ShareProtocol::encode(packet);
    m_chatSocket->writeDatagram(datagram, address, port);
    ```

### ЛР13: Погодное приложение (HTTP + JSON)
*   **Что внедрено:** Вкладка «Погода» и классы `WeatherClient`/`WeatherData`. Запрос к Open-Meteo состоит из двух шагов: поиск координат города и запрос текущей погоды. Ответы разбираются через `QJsonDocument`, проверяются `QJsonParseError` и обязательные поля. Кэш сохраняется в каталог данных; при отсутствии сети данные можно загрузить кнопкой «Из кэша». По температуре выводится подсказка о подходящем коктейле.
*   **Код (фрагмент из `weatherclient.cpp`):**
    ```cpp
    request.setRawHeader("User-Agent", "CocktailCollection/1.0");
    request.setTransferTimeout(15000);
    request.setAttribute(QNetworkRequest::User, tag);
    m_pending = m_manager->get(makeRequest(url, tag));
    ```
*   **Код (кэш):**
    ```cpp
    wrapper[QStringLiteral("savedAt")] = QDateTime::currentDateTime().toString(Qt::ISODate);
    wrapper[QStringLiteral("payload")] = payload;
    ```

### ЛР14: JSON/XML и кэширование
*   **Что внедрено:** Коллекция экспортируется в JSON, CSV и XML; XML реализован потоково через `QXmlStreamWriter`/`QXmlStreamReader`, с версией формата и пропуском повреждённых записей. JSON и XML используют `QSaveFile` для атомарной записи, а кэш погоды хранит метку времени и исходный ответ API.
*   **Код (фрагмент из `cocktailio.cpp`):**
    ```cpp
    writer.writeStartElement(QStringLiteral("cocktails"));
    writer.writeAttribute(QStringLiteral("formatVersion"), QStringLiteral("1"));
    writer.writeTextElement(QStringLiteral("name"), cocktail.name);
    writer.writeTextElement(QStringLiteral("strength"),
                            QString::number(cocktail.strength));
    ```
*   **Код (чтение):**
    ```cpp
    QXmlStreamReader reader(&file);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.tokenType() == QXmlStreamReader::StartElement
            && reader.name() == QLatin1String("cocktail")) {
            // разбор полей name/ingredients/strength/volume
        }
    }
    ```

### ЛР15: Отладка и валидация
*   **Что внедрено:** `Logger` устанавливает `qInstallMessageHandler()`: сообщения всех уровней пишутся в `app.log` и зеркалятся в консоль, с временем, уровнем, файлом и строкой; файл ротируется после 1 МиБ. В диалоге добавления работают `QRegularExpressionValidator` для названия и ингредиентов, `DigitFilter` для объёма; отклонённый ввод пишется как `qWarning`. В `MainWindow` действия журналируются через `qInfo`.
*   **Код (фрагмент из `logger.cpp`):**
    ```cpp
    qInstallMessageHandler(&Logger::messageHandler);
    // ...
    QTextStream out(g_file);
    out.setEncoding(QStringConverter::Utf8);
    out << line << '\n';
    out.flush();
    ```
*   **Код (валидатор из `addcocktaildialog.cpp`):**
    ```cpp
    m_nameEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[А-Яа-яЁёA-Za-z0-9][А-Яа-яЁёA-Za-z0-9 \\-']{1,59}$")),
        m_nameEdit));
    ```

### ЛР16: Сборка в CMake + deploy
*   **Что внедрено:** Добавлен `CMakeLists.txt` с `find_package(Qt6 ... COMPONENTS Core Gui Widgets Sql Network)`, `qt_standard_project_setup()`, `qt_add_executable()` и `target_link_libraries()`. qmake-файл сохранён как резервный. Подготовлены `deploy/deploy_windows.bat` (`windeployqt --release --compiler-runtime`) и `deploy/deploy_linux.sh` (`linuxdeployqt`, при наличии).
*   **Код (фрагмент из `CMakeLists.txt`):**
    ```cmake
    find_package(Qt6 6.3 REQUIRED COMPONENTS Core Gui Widgets Sql Network)
    qt_standard_project_setup()
    qt_add_executable(cocktail-collection src/main.cpp src/mainwindow.cpp ...)
    target_link_libraries(cocktail-collection PRIVATE
        Qt6::Widgets Qt6::Sql Qt6::Network)
    ```
*   **Код (deploy):**
    ```bat
    windeployqt --release --no-translations --compiler-runtime dist\cocktail-collection.exe
    ```

### ЛР17: Адаптация под две ОС
*   **Что внедрено:** `PlatformServices` определяет платформу макросами `Q_OS_WIN`/`Q_OS_MACOS`/`Q_OS_LINUX`, создаёт системный трей с меню «Показать», «Проверочное уведомление», «Выход», показывает уведомления через `QSystemTrayIcon::showMessage`, а при отсутствии трея пишет в журнал. Добавлены отчёты о путях (`QDir`, `QStandardPaths`), кодировках (`QString::toUtf8`/`fromUtf8`) и горячих клавишах (`QKeySequence::NativeText`).
*   **Код (фрагмент из `platformservices.cpp`):**
    ```cpp
    #if defined(Q_OS_WIN)
        return QStringLiteral("Windows");
    #elif defined(Q_OS_MACOS)
        return QStringLiteral("macOS");
    #elif defined(Q_OS_LINUX)
        return QStringLiteral("Linux");
    #endif
    ```
*   **Код (трей):**
    ```cpp
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        emit logLine(QStringLiteral("Трей недоступен..."));
        return;
    }
    m_tray = new QSystemTrayIcon(icon, this);
    m_tray->setContextMenu(m_trayMenu);
    m_tray->show();
    ```

---

## 4. Текущий функционал

1.  **Управление коллекцией:** Добавление, удаление, редактирование названия двойным кликом (с сохранением в SQLite) и полная очистка.
2.  **Адаптивный ввод:** Диалог добавления с полями названия, ингредиентов, крепости и объёма; объём защищён фильтром «только цифры».
3.  **Model-View:** Список на `QListView` + `CocktailModel` с кастомным делегатом `CocktailDelegate`.
4.  **Визуализация:** Интерактивная столбчатая диаграмма крепости; наведение, подсказка и выбор коктейля по клику.
5.  **Визуализация:** график крепости только для коктейлей и отдельный график калорийности для блюд; стабильные цвета без мерцания; спиннер и всплывающие уведомления сопровождают операции.
6.  **Поиск:** Фильтрация по названию и ингредиентам; `Ctrl+F` переводит фокус в строку поиска.
7.  **Хранение:** SQLite-база `cocktails.db`, автоматическое создание схемы и начальных записей.
8.  **Импорт/экспорт:** Фоновый импорт CSV, экспорт JSON, CSV и XML, импорт JSON/XML.
9.  **Резервные копии:** Создание согласованного снимка базы в каталоге `backups/`.
10. **SQL-вкладка:** Просмотр и редактирование через `QSqlTableModel`/`QTableView` с ручным сохранением.
11. **Файлы проекта:** Вкладка с деревом каталога данных, метаданными и наблюдением за изменениями.
12. **Погода:** Вкладка с запросом к Open-Meteo, кэшем и подсказкой о подходящем коктейле.
13. **Сетевой обмен:** Вкладка UDP-обнаружения и отправки рецептов/сообщений с подтверждением доставки.
14. **Журналирование:** `app.log` с уровнями, контекстом и ротацией.
15. **Платформа:** системный трей, уведомления, отчёт о путях/кодировках/горячих клавишах.
16. **Книга рецептов:** вкладка «Книга рецептов» с отдельными подвкладками «Коктейли» и «Блюда», приготовлением, калорийностью и источником.
17. **Рецепты из интернета:** поиск через TheCocktailDB (коктейли) и TheMealDB (блюда); русские запросы и результаты переводятся, источник сохраняется.
18. **Вкладки слева:** список вынесен в отдельную вкладку «Список», рядом — график крепости коктейлей и отдельный график калорийности блюд.
19. **Визуализация:** стабильные цвета без мерцания, спокойная подсветка выбранных строк и вкладок.
20. **Горячие клавиши:** `Ctrl+N`, `Ctrl+D`, `Ctrl+S`, `Ctrl+O`, `Ctrl+E`, `Ctrl+F`, `Ctrl+Q`.

### Книга рецептов и интернет-поиск

*   Вкладка **«Книга рецептов»** разделена на две подвкладки: **«Коктейли»** и **«Блюда»**. В каждой — список рецептов и подробности выбранного.
*   Кнопка **«Добавить»** открывает диалог рецепта. Выберите тип **«Коктейль»** или **«Блюдо»**, заполните ингредиенты и обязательно опишите приготовление.
*   Для блюда поля «Крепость» и «Объём» скрываются, вместо них показывается **«Калорийность»**; для коктейля остаются крепость и объём.
*   В подробностях рецепта показывается **источник**: «Добавлено вручную», «TheCocktailDB — https://www.thecocktaildb.com» или «TheMealDB — https://www.themealdb.com».
*   Поле **«Поиск рецепта»** и кнопка **«Найти в интернете»** работают для текущей подвкладки:
    *   во вкладке «Коктейли» — TheCocktailDB;
    *   во вкладке «Блюда» — TheMealDB;
    *   можно вводить русские названия: `мохито`, `маргарита`, `борщ`, `омлет`, `блины` и др.;
    *   для неизвестных русских названий запрос переводится через MyMemory, затем идёт в API;
    *   если запрос был на русском, найденные название, ингредиенты и приготовление переводятся обратно на русский через Google Translate;
    *   приложение показывает ингредиенты/приготовление и предлагает добавить рецепт в книгу.
*   Для интернета нужен доступ к `thecocktaildb.com`, `themealdb.com`, `api.mymemory.translated.net` и `translate.googleapis.com`; без сети книга продолжает работать с локальными записями.
*   Старые базы автоматически получают колонки `kind`, `instructions`, `source`, `calories`; существующие коктейли получают тип «Коктейль» и источник «Добавлено вручную».

### Графики и выделение

*   Левая часть окна разделена на три вкладки:
    *   **«Список»** — весь список рецептов;
    *   **«Коктейли»** — столбчатый график крепости только коктейлей;
    *   **«Блюда»** — отдельный график калорийности только блюд.
*   Блюда больше не участвуют в графике крепости; коктейли не участвуют в графике калорийности.
*   Таймер «мигания» и кнопки смены цвета убраны; цвета графиков стабильные.
*   Используется спокойная палитра и мягкая подсветка выбранных строк/вкладок.

---

## 5. Инструкция по сборке и запуску

### qmake (Qt Creator)

1.  Откройте файл `cocktail-collection.pro` в Qt Creator.
2.  Выберите Kit (компилятор) и нажмите «Настроить проект».
3.  Нажмите **Собрать** (Ctrl+B), затем **Запустить** (Ctrl+R).

В `.pro` подключены модули `widgets`, `sql` и `network`. Драйвер `QSQLITE` входит в поставку Qt; при переносе `.exe` на другую машину скопируйте `sqldrivers/qsqlite.dll` или используйте `windeployqt`.

### CMake

Альтернативная сборка описана в `CMakeLists.txt`:

```bash
cmake -S . -B build-cmake -G Ninja \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64
cmake --build build-cmake --parallel
```

### Дистрибутив

```bat
deploy\deploy_windows.bat
```

```bash
chmod +x deploy/deploy_linux.sh
./deploy/deploy_linux.sh
```

Скрипты собирают Release, копируют исполняемый файл в `dist/` и запускают `windeployqt`/`linuxdeployqt`.

### Запуск из `dist`

Windows:

```bat
run_windows.bat
```

Ubuntu/Linux:

```bash
chmod +x run_linux.sh
./run_linux.sh
```

`run_windows.bat` переключает консоль в UTF-8 и запускает `dist\cocktail-collection.exe`. `run_linux.sh` выставляет UTF-8-локаль, добавляет `dist` в `LD_LIBRARY_PATH` и запускает `dist/cocktail-collection`.

### Кодировка

*   `logs/app.log` пишется в UTF-8.
*   Консоль Windows переводится в UTF-8 (`SetConsoleOutputCP(CP_UTF8)`), `Logger` выводит сообщения в UTF-8.
*   `run_windows.bat` дополнительно выполняет `chcp 65001`; `run_linux.sh` задаёт `LANG`/`LC_ALL` UTF-8.
*   Русские строки интерфейса и сообщений хранятся в исходниках в UTF-8; для MinGW в `.pro` заданы `-finput-charset=UTF-8 -fexec-charset=UTF-8`.

### Где хранятся данные

*   Windows: `%APPDATA%/TimeCryyz/CocktailCollection/cocktails.db`
*   Linux: `~/.local/share/TimeCryyz/CocktailCollection/cocktails.db`
*   macOS: `~/Library/Application Support/TimeCryyz/CocktailCollection/cocktails.db`

Рядом создаются:

*   `logs/app.log` — журнал приложения;
*   `cache/` — кэш ответов погоды;
*   `backups/` — резервные копии SQLite;
*   файлы экспорта JSON/CSV/XML.

Для тестового запуска каталог можно переопределить переменной окружения:

```bash
set COCKTAIL_DATA_DIR=C:\temp\cocktail-data
cocktail-collection.exe
```

Она учитывается базой, кэшем погоды, журналом и файловыми операциями.

### Формат CSV для импорта

Импорт выполняется в фоне, разделитель — `;`:

```csv
name;ingredients;strength;volume;kind;instructions;source;calories
Мохито;Ром, мята, лайм, содовая;15;250;Коктейль;Растереть мяту с лаймом и смешать с ромом и содовой;Добавлено вручную;0
Омлет;Яйца, молоко, соль;0;0;Блюдо;Взбить яйца с молоком и жарить 3–5 минут;Добавлено вручную;300
```

Правила: первая строка-заголовок пропускается; поля можно заключать в двойные кавычки; крепость — 0–100, объём — 0–5000 мл; `kind` — `Коктейль` или `Блюдо`; `source` — необязательный источник; `calories` — калорийность блюда; старые CSV из 4–8 столбцов тоже импортируются; некорректные строки пропускаются и подсчитываются. Пример: `examples/sample_cocktails.csv`.

### Различия платформ

| Возможность | Windows | Linux | macOS |
|-------------|---------|-------|-------|
| Системный трей | `QSystemTrayIcon` | трей при наличии панели; иначе журнал | `QSystemTrayIcon` в строке меню |
| Уведомления | трей | DBus при сборке, иначе консоль | трей/центр уведомлений |
| Горячие клавиши | Ctrl | Ctrl | Cmd (через `NativeText`) |
| Разделитель пути | `\` | `/` | `/` |
| Каталог данных | `%APPDATA%` | `~/.local/share` | `~/Library/Application Support` |
| Кодировка консоли | `SetConsoleOutputCP(CP_UTF8)` | UTF-8 | UTF-8 |

---

## 6. Структура проекта

```
cocktail-collection/
├── .gitignore
├── CMakeLists.txt              # сборка CMake (ЛР16)
├── cocktail-collection.pro     # сборка qmake для Qt Creator
├── README.md                   # отчёт и структура проекта
├── examples/
│   └── sample_cocktails.csv    # пример импорта
├── deploy/
│   ├── deploy_windows.bat      # windeployqt
│   ├── deploy_linux.sh         # linuxdeployqt
│   └── README.md
├── run_windows.bat             # запуск dist\cocktail-collection.exe
├── run_linux.sh                # запуск dist/cocktail-collection
├── models/
│   ├── cocktailmodel.h/.cpp    # QAbstractListModel (ЛР5)
│   ├── cocktailrepository.h/.cpp # SQLite-слой (ЛР11)
│   ├── cocktailio.h/.cpp       # JSON/CSV/XML, backup (ЛР10, ЛР14)
│   └── cocktailimportworker.h/.cpp # фоновый импорт CSV (ЛР9)
└── src/
    ├── main.cpp                # QApplication, журнал, метатипы
    ├── mainwindow.h/.cpp       # окно, вкладки, CRUD, сеть, погода, книга рецептов
    ├── addcocktaildialog.h/.cpp # диалог и валидаторы (ЛР4, ЛР15)
    ├── cocktaildelegate.h/.cpp # делегат списка (ЛР5)
    ├── strengthchartwidget.h/.cpp # интерактивный график (ЛР6)
    ├── digitfilter.h/.cpp      # фильтр «только цифры» (ЛР7)
    ├── hotkeyfilter.h/.cpp     # Ctrl+F на уровне qApp (ЛР7)
    ├── spinnerwidget.h/.cpp    # спиннер Q_PROPERTY (ЛР8)
    ├── notificationwidget.h/.cpp # всплывающие уведомления (ЛР8)
    ├── cocktailshare.h/.cpp    # UDP-обмен (ЛР12)
    ├── shareprotocol.h/.cpp    # протокол датаграмм (ЛР12)
    ├── weatherclient.h/.cpp    # HTTP-запросы и кэш (ЛР13)
    ├── weatherdata.h/.cpp      # разбор JSON погоды (ЛР13)
    ├── logger.h/.cpp           # файловый журнал (ЛР15)
    └── platformservices.h/.cpp # трей, пути, кодировки (ЛР17)
```

**Назначение слоёв:**

*   `models/` — данные и хранение: модель списка, SQLite, файловые форматы, парсер CSV. Слой не зависит от конкретных виджетов.
*   `src/` — представление и сервисы: главное окно, диалоги, кастомные виджеты, сеть, погода, журнал, платформа.
*   `deploy/` — сборочные сценарии; `examples/` — тестовые данные.

Поток данных: форма → `AddCocktailDialog` → `MainWindow` → `CocktailRepository` (SQLite) → `CocktailModel` → `QListView`/`StrengthChartWidget`. Вкладка «Книга рецептов» показывает коктейли и блюда из того же репозитория и умеет добавлять рецепты из TheCocktailDB/TheMealDB. Экспорт идёт из `CocktailRepository` через `CocktailIO`, импорт CSV — через `CocktailImportWorker` в отдельном потоке. Сеть и погода — независимые сервисы, которые не хранят данные коллекции.

---
*Дата последнего обновления: 16 декабря 2026 г.*
