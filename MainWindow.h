#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include "MonitorThread.h"
#include <QDialog>
#include <QFormLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include "KeywordSyncService.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void toggleBlocking();
    void addKeyword();
    void removeKeyword();
    void handleViolation(const QString &url);
    void changePassword();
    void onKeywordSyncSucceeded(const QStringList &remoteKeywords);
    void onKeywordSyncFailed(const QString &errorMessage);

private:
    void initUI();
    void initTray();
    void loadConfig();
    void saveConfig();
    bool checkPassword();
    void setupAutoStart();
    void initMenu();
    QString getConfigPath();
    QStringList normalizeAndDedupe(const QStringList &keywords) const;

    bool isBlockingActive;
    QString password;
    QStringList keywordsList;

    QPushButton *btnToggle;
    QListWidget *kwList;
    QLineEdit *kwInput;
    QSystemTrayIcon *trayIcon;
    MonitorThread *monitorThread;
    KeywordSyncService *keywordSyncService = nullptr;
};

#endif // MAINWINDOW_H
