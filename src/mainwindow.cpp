#include "mainwindow.h"

#include "addcocktaildialog.h"
#include "cocktaildelegate.h"
#include "cocktailshare.h"
#include "hotkeyfilter.h"
#include "logger.h"
#include "notificationwidget.h"
#include "platformservices.h"
#include "shareprotocol.h"
#include "spinnerwidget.h"
#include "strengthchartwidget.h"
#include "weatherclient.h"
#include "models/cocktailimportworker.h"
#include "models/cocktailio.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHostAddress>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListView>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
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
    setupWeatherTab();
    setupShareTab();
    setupAutosave();

    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested,
            this, &MainWindow::onFindRequested);

    m_services = new PlatformServices(this);
    connect(m_services, &PlatformServices::showRequested,
            this, &MainWindow::onTrayShow);
    connect(m_services, &PlatformServices::quitRequested,
            this, &MainWindow::onTrayQuit);
    connect(m_services, &PlatformServices::logLine, this, [this](const QString &line) {
        log(line);
    });
    m_services->initTray();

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

    m_exportXmlAction = new QAction(QStringLiteral("Экспорт XML…"), this);
    connect(m_exportXmlAction, &QAction::triggered, this, &MainWindow::onExportXml);
    fileMenu->addAction(m_exportXmlAction);

    m_importXmlAction = new QAction(QStringLiteral("Импорт XML…"), this);
    connect(m_importXmlAction, &QAction::triggered, this, &MainWindow::onImportXml);
    fileMenu->addAction(m_importXmlAction);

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
    QAction *platformAction = helpMenu->addAction(QStringLiteral("Сведения о платформе"));
    connect(platformAction, &QAction::triggered, this, &MainWindow::showPlatformInfo);
    QAction *trayAction = helpMenu->addAction(QStringLiteral("Свернуть в трей"));
    connect(trayAction, &QAction::triggered, this, &MainWindow::hideToTray);

    m_busyActions = {m_addAction, m_deleteAction, m_saveAction, m_clearAction,
                     m_importCsvAction, m_exportJsonAction, m_exportCsvAction,
                     m_importJsonAction, m_exportXmlAction, m_importXmlAction,
                     m_backupAction};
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
    toolBar->addAction(m_exportXmlAction);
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

void MainWindow::setupWeatherTab()
{
    auto *page = new QWidget(m_rightTabs);
    auto *layout = new QVBoxLayout(page);

    auto *cityRow = new QHBoxLayout();
    m_weatherCity = new QLineEdit(page);
    m_weatherCity->setPlaceholderText(QStringLiteral("Город, например Москва"));
    m_weatherCity->setText(QStringLiteral("Москва"));
    m_weatherFetchBtn = new QPushButton(QStringLiteral("Узнать погоду"), page);
    m_weatherCacheBtn = new QPushButton(QStringLiteral("Из кэша"), page);
    cityRow->addWidget(new QLabel(QStringLiteral("Город:"), page));
    cityRow->addWidget(m_weatherCity, 1);
    cityRow->addWidget(m_weatherFetchBtn);
    cityRow->addWidget(m_weatherCacheBtn);
    layout->addLayout(cityRow);

    m_weatherHeadline = new QLabel(QStringLiteral("Погода не загружена"), page);
    m_weatherHeadline->setStyleSheet(QStringLiteral("font-size:18px; font-weight:bold;"));
    m_weatherHeadline->setWordWrap(true);
    layout->addWidget(m_weatherHeadline);

    m_weatherDetails = new QLabel(page);
    m_weatherDetails->setWordWrap(true);
    layout->addWidget(m_weatherDetails);

    m_weatherSource = new QLabel(page);
    m_weatherSource->setWordWrap(true);
    layout->addWidget(m_weatherSource);

    m_weatherAdvice = new QLabel(page);
    m_weatherAdvice->setWordWrap(true);
    m_weatherAdvice->setStyleSheet(QStringLiteral("QLabel { background:#f0f4fa; padding:8px; }"));
    layout->addWidget(m_weatherAdvice);
    layout->addStretch();

    connect(m_weatherFetchBtn, &QPushButton::clicked,
            this, &MainWindow::onWeatherRequest);
    connect(m_weatherCacheBtn, &QPushButton::clicked,
            this, &MainWindow::onWeatherFromCache);

    m_rightTabs->addTab(page, QStringLiteral("Погода"));

    m_weather = new WeatherClient(this);
    connect(m_weather, &WeatherClient::weatherReceived,
            this, &MainWindow::onWeatherReceived);
    connect(m_weather, &WeatherClient::requestFailed,
            this, &MainWindow::onWeatherFailed);
    connect(m_weather, &WeatherClient::stageChanged, this, [this](const QString &stage) {
        statusBar()->showMessage(stage, 3000);
    });
    connect(m_weather, &WeatherClient::logLine, this, [this](const QString &line) {
        log(line);
    });
}

