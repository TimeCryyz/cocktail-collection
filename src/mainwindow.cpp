#include "mainwindow.h"

#include "addcocktaildialog.h"
#include "cocktaildelegate.h"
#include "hotkeyfilter.h"
#include "notificationwidget.h"
#include "spinnerwidget.h"
#include "strengthchartwidget.h"
#include "models/cocktailimportworker.h"
#include "models/cocktailio.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QSqlError>
#include <QSqlTableModel>
#include <QStatusBar>
#include <QStringConverter>
#include <QTabWidget>
#include <QTableView>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <QToolBar>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    qRegisterMetaType<QList<Cocktail>>("QList<Cocktail>");

    setupUi();
    m_toast = new NotificationWidget(centralWidget());

    setupStatusBar();
    setupMenu();
    setupToolBar();
    setupImportThread();
    setupDatabase();
    setupFileTab();
    setupAutosave();

    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested,
            this, &MainWindow::onFindRequested);

    m_timer = new QTimer(this);
    m_timer->setInterval(2000);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::animateChart);
    m_timer->start();

    log(QStringLiteral("[INIT] коллекция коктейлей запущена"));
}

MainWindow::~MainWindow()
{
    shutdownImportThread();

    if (m_sqlView)
        m_sqlView->setModel(nullptr);
    delete m_sqlModel;
    m_sqlModel = nullptr;

    log(QStringLiteral("[DESTROY] MainWindow"));
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Коллекция рецептов коктейлей (Вариант 15)"));
    resize(1020, 720);

    auto *centralWidget = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(10, 10, 10, 10);
    rootLayout->setSpacing(8);

    auto *searchRow = new QHBoxLayout();
    searchRow->addWidget(new QLabel(QStringLiteral("Поиск:"), centralWidget));
    m_searchEdit = new QLineEdit(centralWidget);
    m_searchEdit->setPlaceholderText(QStringLiteral("Название или ингредиенты…"));
    m_searchEdit->setClearButtonEnabled(true);
    searchRow->addWidget(m_searchEdit, 1);

    auto *resetSearch = new QPushButton(QStringLiteral("Сбросить"), centralWidget);
    searchRow->addWidget(resetSearch);
    rootLayout->addLayout(searchRow);

    connect(m_searchEdit, &QLineEdit::textChanged,
            this, &MainWindow::onSearchChanged);
    connect(resetSearch, &QPushButton::clicked, this, [this] {
        m_searchEdit->clear();
        applyFilter();
    });

    auto *splitter = new QSplitter(Qt::Horizontal, centralWidget);

    auto *left = new QWidget(splitter);
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);

    m_listView = new QListView(left);
    m_model = new CocktailModel(this);
    m_listView->setModel(m_model);
    m_listView->setItemDelegate(new CocktailDelegate(m_listView));
    m_listView->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    leftLayout->addWidget(m_listView, 2);

    m_chart = new StrengthChartWidget(left);
    leftLayout->addWidget(m_chart, 1);

    connect(m_chart, &StrengthChartWidget::barClicked,
            this, &MainWindow::onChartBarClicked);
    connect(m_listView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this](const QModelIndex &current, const QModelIndex &) {
                if (m_chart)
                    m_chart->setSelectedIndex(current.isValid() ? current.row() : -1);
            });

    // Редактирование названия в списке (ЛР5) сразу сохраняем в SQLite.
    connect(m_model, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &topLeft, const QModelIndex &,
                   const QList<int> &) {
                if (!m_dbReady || !topLeft.isValid())
                    return;
                const Cocktail cocktail = m_model->cocktailAt(topLeft.row());
                if (cocktail.id < 0)
                    return;

                QString error;
                if (!m_repository.updateCocktail(cocktail, &error)) {
                    log(QStringLiteral("[DB] %1").arg(error));
                    statusBar()->showMessage(error, 4000);
                    return;
                }
                for (Cocktail &item : m_allCocktails) {
                    if (item.id == cocktail.id) {
                        item.name = cocktail.name;
                        break;
                    }
                }
                refreshChart();
                log(QStringLiteral("[EDIT] сохранено название «%1»").arg(cocktail.name));
            });

    splitter->addWidget(left);

    m_rightTabs = new QTabWidget(splitter);

    auto *dbPage = new QWidget(m_rightTabs);
    auto *dbLayout = new QVBoxLayout(dbPage);
    m_sqlView = new QTableView(dbPage);
    m_sqlView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_sqlView->setAlternatingRowColors(true);
    m_sqlView->horizontalHeader()->setStretchLastSection(true);
    dbLayout->addWidget(m_sqlView, 1);

    auto *dbButtons = new QHBoxLayout();
    auto *submitButton = new QPushButton(QStringLiteral("Сохранить правки"), dbPage);
    auto *revertButton = new QPushButton(QStringLiteral("Отменить правки"), dbPage);
    auto *refreshButton = new QPushButton(QStringLiteral("Обновить"), dbPage);
    dbButtons->addWidget(submitButton);
    dbButtons->addWidget(revertButton);
    dbButtons->addWidget(refreshButton);
    dbButtons->addStretch();
    dbLayout->addLayout(dbButtons);

    m_dbInfoLabel = new QLabel(dbPage);
    m_dbInfoLabel->setWordWrap(true);
    m_dbInfoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dbLayout->addWidget(m_dbInfoLabel);

    connect(submitButton, &QPushButton::clicked, this, &MainWindow::onSqlSubmit);
    connect(revertButton, &QPushButton::clicked, this, &MainWindow::onSqlRevert);
    connect(refreshButton, &QPushButton::clicked, this, [this] {
        refreshSqlModel(true);
        log(QStringLiteral("[SQL] таблица перечитана"));
    });

    m_rightTabs->addTab(dbPage, QStringLiteral("База данных"));

    auto *filesPage = new QWidget(m_rightTabs);
    auto *filesLayout = new QVBoxLayout(filesPage);
    m_fileTree = new QTreeView(filesPage);
    m_fileTree->setAlternatingRowColors(true);
    filesLayout->addWidget(m_fileTree, 1);

    m_fileInfoLabel = new QLabel(filesPage);
    m_fileInfoLabel->setWordWrap(true);
    m_fileInfoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    filesLayout->addWidget(m_fileInfoLabel);

    auto *fileButtons = new QHBoxLayout();
    auto *fileRefresh = new QPushButton(QStringLiteral("Обновить"), filesPage);
    auto *backupButton = new QPushButton(QStringLiteral("Резервная копия"), filesPage);
    auto *openDirButton = new QPushButton(QStringLiteral("Открыть папку"), filesPage);
    fileButtons->addWidget(fileRefresh);
    fileButtons->addWidget(backupButton);
    fileButtons->addWidget(openDirButton);
    fileButtons->addStretch();
    filesLayout->addLayout(fileButtons);

    connect(fileRefresh, &QPushButton::clicked, this, &MainWindow::refreshFileTree);
    connect(backupButton, &QPushButton::clicked, this, &MainWindow::onBackup);
    connect(openDirButton, &QPushButton::clicked, this, &MainWindow::onOpenDataDir);

    m_rightTabs->addTab(filesPage, QStringLiteral("Файлы"));

    splitter->addWidget(m_rightTabs);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    rootLayout->addWidget(splitter, 1);

    setCentralWidget(centralWidget);
}

