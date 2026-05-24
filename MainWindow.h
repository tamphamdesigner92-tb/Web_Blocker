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

private:
    void initUI();
    void initTray();
    void loadConfig();
    void saveConfig();
    bool checkPassword();
    void setupAutoStart();
    void initMenu();
    QString getConfigPath();

    bool isBlockingActive;
    QString password;
    QStringList keywordsList;

    QPushButton *btnToggle;
    QListWidget *kwList;
    QLineEdit *kwInput;
    QSystemTrayIcon *trayIcon;
    MonitorThread *monitorThread;
};

#endif // MAINWINDOW_H