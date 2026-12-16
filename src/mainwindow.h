#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QMainWindow>
#include <QModelIndex>
#include <QPointer>
#include <QString>

#include "models/cocktailmodel.h"
#include "models/cocktailrepository.h"
#include "src/weatherdata.h"

class QAction;
class QCloseEvent;
class QComboBox;
class QFileSystemModel;
class QFileSystemWatcher;
class QLabel;
class QLineEdit;
class QListWidget;
class QListView;
class QNetworkAccessManager;
class QNetworkReply;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSqlTableModel;
class QSpinBox;
class QTabWidget;
class QTableView;
class QTextEdit;
class QThread;
class QTimer;
class QTreeView;
class CocktailImportWorker;
class CocktailShare;
class HotkeyFilter;
class NotificationWidget;
class PlatformServices;
class SpinnerWidget;
class StrengthChartWidget;
class WeatherClient;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void startCsvImport(const QString &path);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onAddCocktail();
    void onDeleteCocktail();
    void onClearCollection();
    void onSave();
    void onSettings();
    void onExit();
    void onAutosave();

    void clearSelection();
    void showAbout();

    void onSearchChanged(const QString &text);
    void onChartBarClicked(int index);
    void onFindRequested();

    void onRecipeFetch();
    void onRecipeReply(QNetworkReply *reply);
    void onRecipeSelected(int tabIndex, int row);

    void onImportCsv();
    void onImportProgress(int percent);
    void onImportFinished(const QList<Cocktail> &cocktails, int skipped);
    void onImportError(const QString &message);
    void onImportCancelled();
    void onCancelImport();

    void onExportJson();
    void onImportJson();
    void onExportCsv();
    void onExportXml();
    void onImportXml();
    void onBackup();
    void onOpenDataDir();

    void onSqlSubmit();
    void onSqlRevert();
    void onFileSelectionChanged(const QModelIndex &current, const QModelIndex &previous);
    void onDataDirectoryChanged(const QString &path);

    void onWeatherRequest();
    void onWeatherFromCache();
    void onWeatherReceived(const WeatherData &data, bool fromCache);
    void onWeatherFailed(const QString &message);

    void onShareStart();
    void onShareStop();
    void onShareDiscover();
    void onShareSendText();
    void onShareSendRecipe();
    void onSharePeerFound(const QString &id, const QString &name,
                          const QHostAddress &address, quint16 port);
    void onSharePeerLeft(const QString &id, const QString &name);
    void onShareMessageReceived(const QString &fromName, const QString &text,
                                const QHostAddress &sender, quint16 senderPort,
                                const QString &messageId);
    void onShareDeliveryConfirmed(const QString &messageId);
    void onShareLog(const QString &line);

    void showPlatformInfo();
    void hideToTray();
    void onTrayShow();
    void onTrayQuit();