void MainWindow::setupMenu()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&Файл"));

    m_addAction = new QAction(QStringLiteral("Добавить коктейль"), this);
    m_addAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    m_addAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_addAction, &QAction::triggered, this, &MainWindow::onAddCocktail);
    fileMenu->addAction(m_addAction);

    m_saveAction = new QAction(QStringLiteral("Сохранить"), this);
    m_saveAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+S")));
    m_saveAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSave);
    fileMenu->addAction(m_saveAction);

    fileMenu->addSeparator();

    m_importCsvAction = new QAction(QStringLiteral("Импорт CSV…"), this);
    m_importCsvAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+O")));
    m_importCsvAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_importCsvAction, &QAction::triggered, this, &MainWindow::onImportCsv);
    fileMenu->addAction(m_importCsvAction);

    m_exportJsonAction = new QAction(QStringLiteral("Экспорт JSON…"), this);
    m_exportJsonAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+E")));
    m_exportJsonAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_exportJsonAction, &QAction::triggered, this, &MainWindow::onExportJson);
    fileMenu->addAction(m_exportJsonAction);

    m_exportCsvAction = new QAction(QStringLiteral("Экспорт CSV…"), this);
    connect(m_exportCsvAction, &QAction::triggered, this, &MainWindow::onExportCsv);
    fileMenu->addAction(m_exportCsvAction);

    m_importJsonAction = new QAction(QStringLiteral("Импорт JSON…"), this);
    connect(m_importJsonAction, &QAction::triggered, this, &MainWindow::onImportJson);
    fileMenu->addAction(m_importJsonAction);

    m_backupAction = new QAction(QStringLiteral("Резервная копия"), this);
    connect(m_backupAction, &QAction::triggered, this, &MainWindow::onBackup);
    fileMenu->addAction(m_backupAction);

    fileMenu->addSeparator();

    m_exitAction = new QAction(QStringLiteral("Выход"), this);
    m_exitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    m_exitAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);
    fileMenu->addAction(m_exitAction);

    QMenu *editMenu = menuBar()->addMenu(QStringLiteral("&Правка"));

    m_deleteAction = new QAction(QStringLiteral("Удалить коктейль"), this);
    m_deleteAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+D")));
    m_deleteAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_deleteAction, &QAction::triggered, this, &MainWindow::onDeleteCocktail);
    editMenu->addAction(m_deleteAction);

    m_clearSelectionAction = new QAction(QStringLiteral("Снять выделение"), this);
    connect(m_clearSelectionAction, &QAction::triggered, this, &MainWindow::clearSelection);
    editMenu->addAction(m_clearSelectionAction);

    m_clearAction = new QAction(QStringLiteral("Очистить коллекцию"), this);
    connect(m_clearAction, &QAction::triggered, this, &MainWindow::onClearCollection);
    editMenu->addAction(m_clearAction);

    editMenu->addSeparator();

    m_findAction = new QAction(QStringLiteral("Поиск"), this);
    m_findAction->setToolTip(QStringLiteral("Ctrl+F"));
    connect(m_findAction, &QAction::triggered, this, &MainWindow::focusSearch);
    editMenu->addAction(m_findAction);

    m_cancelImportAction = new QAction(QStringLiteral("Отменить импорт"), this);
    connect(m_cancelImportAction, &QAction::triggered, this, &MainWindow::onCancelImport);
    m_cancelImportAction->setEnabled(false);
    editMenu->addAction(m_cancelImportAction);

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("&Справка"));
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("О программе"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);

    m_busyActions = {m_addAction, m_deleteAction, m_saveAction, m_clearAction,
                     m_importCsvAction, m_exportJsonAction, m_exportCsvAction,
                     m_importJsonAction, m_backupAction};
}