void MainWindow::setupShareTab()
{
    auto *page = new QWidget(m_rightTabs);
    auto *layout = new QVBoxLayout(page);

    auto *settingsRow = new QHBoxLayout();
    m_shareNameEdit = new QLineEdit(page);
    m_shareNameEdit->setText(QStringLiteral("Коктейли"));
    m_sharePortSpin = new QSpinBox(page);
    m_sharePortSpin->setRange(1024, 65535);
    m_sharePortSpin->setValue(ShareProtocol::kDefaultChatPort);
    m_shareStartBtn = new QPushButton(QStringLiteral("Запустить"), page);
    m_shareStopBtn = new QPushButton(QStringLiteral("Остановить"), page);
    m_shareDiscoverBtn = new QPushButton(QStringLiteral("Найти соседей"), page);
    settingsRow->addWidget(new QLabel(QStringLiteral("Имя:"), page));
    settingsRow->addWidget(m_shareNameEdit, 1);
    settingsRow->addWidget(new QLabel(QStringLiteral("Порт:"), page));
    settingsRow->addWidget(m_sharePortSpin);
    settingsRow->addWidget(m_shareStartBtn);
    settingsRow->addWidget(m_shareStopBtn);
    settingsRow->addWidget(m_shareDiscoverBtn);
    layout->addLayout(settingsRow);

    m_sharePeers = new QListWidget(page);
    m_sharePeers->setMaximumHeight(100);
    layout->addWidget(new QLabel(QStringLiteral("Соседи в сети"), page));
    layout->addWidget(m_sharePeers);

    auto *targetRow = new QHBoxLayout();
    m_shareTargetEdit = new QLineEdit(page);
    m_shareTargetEdit->setPlaceholderText(QStringLiteral("IP адресата"));
    m_shareTargetPort = new QSpinBox(page);
    m_shareTargetPort->setRange(1024, 65535);
    m_shareTargetPort->setValue(ShareProtocol::kDefaultChatPort);
    targetRow->addWidget(new QLabel(QStringLiteral("Адресат:"), page));
    targetRow->addWidget(m_shareTargetEdit, 1);
    targetRow->addWidget(m_shareTargetPort);
    layout->addLayout(targetRow);

    auto *messageRow = new QHBoxLayout();
    m_shareMessageEdit = new QLineEdit(page);
    m_shareMessageEdit->setPlaceholderText(QStringLiteral("Текст сообщения или рецепта"));
    m_shareSendTextBtn = new QPushButton(QStringLiteral("Отправить текст"), page);
    m_shareSendRecipeBtn = new QPushButton(QStringLiteral("Отправить рецепт"), page);
    messageRow->addWidget(m_shareMessageEdit, 1);
    messageRow->addWidget(m_shareSendTextBtn);
    messageRow->addWidget(m_shareSendRecipeBtn);
    layout->addLayout(messageRow);

    m_shareLog = new QPlainTextEdit(page);
    m_shareLog->setReadOnly(true);
    m_shareLog->setPlaceholderText(QStringLiteral("Журнал обмена по UDP"));
    layout->addWidget(m_shareLog, 1);

    m_rightTabs->addTab(page, QStringLiteral("Сеть"));

    m_share = new CocktailShare(this);
    connect(m_shareStartBtn, &QPushButton::clicked, this, &MainWindow::onShareStart);
    connect(m_shareStopBtn, &QPushButton::clicked, this, &MainWindow::onShareStop);
    connect(m_shareDiscoverBtn, &QPushButton::clicked, this, &MainWindow::onShareDiscover);
    connect(m_shareSendTextBtn, &QPushButton::clicked, this, &MainWindow::onShareSendText);
    connect(m_shareSendRecipeBtn, &QPushButton::clicked, this, &MainWindow::onShareSendRecipe);
    connect(m_share, &CocktailShare::peerFound, this, &MainWindow::onSharePeerFound);
    connect(m_share, &CocktailShare::peerLeft, this, &MainWindow::onSharePeerLeft);
    connect(m_share, &CocktailShare::messageReceived,
            this, &MainWindow::onShareMessageReceived);
    connect(m_share, &CocktailShare::deliveryConfirmed,
            this, &MainWindow::onShareDeliveryConfirmed);
    connect(m_share, &CocktailShare::networkError, this, [this](const QString &message) {
        onShareLog(QStringLiteral("[ERROR] %1").arg(message));
    });
    connect(m_share, &CocktailShare::logLine, this, &MainWindow::onShareLog);

    m_shareStopBtn->setEnabled(false);
    m_shareDiscoverBtn->setEnabled(false);
    m_shareSendTextBtn->setEnabled(false);
    m_shareSendRecipeBtn->setEnabled(false);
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
    if (m_services)
        m_services->notify(QStringLiteral("CocktailCollection"), text);
}

