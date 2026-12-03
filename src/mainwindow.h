#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QMainWindow>
#include <QModelIndex>
#include <QPointer>
#include <QString>

#include "models/cocktailmodel.h"
#include "models/cocktailrepository.h"

class QAction;
class QCloseEvent;
class QFileSystemModel;
class QFileSystemWatcher;
class QLabel;
class QLineEdit;
class QListView;
class QProgressBar;
class QSqlTableModel;
class QTabWidget;
class QTableView;
class QThread;
class QTimer;
class QTreeView;
class CocktailImportWorker;
class HotkeyFilter;
class NotificationWidget;
class SpinnerWidget;
class StrengthChartWidget;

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
    void animateChart();
    void toggleTimer();
    void showAbout();

    void onSearchChanged(const QString &text);
    void onChartBarClicked(int index);
    void onFindRequested();

    void onImportCsv();
    void onImportProgress(int percent);
    void onImportFinished(const QList<Cocktail> &cocktails, int skipped);
    void onImportError(const QString &message);
    void onImportCancelled();
    void onCancelImport();

    void onExportJson();
    void onImportJson();
    void onExportCsv();
    void onBackup();
    void onOpenDataDir();

    void onSqlSubmit();
    void onSqlRevert();
    void onFileSelectionChanged(const QModelIndex &current, const QModelIndex &previous);
    void onDataDirectoryChanged(const QString &path);

private:
    void setupUi();
    void setupMenu();
    void setupToolBar();
    void setupStatusBar();
    void setupAutosave();
    void setupDatabase();
    void setupImportThread();
    void setupFileTab();

    void reloadCocktails();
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

    QListView *m_listView = nullptr;
    CocktailModel *m_model = nullptr;
    StrengthChartWidget *m_chart = nullptr;
    QTimer *m_timer = nullptr;
    QLineEdit *m_searchEdit = nullptr;

    QTabWidget *m_rightTabs = nullptr;
    QTableView *m_sqlView = nullptr;
    QSqlTableModel *m_sqlModel = nullptr;
    QLabel *m_dbInfoLabel = nullptr;
    QTreeView *m_fileTree = nullptr;
    QFileSystemModel *m_fileModel = nullptr;
    QFileSystemWatcher *m_dataWatcher = nullptr;
    QLabel *m_fileInfoLabel = nullptr;

    SpinnerWidget *m_spinner = nullptr;
    QProgressBar *m_progress = nullptr;
    NotificationWidget *m_toast = nullptr;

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
    QAction *m_backupAction = nullptr;
    QAction *m_cancelImportAction = nullptr;
    QAction *m_exitAction = nullptr;
    QAction *m_findAction = nullptr;
    QList<QAction *> m_busyActions;

    QTimer *m_autosaveTimer = nullptr;
};

#endif // MAINWINDOW_H