void MainWindow::setupToolBar()
{
    QToolBar *toolBar = addToolBar(QStringLiteral("Главная панель"));
    toolBar->setMovable(true);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    toolBar->addAction(m_addAction);
    toolBar->addAction(m_deleteAction);
    toolBar->addAction(m_clearSelectionAction);
    toolBar->addAction(m_saveAction);
    toolBar->addSeparator();
    toolBar->addAction(m_importCsvAction);
    toolBar->addAction(m_exportJsonAction);
    toolBar->addAction(m_backupAction);
    toolBar->addSeparator();

    QAction *colorAction = toolBar->addAction(QStringLiteral("Сменить цвет графика"));
    connect(colorAction, &QAction::triggered, this, [this] {
        if (m_chart) {
            m_chart->toggleColorMode();
            statusBar()->showMessage(QStringLiteral("Цвет графика изменён"), 2000);
        }
    });

    QAction *timerAction = toolBar->addAction(QStringLiteral("Стоп/Старт мигания"));
    connect(timerAction, &QAction::triggered, this, &MainWindow::toggleTimer);

    toolBar->addSeparator();
    toolBar->addAction(m_cancelImportAction);
}

void MainWindow::setupStatusBar()
{
    statusBar()->showMessage(QStringLiteral("Готово к работе."));

    m_spinner = new SpinnerWidget(this);
    m_spinner->setFixedSize(22, 22);
    statusBar()->addPermanentWidget(m_spinner);

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_progress->setFixedWidth(180);
    m_progress->hide();
    statusBar()->addPermanentWidget(m_progress);
}

void MainWindow::setupAutosave()
{
    m_autosaveTimer = new QTimer(this);
    m_autosaveTimer->setInterval(60 * 1000);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::onAutosave);
    m_autosaveTimer->start();
    log(QStringLiteral("[TIMER] автосохранение запущено (интервал 60 сек)"));
}

