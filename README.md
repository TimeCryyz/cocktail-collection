# Сквозной проект: Коллекция рецептов коктейлей

**Студент:** Филатов Вячеслав Викторович  
**Дисциплина:** Основы кроссплатформенного программирования  
**Тема проекта:** Коллекция рецептов коктейлей (Вариант 15)  
**Технология:** Qt 6 (C++), qmake

---

## 1. Описание проекта

Данный проект представляет собой полноценное десктопное приложение для ведения личной коллекции рецептов коктейлей. Программа позволяет создавать, просматривать, редактировать и удалять записи, указывая название, состав ингредиентов, крепость и объём. Данные сохраняются в SQLite, а коллекцию можно экспортировать в JSON/CSV и резервировать.

Проект разрабатывается поэтапно (всего 6 этапов) и параллельно дополняется знаниями из лабораторных работ (всего 18 ЛР).

**Ключевые сущности:**
*   Коктейль (Название, Ингредиенты, Крепость в %, Объём в мл).

---

## 2. Общий план этапов сквозного проекта

- [x] **Этап 1. Каркас приложения** (Главное окно, меню, панель инструментов).
- [x] **Этап 2. Model-View и базовая работа с данными** (Список сущностей, добавление/удаление).
- [x] **Этап 3. Графика, анимации, кастомизация** (Кастомный виджет на QPainter, QTimer, адаптивные формы).
- [x] **Этап 4. Хранение данных** (SQLite, экспорт в JSON/CSV, резервные копии).
- [ ] **Этап 5. Сеть, API, многопоточность** (многопоточность реализована в ЛР9; HTTP/API — в перспективе).
- [ ] **Этап 6. Финализация и защита** (Сборка CMake, кроссплатформенность, релиз).

---

## 3. Внедренные лабораторные работы

В рамках развития сквозного проекта были интегрированы следующие работы:

### ЛР2: Дерево объектов QObject
*   **Что внедрено:** Создание виджетов с явными родителями (иерархия памяти). Использование умного указателя `QPointer` для безопасной работы с удаляемым рабочим объектом фонового импорта.
*   **Код:** `QPointer<CocktailImportWorker> m_importWorker`; `AddCocktailDialog` создаётся с родителем `this`.

### ЛР3: QTimer, лямбда-слоты и динамические соединения
*   **Что внедрено:** Реализован таймер для анимации графика. Использованы лямбда-функции с контекстом `this` для обработки сигналов.
*   **Код (фрагмент из `mainwindow.cpp`):**
    ```cpp
    m_timer = new QTimer(this);
    m_timer->setInterval(2000);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::animateChart);
    m_timer->start();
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
*   **Что внедрено:** Существующий график `StrengthChartWidget` превращён в интерактивный кастомный виджет. При наведении столбец подсвечивается, показывается подсказка с названием, крепостью и объёмом; по клику выбирается соответствующий коктейль в списке. Добавлены `mousePressEvent()`, `mouseMoveEvent()`, `leaveEvent()`, сигнал `barClicked(int)` и вызовы `update()`.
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

---

## 4. Текущий функционал

1.  **Управление коллекцией:** Добавление, удаление, редактирование названия двойным кликом (с сохранением в SQLite) и полная очистка.
2.  **Адаптивный ввод:** Диалог добавления с полями названия, ингредиентов, крепости и объёма; объём защищён фильтром «только цифры».
3.  **Model-View:** Список на `QListView` + `CocktailModel` с кастомным делегатом `CocktailDelegate`.
4.  **Визуализация:** Интерактивная столбчатая диаграмма крепости; наведение, подсказка и выбор коктейля по клику.
5.  **Анимация:** График меняет цвет по таймеру (можно остановить/запустить); спиннер и всплывающие уведомления сопровождают операции.
6.  **Поиск:** Фильтрация по названию и ингредиентам; `Ctrl+F` переводит фокус в строку поиска.
7.  **Хранение:** SQLite-база `cocktails.db`, автоматическое создание схемы и начальных записей.
8.  **Импорт/экспорт:** Фоновый импорт CSV, экспорт JSON и CSV, импорт JSON.
9.  **Резервные копии:** Создание согласованного снимка базы в каталоге `backups/`.
10. **SQL-вкладка:** Просмотр и редактирование через `QSqlTableModel`/`QTableView` с ручным сохранением.
11. **Файлы проекта:** Вкладка с деревом каталога данных, метаданными и наблюдением за изменениями.
12. **Горячие клавиши:** `Ctrl+N`, `Ctrl+D`, `Ctrl+S`, `Ctrl+O`, `Ctrl+E`, `Ctrl+F`, `Ctrl+Q`.

---

## 5. Инструкция по сборке и запуску

1.  Откройте файл `cocktail-collection.pro` в Qt Creator.
2.  Выберите Kit (компилятор) и нажмите «Настроить проект».
3.  Нажмите **Собрать** (Ctrl+B), затем **Запустить** (Ctrl+R).

Для сборки требуется модуль Qt SQL (в `.pro` добавлен `QT += sql`). Драйвер `QSQLITE` входит в поставку Qt; при переносе `.exe` на другую машину скопируйте `sqldrivers/qsqlite.dll` или используйте `windeployqt`.

### Где хранятся данные

*   Windows: `%APPDATA%/TimeCryyz/CocktailCollection/cocktails.db`
*   Linux: `~/.local/share/TimeCryyz/CocktailCollection/cocktails.db`
*   macOS: `~/Library/Application Support/TimeCryyz/CocktailCollection/cocktails.db`

Рядом создаются каталог `backups/` и файлы экспорта. Для тестового запуска каталог можно переопределить переменной окружения:

```bash
set COCKTAIL_DATA_DIR=C:\temp\cocktail-data
cocktail-collection.exe
```

### Формат CSV для импорта

Импорт выполняется в фоне, разделитель — `;`:

```csv
name;ingredients;strength;volume
Мохито;Ром, мята, лайм, содовая;15;250
Маргарита;Текила, ликёр, сок лайма;25;150
```

Правила: первая строка-заголовок пропускается; поля можно заключать в двойные кавычки; крепость — 0–100, объём — 0–5000 мл; некорректные строки пропускаются и подсчитываются. Пример: `examples/sample_cocktails.csv`.

---
*Дата последнего обновления: 3 декабря 2026 г.*
