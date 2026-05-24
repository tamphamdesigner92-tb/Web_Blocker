#ifndef KEYWORDSYNCSERVICE_H
#define KEYWORDSYNCSERVICE_H

#include <QObject>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

class KeywordSyncService : public QObject {
    Q_OBJECT

public:
    explicit KeywordSyncService(QObject *parent = nullptr);
    void startSync();

signals:
    void syncSucceeded(const QStringList &keywords);
    void syncFailed(const QString &errorMessage);

private slots:
    void onReplyFinished(QNetworkReply *reply);
    void onRequestTimeout();

private:
    QStringList parseKeywords(const QByteArray &data) const;

    QNetworkAccessManager *networkManager;
    QTimer *timeoutTimer;

    static const char *kKeywordsUrl;
    static constexpr int kRequestTimeoutMs = 10000;
};

#endif // KEYWORDSYNCSERVICE_H