void MainWindow::setupDatabase()
{
    QString error;
    if (!m_repository.open(&error) || !m_repository.ensureSchema(&error)
        || !m_repository.seedIfEmpty(&error)) {
        QMessageBox::critical(this, QStringLiteral("База данных"), error);
        log(QStringLiteral("[DB] ошибка: %1").arg(error));
        return;
    }

    m_dbReady = true;

    m_sqlModel = new QSqlTableModel(this, m_repository.connection());
    m_sqlModel->setTable(QStringLiteral("cocktails"));
    m_sqlModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_sqlModel->setHeaderData(0, Qt::Horizontal, QStringLiteral("Код"));
    m_sqlModel->setHeaderData(1, Qt::Horizontal, QStringLiteral("Название"));
    m_sqlModel->setHeaderData(2, Qt::Horizontal, QStringLiteral("Ингредиенты"));
    m_sqlModel->setHeaderData(3, Qt::Horizontal, QStringLiteral("Крепость"));
    m_sqlModel->setHeaderData(4, Qt::Horizontal, QStringLiteral("Объём"));
    m_sqlModel->setSort(1, Qt::AscendingOrder);
    m_sqlModel->select();

    m_sqlView->setModel(m_sqlModel);
    m_sqlView->setColumnHidden(0, true);
    m_sqlView->setColumnWidth(1, 160);
    m_sqlView->setColumnWidth(2, 260);
    m_sqlView->setColumnWidth(3, 90);
    m_sqlView->setColumnWidth(4, 80);
    m_sqlView->setSortingEnabled(true);

    reloadCocktails();
    refreshDbInfo();
    log(QStringLiteral("[DB] SQLite готов: %1").arg(m_repository.path()));
}

void MainWindow::setupImportThread()
{
    m_importThread = new QThread(this);
    m_importWorker = new CocktailImportWorker();
    m_importWorker->moveToThread(m_importThread);

    connect(m_importThread, &QThread::finished,
            m_importWorker, &QObject::deleteLater);
    connect(this, &MainWindow::startCsvImport,
            m_importWorker, &CocktailImportWorker::parseCsv);

    connect(m_importWorker, &CocktailImportWorker::progressChanged,
            this, &MainWindow::onImportProgress, Qt::QueuedConnection);
    connect(m_importWorker, &CocktailImportWorker::finished,
            this, &MainWindow::onImportFinished, Qt::QueuedConnection);
    connect(m_importWorker, &CocktailImportWorker::errorOccurred,
            this, &MainWindow::onImportError, Qt::QueuedConnection);
    connect(m_importWorker, &CocktailImportWorker::cancelled,
            this, &MainWindow::onImportCancelled, Qt::QueuedConnection);

    m_importThread->start();
    log(QStringLiteral("[IMPORT] рабочий поток запущен"));
}

void MainWindow::setupFileTab()
{
    const QString directory = CocktailIO::dataDirectory();

    m_fileModel = new QFileSystemModel(this);
    m_fileModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_fileModel->setRootPath(directory);

    m_fileTree->setModel(m_fileModel);
    m_fileTree->setRootIndex(m_fileModel->index(directory));
    m_fileTree->hideColumn(2);
    m_fileTree->setColumnWidth(0, 230);
    m_fileTree->setColumnWidth(1, 90);
    m_fileTree->setColumnWidth(3, 140);

    connect(m_fileTree->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &MainWindow::onFileSelectionChanged);

    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(directory));

    m_dataWatcher = new QFileSystemWatcher(this);
    if (m_dataWatcher->addPath(directory)) {
        connect(m_dataWatcher, &QFileSystemWatcher::directoryChanged,
                this, &MainWindow::onDataDirectoryChanged);
        log(QStringLiteral("[WATCH] наблюдение за каталогом данных: %1").arg(directory));
    }
}

void MainWindow::reloadCocktails()
{
    if (!m_dbReady)
        return;

    QString error;
    const QList<Cocktail> cocktails = m_repository.allCocktails(&error);
    if (!error.isEmpty()) {
        log(QStringLiteral("[DB] %1").arg(error));
        statusBar()->showMessage(error, 5000);
        return;
    }

    m_allCocktails = cocktails;
    applyFilter();
    refreshDbInfo();
    refreshSqlModel(false);
}

