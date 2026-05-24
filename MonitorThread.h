#ifndef MONITORTHREAD_H
#define MONITORTHREAD_H

#include <QThread>
#include <QString>
#include <QStringList>
#include <QMutex>

class MonitorThread : public QThread {
    Q_OBJECT

public:
    explicit MonitorThread(QObject *parent = nullptr);
    void setKeywords(const QStringList &kw);
    void setBlockingActive(bool active);

signals:
    void violationDetected(const QString &url);

protected:
    void run() override;

private:
    QStringList keywords;
    bool isBlockingActive = true;
    QMutex mutex; // 2. THÊM BIẾN Ổ KHÓA NÀY
    
    QString getUrlOnWindows();
    bool checkIfDomainIsBlocked(const QString &url);
    void closeCurrentTab();
};

#endif // MONITORTHREAD_H