void MainWindow::log(const QString &message)
{
    qInfo().noquote() << message;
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
                       "Журнал приложения:\n%4\n\n"
                       "Платформа: %5\n\n"
                       "Формат CSV для импорта:\n"
                       "name;ingredients;strength;volume")
            .arg(m_dbReady ? m_repository.path() : QStringLiteral("база не подключена"),
                 CocktailIO::dataDirectory(),
                 CocktailIO::defaultJsonPath(),
                 Logger::filePath(),
                 PlatformServices::platformName());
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

void MainWindow::onExportXml()
{
    if (!m_dbReady || m_importing)
        return;

    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт XML"), CocktailIO::defaultXmlPath(),
        QStringLiteral("XML (*.xml)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!CocktailIO::exportXml(path, m_allCocktails, &error)) {
        QMessageBox::warning(this, QStringLiteral("Экспорт XML"), error);
        return;
    }

    refreshFileTree();
    m_fileInfoLabel->setText(CocktailIO::formatFileInfo(path));
    showToast(QStringLiteral("Экспорт XML: %1").arg(QFileInfo(path).fileName()));
    log(QStringLiteral("[EXPORT] XML: %1").arg(path));
}

void MainWindow::onImportXml()
{
    if (!m_dbReady || m_importing)
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Импорт XML"), CocktailIO::dataDirectory(),
        QStringLiteral("XML (*.xml);;Все файлы (*)"));
    if (path.isEmpty())
        return;

    QList<Cocktail> cocktails;
    QString error;
    if (!CocktailIO::importXml(path, &cocktails, &error)) {
        QMessageBox::warning(this, QStringLiteral("Импорт XML"), error);
        return;
    }

    int inserted = 0;
    if (!m_repository.bulkInsert(cocktails, &inserted, &error)) {
        QMessageBox::warning(this, QStringLiteral("Импорт XML"), error);
        return;
    }

    reloadCocktails();
    refreshFileTree();
    showToast(QStringLiteral("Импортировано %1 коктейлей из XML").arg(inserted));
    log(QStringLiteral("[IMPORT] XML: %1 коктейлей").arg(inserted));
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

void MainWindow::onWeatherRequest()
{
    if (!m_weather)
        return;

    const QString city = m_weatherCity->text().trimmed();
    if (city.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Погода"),
                             QStringLiteral("Введите название города."));
        return;
    }

    m_weatherHeadline->setText(QStringLiteral("Загрузка погоды…"));
    m_weatherDetails->clear();
    m_weatherSource->setText(QStringLiteral("Выполняется HTTP-запрос"));
    m_weatherAdvice->clear();
    m_weather->requestWeather(city);
    log(QStringLiteral("[WEATHER] запрос для города %1").arg(city));
}