void MainWindow::applyFilter()
{
    const QString needle = m_searchEdit ? m_searchEdit->text().trimmed() : QString();
    m_visibleCocktails.clear();

    for (const Cocktail &cocktail : m_allCocktails) {
        if (!needle.isEmpty()
            && !cocktail.name.contains(needle, Qt::CaseInsensitive)
            && !cocktail.ingredients.contains(needle, Qt::CaseInsensitive)) {
            continue;
        }
        m_visibleCocktails.append(cocktail);
    }

    m_model->setCocktails(m_visibleCocktails);
    refreshChart();
    statusBar()->showMessage(
        QStringLiteral("Показано %1 из %2").arg(m_visibleCocktails.size())
            .arg(m_allCocktails.size()),
        3000);
}

void MainWindow::refreshChart()
{
    if (!m_chart)
        return;
    m_chart->setData(m_model->getCocktails());
    const QModelIndex current = m_listView->currentIndex();
    m_chart->setSelectedIndex(current.isValid() ? current.row() : -1);
}

void MainWindow::refreshDbInfo()
{
    if (!m_dbInfoLabel)
        return;

    if (!m_dbReady) {
        m_dbInfoLabel->setText(QStringLiteral("SQLite: база не подключена"));
        return;
    }

    const QFileInfo info(m_repository.path());
    m_dbInfoLabel->setText(
        QStringLiteral("SQLite: %1\nКоктейлей: %2\nФайл: %3 (%4)")
            .arg(m_repository.path())
            .arg(m_repository.count())
            .arg(info.fileName(), QLocale().formattedDataSize(info.size())));
}

void MainWindow::refreshSqlModel(bool force)
{
    if (!m_sqlModel)
        return;
    if (!force && m_sqlModel->isDirty())
        return;
    m_sqlModel->select();
}

void MainWindow::refreshFileTree()
{
    if (!m_fileModel)
        return;
    const QString directory = CocktailIO::dataDirectory();
    m_fileModel->setRootPath(directory);
    m_fileTree->setRootIndex(m_fileModel->index(directory));
    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(directory));
}

bool MainWindow::currentCocktail(Cocktail *cocktail) const
{
    if (!cocktail)
        return false;
    const QModelIndex current = m_listView->currentIndex();
    if (!current.isValid() || current.row() < 0 || current.row() >= m_visibleCocktails.size())
        return false;
    *cocktail = m_visibleCocktails.at(current.row());
    return true;
}

void MainWindow::selectCocktailById(int id)
{
    for (int row = 0; row < m_visibleCocktails.size(); ++row) {
        if (m_visibleCocktails.at(row).id == id) {
            const QModelIndex index = m_model->index(row, 0);
            m_listView->setCurrentIndex(index);
            m_listView->scrollTo(index);
            return;
        }
    }
}

void MainWindow::showToast(const QString &text)
{
    if (m_toast)
        m_toast->showAnimated(text);
}

void MainWindow::log(const QString &message)
{
    QTextStream out(stdout);
    out.setEncoding(QStringConverter::Utf8);
    out << message << '\n';
    out.flush();
}

void MainWindow::onAddCocktail()
{
    if (!m_dbReady || m_importing)
        return;

    AddCocktailDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString name = dialog.name().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Проверка данных"),
                             QStringLiteral("Введите название коктейля."));
        log(QStringLiteral("[VALIDATION] пустое название коктейля"));
        return;
    }

    Cocktail cocktail;
    cocktail.name = name;
    cocktail.ingredients = dialog.ingredients().trimmed();
    cocktail.strength = dialog.strength();
    cocktail.volume = dialog.volume();

    if (cocktail.volume < 0 || cocktail.volume > 5000) {
        QMessageBox::warning(this, QStringLiteral("Проверка данных"),
                             QStringLiteral("Объём должен быть от 0 до 5000 мл."));
        return;
    }

    int id = -1;
    QString error;
    if (!m_repository.addCocktail(cocktail, &id, &error)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка базы данных"), error);
        log(QStringLiteral("[DB] %1").arg(error));
        return;
    }

    reloadCocktails();
    selectCocktailById(id);
    showToast(QStringLiteral("Коктейль «%1» добавлен").arg(name));
    statusBar()->showMessage(QStringLiteral("Коктейль добавлен!"), 3000);
    log(QStringLiteral("[CRUD] добавлен коктейль «%1» (id %2)").arg(name).arg(id));
}