private:
    struct Peer
    {
        QString name;
        QHostAddress address;
        quint16 port = 0;
    };

    void setupUi();
    void setupMenu();
    void setupToolBar();
    void setupStatusBar();
    void setupAutosave();
    void setupDatabase();
    void setupImportThread();
    void setupFileTab();
    void setupWeatherTab();
    void setupShareTab();
    void setupRecipeBookTab();

    void reloadCocktails();
    void refreshRecipeBook();
    void requestRecipe(const QString &kind, const QString &query);
    void requestRecipeTranslation(const QString &query);
    void startRecipeContentTranslation(const Cocktail &cocktail);
    void requestRecipeContentTranslation();
    void showRecipeConfirmation(const Cocktail &cocktail);
    void applyFilter();
    void refreshChart();
    void refreshDbInfo();
    void refreshSqlModel(bool force = false);
    void refreshFileTree();
    bool currentCocktail(Cocktail *cocktail) const;
    void selectCocktailById(int id);
    void showToast(const QString &text);
    void setImportBusy(bool busy);
    void finishImport();
    void shutdownImportThread();
    void focusSearch();
    void log(const QString &message);

    CocktailRepository m_repository;
    QList<Cocktail> m_allCocktails;
    QList<Cocktail> m_visibleCocktails;
    bool m_dbReady = false;
    bool m_importing = false;
    bool m_forceQuit = false;

    QListView *m_listView = nullptr;
    CocktailModel *m_model = nullptr;
    QTabWidget *m_leftTabs = nullptr;
    StrengthChartWidget *m_chart = nullptr;
    StrengthChartWidget *m_dishChart = nullptr;
    QLineEdit *m_searchEdit = nullptr;

    QTabWidget *m_rightTabs = nullptr;
    QTableView *m_sqlView = nullptr;
    QSqlTableModel *m_sqlModel = nullptr;
    QLabel *m_dbInfoLabel = nullptr;
    QTreeView *m_fileTree = nullptr;
    QFileSystemModel *m_fileModel = nullptr;
    QFileSystemWatcher *m_dataWatcher = nullptr;
    QLabel *m_fileInfoLabel = nullptr;

    // Погода (ЛР13).
    WeatherClient *m_weather = nullptr;
    QLineEdit *m_weatherCity = nullptr;
    QPushButton *m_weatherFetchBtn = nullptr;
    QPushButton *m_weatherCacheBtn = nullptr;
    QLabel *m_weatherHeadline = nullptr;
    QLabel *m_weatherDetails = nullptr;
    QLabel *m_weatherSource = nullptr;
    QLabel *m_weatherAdvice = nullptr;

    // Книга рецептов: отдельные вкладки «Коктейли» и «Блюда».
    QTabWidget *m_recipeTabs = nullptr;
    QListWidget *m_cocktailRecipeList = nullptr;
    QListWidget *m_dishRecipeList = nullptr;
    QTextEdit *m_cocktailRecipeDetails = nullptr;
    QTextEdit *m_dishRecipeDetails = nullptr;
    QLineEdit *m_recipeQueryEdit = nullptr;
    QPushButton *m_recipeFetchBtn = nullptr;
    QLabel *m_recipeStatus = nullptr;
    QNetworkAccessManager *m_recipeNetwork = nullptr;
    QString m_recipePendingKind;
    bool m_recipeTranslationPhase = false;
    bool m_recipeTranslateResult = false;
    bool m_recipeContentTranslation = false;
    int m_recipeContentField = 0;
    Cocktail m_pendingRecipe;

    // Обмен по UDP (ЛР12).
    CocktailShare *m_share = nullptr;
    QLineEdit *m_shareNameEdit = nullptr;
    QSpinBox *m_sharePortSpin = nullptr;
    QPushButton *m_shareStartBtn = nullptr;
    QPushButton *m_shareStopBtn = nullptr;
    QPushButton *m_shareDiscoverBtn = nullptr;
    QListWidget *m_sharePeers = nullptr;
    QLineEdit *m_shareTargetEdit = nullptr;
    QSpinBox *m_shareTargetPort = nullptr;
    QLineEdit *m_shareMessageEdit = nullptr;
    QPushButton *m_shareSendTextBtn = nullptr;
    QPushButton *m_shareSendRecipeBtn = nullptr;
    QPlainTextEdit *m_shareLog = nullptr;
    QHash<QString, Peer> m_peerById;

    SpinnerWidget *m_spinner = nullptr;
    QProgressBar *m_progress = nullptr;
    NotificationWidget *m_toast = nullptr;
    PlatformServices *m_services = nullptr;

    QThread *m_importThread = nullptr;
    QPointer<CocktailImportWorker> m_importWorker;

    HotkeyFilter *m_hotkeyFilter = nullptr;

    QAction *m_addAction = nullptr;
    QAction *m_deleteAction = nullptr;
    QAction *m_saveAction = nullptr;
    QAction *m_clearSelectionAction = nullptr;
    QAction *m_clearAction = nullptr;
    QAction *m_importCsvAction = nullptr;
    QAction *m_exportJsonAction = nullptr;
    QAction *m_exportCsvAction = nullptr;
    QAction *m_importJsonAction = nullptr;
    QAction *m_exportXmlAction = nullptr;
    QAction *m_importXmlAction = nullptr;
    QAction *m_backupAction = nullptr;
    QAction *m_cancelImportAction = nullptr;
    QAction *m_exitAction = nullptr;
    QAction *m_findAction = nullptr;
    QList<QAction *> m_busyActions;

    QTimer *m_autosaveTimer = nullptr;
};

#endif // MAINWINDOW_H