void MainWindow::onWeatherFromCache()
{
    if (!m_weather)
        return;

    const QString city = m_weatherCity->text().trimmed();
    WeatherData data;
    QString error;
    QDateTime savedAt;
    if (!m_weather->loadFromCache(city, &data, &error, &savedAt)) {
        QMessageBox::warning(this, QStringLiteral("Погода"), error);
        return;
    }

    onWeatherReceived(data, true);
    m_weatherSource->setText(
        QStringLiteral("Данные из кэша, сохранены %1")
            .arg(savedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm"))));
}

void MainWindow::onWeatherReceived(const WeatherData &data, bool fromCache)
{
    if (!data.valid)
        return;

    m_weatherHeadline->setText(
        QStringLiteral("%1: %2 °C").arg(data.city,
                                         QLocale().toString(data.temperature, 'f', 1)));
    m_weatherDetails->setText(
        QStringLiteral("%1\nОщущается как %2 °C · влажность %3% · давление %4 гПа · "
                       "ветер %5 м/с\nНаблюдение: %6")
            .arg(data.description,
                 QLocale().toString(data.feelsLike, 'f', 1))
            .arg(data.humidity)
            .arg(QLocale().toString(data.pressure, 'f', 1))
            .arg(QLocale().toString(data.windSpeed, 'f', 1))
            .arg(data.observedAt.toString(QStringLiteral("dd.MM.yyyy HH:mm"))));
    m_weatherSource->setText(fromCache
                                 ? QStringLiteral("Источник: кэш (сеть недоступна)")
                                 : QStringLiteral("Источник: Open-Meteo (сеть)"));
    m_weatherAdvice->setText(QStringLiteral("Подсказка: %1").arg(data.advice()));
    log(QStringLiteral("[WEATHER] %1").arg(data.summary()));
}

void MainWindow::onWeatherFailed(const QString &message)
{
    m_weatherHeadline->setText(QStringLiteral("Погода недоступна"));
    m_weatherDetails->setText(message);
    m_weatherSource->setText(QStringLiteral("Можно нажать «Из кэша», если запрос уже "
                                            "выполнялся ранее"));
    m_weatherAdvice->clear();
    qWarning() << "Ошибка погоды:" << message;
}

void MainWindow::onShareStart()
{
    if (!m_share)
        return;

    QString error;
    const QString name = m_shareNameEdit->text().trimmed().isEmpty()
                             ? QStringLiteral("Коктейли")
                             : m_shareNameEdit->text().trimmed();
    if (!m_share->start(name, quint16(m_sharePortSpin->value()), &error)) {
        QMessageBox::warning(this, QStringLiteral("Сеть"), error);
        onShareLog(QStringLiteral("[ERROR] %1").arg(error));
        return;
    }

    m_shareStartBtn->setEnabled(false);
    m_shareStopBtn->setEnabled(true);
    m_shareDiscoverBtn->setEnabled(true);
    m_shareSendTextBtn->setEnabled(true);
    m_shareSendRecipeBtn->setEnabled(true);
    onShareLog(QStringLiteral("[START] имя «%1», порт %2")
                   .arg(name)
                   .arg(m_sharePortSpin->value()));
    statusBar()->showMessage(QStringLiteral("Сетевой обмен запущен"), 3000);
}

void MainWindow::onShareStop()
{
    if (!m_share)
        return;

    m_share->stop();
    m_sharePeers->clear();
    m_peerById.clear();
    m_shareStartBtn->setEnabled(true);
    m_shareStopBtn->setEnabled(false);
    m_shareDiscoverBtn->setEnabled(false);
    m_shareSendTextBtn->setEnabled(false);
    m_shareSendRecipeBtn->setEnabled(false);
    onShareLog(QStringLiteral("[STOP] сетевой обмен остановлен"));
    statusBar()->showMessage(QStringLiteral("Сетевой обмен остановлен"), 3000);
}

void MainWindow::onShareDiscover()
{
    if (m_share && m_share->isRunning()) {
        m_share->discover();
        onShareLog(QStringLiteral("[DISCOVER] поиск соседей"));
    }
}

void MainWindow::onShareSendText()
{
    if (!m_share || !m_share->isRunning()) {
        QMessageBox::warning(this, QStringLiteral("Сеть"),
                             QStringLiteral("Сначала запустите сетевой обмен."));
        return;
    }

    const QString text = m_shareMessageEdit->text().trimmed();
    if (text.isEmpty())
        return;

    QHostAddress address;
    quint16 port = quint16(m_shareTargetPort->value());

    if (!m_shareTargetEdit->text().trimmed().isEmpty()) {
        if (!address.setAddress(m_shareTargetEdit->text().trimmed())) {
            QMessageBox::warning(this, QStringLiteral("Сеть"),
                                 QStringLiteral("Некорректный IP-адрес."));
            return;
        }
    } else if (m_sharePeers->currentItem()) {
        const QString id = m_sharePeers->currentItem()->data(Qt::UserRole).toString();
        if (m_peerById.contains(id)) {
            const Peer peer = m_peerById.value(id);
            address = peer.address;
            port = peer.port;
        }
    }

    if (address.isNull()) {
        QMessageBox::warning(this, QStringLiteral("Сеть"),
                             QStringLiteral("Выберите соседа или введите IP-адрес."));
        return;
    }

    QString error;
    const QString id = m_share->sendMessage(address, port, text, true, &error);
    if (id.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Сеть"), error);
        return;
    }

    onShareLog(QStringLiteral("[SEND] %1:%2 · %3").arg(address.toString()).arg(port).arg(text));
    m_shareMessageEdit->clear();
}

void MainWindow::onShareSendRecipe()
{
    Cocktail cocktail;
    if (!currentCocktail(&cocktail)) {
        QMessageBox::warning(this, QStringLiteral("Сеть"),
                             QStringLiteral("Выберите коктейль в списке."));
        return;
    }

    m_shareMessageEdit->setText(
        QStringLiteral("Рецепт: %1\nИнгредиенты: %2\nКрепость: %3%\nОбъём: %4 мл")
            .arg(cocktail.name, cocktail.ingredients)
            .arg(cocktail.strength)
            .arg(cocktail.volume));
    onShareSendText();
}

void MainWindow::onSharePeerFound(const QString &id, const QString &name,
                                  const QHostAddress &address, quint16 port)
{
    const bool known = m_peerById.contains(id);
    m_peerById.insert(id, Peer{name, address, port});

    if (!known) {
        auto *item = new QListWidgetItem(
            QStringLiteral("%1 — %2:%3").arg(name, address.toString()).arg(port),
            m_sharePeers);
        item->setData(Qt::UserRole, id);
        onShareLog(QStringLiteral("[PEER] обнаружен %1 (%2:%3)")
                       .arg(name, address.toString())
                       .arg(port));
    }

    if (m_shareTargetEdit->text().trimmed().isEmpty()) {
        m_shareTargetEdit->setText(address.toString());
        m_shareTargetPort->setValue(port);
    }
}

void MainWindow::onSharePeerLeft(const QString &id, const QString &name)
{
    m_peerById.remove(id);
    for (int i = 0; i < m_sharePeers->count(); ++i) {
        if (m_sharePeers->item(i)->data(Qt::UserRole).toString() == id) {
            delete m_sharePeers->takeItem(i);
            break;
        }
    }
    onShareLog(QStringLiteral("[PEER] %1 вышел из сети").arg(name));
}

void MainWindow::onShareMessageReceived(const QString &fromName, const QString &text,
                                        const QHostAddress &sender, quint16 senderPort,
                                        const QString &messageId)
{
    Q_UNUSED(messageId)
    onShareLog(QStringLiteral("[RECV] %1 (%2:%3): %4")
                   .arg(fromName, sender.toString())
                   .arg(senderPort)
                   .arg(text));
    showToast(QStringLiteral("Сообщение от %1").arg(fromName));
}

void MainWindow::onShareDeliveryConfirmed(const QString &messageId)
{
    onShareLog(QStringLiteral("[ACK] доставлено, код %1").arg(messageId.left(8)));
}

void MainWindow::onShareLog(const QString &line)
{
    if (m_shareLog)
        m_shareLog->appendPlainText(line);
    log(line);
}

void MainWindow::showPlatformInfo()
{
    const QString text =
        QStringLiteral("Платформа: %1\n\n%2\n\n%3\n\n%4")
            .arg(PlatformServices::platformName(),
                 PlatformServices::pathReport(),
                 PlatformServices::encodingReport(),
                 PlatformServices::hotkeyHint());
    QMessageBox::information(this, QStringLiteral("Сведения о платформе"), text);
}

void MainWindow::hideToTray()
{
    if (m_services && m_services->trayAvailable()) {
        hide();
        m_services->notify(QStringLiteral("CocktailCollection"),
                           QStringLiteral("Окно свёрнуто в трей"));
        return;
    }

    statusBar()->showMessage(QStringLiteral("Системный трей недоступен"), 3000);
}

void MainWindow::onTrayShow()
{
    showNormal();
    raise();
    activateWindow();
}

void MainWindow::onTrayQuit()
{
    m_forceQuit = true;
    close();
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this, QStringLiteral("О программе"),
        QStringLiteral("<h2>Сквозной проект</h2>"
                       "<p><b>Тема:</b> Коллекция рецептов коктейлей (Вариант 15)</p>"
                       "<p><b>Студент:</b> Филатов Вячеслав Викторович</p>"
                       "<p>Интегрированы ЛР2–ЛР17: Model-View, делегат, QPainter, "
                       "анимации, QThread, файлы JSON/CSV/XML, SQLite, UDP-обмен, "
                       "HTTP-погода, журналирование, CMake и кроссплатформенный трей.</p>"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_forceQuit) {
        const QString question =
            m_importing
                ? QStringLiteral("Импорт ещё идёт. Отменить его и выйти?")
                : QStringLiteral("Завершить работу с коллекцией?");
        if (QMessageBox::question(this, QStringLiteral("Выход"), question)
            != QMessageBox::Yes) {
            event->ignore();
            return;
        }
    }

    if (m_importing)
        onCancelImport();

    if (m_share)
        m_share->stop();

    if (m_sqlModel && m_sqlModel->isDirty())
        m_sqlModel->revertAll();

    shutdownImportThread();
    event->accept();
}