void MainWindow::onDeleteCocktail()
{
    if (!m_dbReady || m_importing)
        return;

    Cocktail cocktail;
    if (!currentCocktail(&cocktail)) {
        QMessageBox::warning(this, QStringLiteral("Внимание"),
                             QStringLiteral("Сначала выберите коктейль в списке!"));
        return;
    }

    if (QMessageBox::question(this, QStringLiteral("Удаление"),
                              QStringLiteral("Удалить коктейль «%1»?").arg(cocktail.name))
        != QMessageBox::Yes)
        return;

    QString error;
    if (!m_repository.removeCocktail(cocktail.id, &error)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка базы данных"), error);
        return;
    }

    reloadCocktails();
    showToast(QStringLiteral("Коктейль «%1» удалён").arg(cocktail.name));
    statusBar()->showMessage(QStringLiteral("Коктейль удалён!"), 3000);
    log(QStringLiteral("[CRUD] удалён коктейль «%1»").arg(cocktail.name));
}

void MainWindow::onClearCollection()
{
    if (!m_dbReady || m_importing)
        return;
    if (m_allCocktails.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Коллекция"),
                                 QStringLiteral("Коллекция уже пуста."));
        return;
    }

    if (QMessageBox::question(this, QStringLiteral("Очистка"),
                              QStringLiteral("Удалить все коктейли из коллекции?"))
        != QMessageBox::Yes)
        return;

    QString error;
    if (!m_repository.clearAll(&error)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка базы данных"), error);
        return;
    }

    reloadCocktails();
    showToast(QStringLiteral("Коллекция очищена"));
    log(QStringLiteral("[CRUD] коллекция очищена"));
}

void MainWindow::onSave()
{
    if (!m_dbReady || m_importing)
        return;

    if (m_sqlModel && m_sqlModel->isDirty()) {
        if (!m_sqlModel->submitAll()) {
            QMessageBox::warning(this, QStringLiteral("Сохранение"),
                                 m_sqlModel->lastError().text());
            return;
        }
        m_sqlModel->select();
        reloadCocktails();
    }

    refreshDbInfo();
    showToast(QStringLiteral("Коллекция сохранена в SQLite"));
    statusBar()->showMessage(QStringLiteral("Сохранено в SQLite"), 3000);
    log(QStringLiteral("[SAVE] коллекция сохранена, коктейлей: %1").arg(m_allCocktails.size()));
}

void MainWindow::onSettings()
{
    const QString text =
        QStringLiteral("Коллекция рецептов коктейлей\n\n"
                       "База данных:\n%1\n\n"
                       "Каталог данных:\n%2\n\n"
                       "Экспорт JSON по умолчанию:\n%3\n\n"
                       "Формат CSV для импорта:\n"
                       "name;ingredients;strength;volume")
            .arg(m_dbReady ? m_repository.path() : QStringLiteral("база не подключена"),
                 CocktailIO::dataDirectory(),
                 CocktailIO::defaultJsonPath());
    QMessageBox::information(this, QStringLiteral("Настройки"), text);
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onAutosave()
{
    const QString message = QStringLiteral("[AUTOSAVE] коллекция в SQLite, коктейлей: %1")
                                .arg(m_dbReady ? m_repository.count() : 0);
    log(message);
    statusBar()->showMessage(QStringLiteral("Автосохранение: данные в SQLite"), 3000);
}

void MainWindow::clearSelection()
{
    m_listView->clearSelection();
    if (m_chart)
        m_chart->setSelectedIndex(-1);
    statusBar()->showMessage(QStringLiteral("Выделение снято"), 2000);
}

void MainWindow::animateChart()
{
    if (m_chart)
        m_chart->toggleColorMode();
}

void MainWindow::toggleTimer()
{
    if (m_timer->isActive()) {
        m_timer->stop();
        statusBar()->showMessage(QStringLiteral("Мигание графика остановлено"), 2000);
    } else {
        m_timer->start();
        statusBar()->showMessage(QStringLiteral("Мигание графика запущено"), 2000);
    }
}

void MainWindow::onSearchChanged(const QString & /*text*/)
{
    applyFilter();
}

void MainWindow::onChartBarClicked(int index)
{
    if (index < 0 || index >= m_visibleCocktails.size())
        return;
    const QModelIndex modelIndex = m_model->index(index, 0);
    m_listView->setCurrentIndex(modelIndex);
    m_listView->scrollTo(modelIndex);
    statusBar()->showMessage(
        QStringLiteral("Выбран: %1").arg(m_visibleCocktails.at(index).name), 2000);
}

void MainWindow::onFindRequested()
{
    focusSearch();
}

void MainWindow::focusSearch()
{
    m_searchEdit->setFocus();
    m_searchEdit->selectAll();
}

void MainWindow::onImportCsv()
{
    if (!m_dbReady || m_importing)
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Импорт CSV"), CocktailIO::dataDirectory(),
        QStringLiteral("CSV (*.csv);;Все файлы (*)"));
    if (path.isEmpty())
        return;

    m_importing = true;
    setImportBusy(true);
    m_progress->setValue(0);
    m_progress->show();
    m_spinner->startSpin();
    m_spinner->fadeIn();
    statusBar()->showMessage(QStringLiteral("Импорт CSV: %1").arg(QFileInfo(path).fileName()));

    log(QStringLiteral("[IMPORT] старт: %1").arg(path));
    emit startCsvImport(path);
}

void MainWindow::onImportProgress(int percent)
{
    if (!m_importing)
        return;
    m_progress->setValue(percent);
    statusBar()->showMessage(QStringLiteral("Импорт CSV: %1%").arg(percent));
}

void MainWindow::onImportFinished(const QList<Cocktail> &cocktails, int skipped)
{
    if (!m_importing)
        return;

    int inserted = 0;
    QString error;
    if (!m_repository.bulkInsert(cocktails, &inserted, &error)) {
        QMessageBox::warning(this, QStringLiteral("Импорт CSV"), error);
        log(QStringLiteral("[IMPORT] ошибка: %1").arg(error));
        finishImport();
        return;
    }

    reloadCocktails();
    refreshFileTree();
    showToast(QStringLiteral("Импортировано %1 коктейлей, пропущено %2")
                  .arg(inserted)
                  .arg(skipped));
    log(QStringLiteral("[IMPORT] готово: вставлено %1, пропущено %2")
            .arg(inserted)
            .arg(skipped));
    finishImport();
}

void MainWindow::onImportError(const QString &message)
{
    if (!m_importing)
        return;
    QMessageBox::warning(this, QStringLiteral("Импорт CSV"), message);
    log(QStringLiteral("[IMPORT] ошибка: %1").arg(message));
    finishImport();
}

void MainWindow::onImportCancelled()
{
    if (!m_importing)
        return;
    showToast(QStringLiteral("Импорт отменён"));
    log(QStringLiteral("[IMPORT] отменён пользователем"));
    finishImport();
}

void MainWindow::onCancelImport()
{
    if (!m_importing || m_importWorker.isNull())
        return;
    m_importWorker->cancel();
    m_cancelImportAction->setEnabled(false);
    statusBar()->showMessage(QStringLiteral("Отмена импорта…"));
    log(QStringLiteral("[IMPORT] запрошена отмена"));
}

void MainWindow::setImportBusy(bool busy)
{
    for (QAction *action : m_busyActions)
        action->setEnabled(!busy);
    m_cancelImportAction->setEnabled(busy);
}

void MainWindow::finishImport()
{
    m_importing = false;
    m_progress->hide();
    m_spinner->stopSpin();
    m_spinner->fadeOut();
    setImportBusy(false);
    statusBar()->showMessage(QStringLiteral("Импорт завершён"), 3000);
}

void MainWindow::shutdownImportThread()
{
    if (!m_importThread)
        return;

    if (m_importThread->isRunning()) {
        log(QStringLiteral("[SHUTDOWN] cancel -> quit -> wait"));
        if (!m_importWorker.isNull())
            m_importWorker->cancel();
        m_importThread->quit();
        if (!m_importThread->wait(5000)) {
            m_importThread->terminate();
            m_importThread->wait();
        }
    }
    m_importThread = nullptr;
}

void MainWindow::onExportJson()
{
    if (!m_dbReady || m_importing)
        return;

    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт JSON"), CocktailIO::defaultJsonPath(),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!CocktailIO::exportJson(path, m_allCocktails, &error)) {
        QMessageBox::warning(this, QStringLiteral("Экспорт JSON"), error);
        return;
    }

    refreshFileTree();
    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(path));
    showToast(QStringLiteral("Экспорт JSON: %1").arg(QFileInfo(path).fileName()));
    log(QStringLiteral("[EXPORT] JSON: %1").arg(path));
}

void MainWindow::onImportJson()
{
    if (!m_dbReady || m_importing)
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Импорт JSON"), CocktailIO::dataDirectory(),
        QStringLiteral("JSON (*.json);;Все файлы (*)"));
    if (path.isEmpty())
        return;

    QList<Cocktail> cocktails;
    QString error;
    if (!CocktailIO::importJson(path, &cocktails, &error)) {
        QMessageBox::warning(this, QStringLiteral("Импорт JSON"), error);
        return;
    }

    int inserted = 0;
    if (!m_repository.bulkInsert(cocktails, &inserted, &error)) {
        QMessageBox::warning(this, QStringLiteral("Импорт JSON"), error);
        return;
    }

    reloadCocktails();
    refreshFileTree();
    showToast(QStringLiteral("Импортировано %1 коктейлей из JSON").arg(inserted));
    log(QStringLiteral("[IMPORT] JSON: %1 коктейлей").arg(inserted));
}

void MainWindow::onExportCsv()
{
    if (!m_dbReady || m_importing)
        return;

    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт CSV"), CocktailIO::defaultCsvPath(),
        QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!CocktailIO::exportCsv(path, m_allCocktails, &error)) {
        QMessageBox::warning(this, QStringLiteral("Экспорт CSV"), error);
        return;
    }

    refreshFileTree();
    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(path));
    showToast(QStringLiteral("Экспорт CSV: %1").arg(QFileInfo(path).fileName()));
    log(QStringLiteral("[EXPORT] CSV: %1").arg(path));
}

void MainWindow::onBackup()
{
    if (!m_dbReady)
        return;

    QString backupPath;
    QString error;
    if (!CocktailIO::backupDatabase(m_repository.connection(), &backupPath, &error)) {
        QMessageBox::warning(this, QStringLiteral("Резервная копия"), error);
        return;
    }

    refreshFileTree();
    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(backupPath));
    showToast(QStringLiteral("Резервная копия создана"));
    log(QStringLiteral("[BACKUP] %1").arg(backupPath));
}

void MainWindow::onOpenDataDir()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(CocktailIO::dataDirectory()));
}

void MainWindow::onSqlSubmit()
{
    if (!m_sqlModel)
        return;
    if (!m_sqlModel->isDirty()) {
        log(QStringLiteral("[SQL] несохранённых правок нет"));
        return;
    }
    if (!m_sqlModel->submitAll()) {
        QMessageBox::warning(this, QStringLiteral("SQL"),
                             m_sqlModel->lastError().text());
        return;
    }
    m_sqlModel->select();
    reloadCocktails();
    showToast(QStringLiteral("Правки SQL сохранены"));
    log(QStringLiteral("[SQL] правки сохранены"));
}

void MainWindow::onSqlRevert()
{
    if (!m_sqlModel)
        return;
    m_sqlModel->revertAll();
    m_sqlModel->select();
    reloadCocktails();
    log(QStringLiteral("[SQL] правки отменены"));
}

void MainWindow::onFileSelectionChanged(const QModelIndex &current,
                                        const QModelIndex & /*previous*/)
{
    if (!m_fileModel || !current.isValid())
        return;
    const QString path = m_fileModel->filePath(current);
    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(path));
}

void MainWindow::onDataDirectoryChanged(const QString &path)
{
    log(QStringLiteral("[WATCH] каталог данных изменён: %1").arg(path));
    refreshFileTree();
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this, QStringLiteral("О программе"),
        QStringLiteral("<h2>Сквозной проект</h2>"
                       "<p><b>Тема:</b> Коллекция рецептов коктейлей (Вариант 15)</p>"
                       "<p><b>Студент:</b> Филатов Вячеслав Викторович</p>"
                       "<p>Интегрированы ЛР2–ЛР11: Model-View, делегат, QPainter, "
                       "анимации, QThread, файлы JSON/CSV и SQLite.</p>"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    const QString question = m_importing
                                 ? QStringLiteral("Импорт ещё идёт. Отменить его и выйти?")
                                 : QStringLiteral("Завершить работу с коллекцией?");
    if (QMessageBox::question(this, QStringLiteral("Выход"), question)
        != QMessageBox::Yes) {
        event->ignore();
        return;
    }

    if (m_importing)
        onCancelImport();

    if (m_sqlModel && m_sqlModel->isDirty())
        m_sqlModel->revertAll();

    shutdownImportThread();
    event->accept();
}
