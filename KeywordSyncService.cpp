#include "KeywordSyncService.h"

#include <QDebug>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSet>
#include <QTimer>
#include <QUrl>

const char *KeywordSyncService::kKeywordsUrl =
    "https://raw.githubusercontent.com/tamphamdesigner92-tb/Web_Blocker/main/blocked_keywords.txt";

KeywordSyncService::KeywordSyncService(QObject *parent)
    : QObject(parent),
      networkManager(new QNetworkAccessManager(this)),
      timeoutTimer(new QTimer(this)) {
    timeoutTimer->setSingleShot(true);

    connect(networkManager, &QNetworkAccessManager::finished,
            this, &KeywordSyncService::onReplyFinished);
    connect(timeoutTimer, &QTimer::timeout,
            this, &KeywordSyncService::onRequestTimeout);
}

void KeywordSyncService::startSync() {
    qDebug() << "Keyword sync: starting background fetch from" << kKeywordsUrl;

    QNetworkRequest request(QUrl(QString::fromUtf8(kKeywordsUrl)));
    request.setTransferTimeout(kRequestTimeoutMs);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    networkManager->get(request);
    timeoutTimer->start(kRequestTimeoutMs);
}

void KeywordSyncService::onReplyFinished(QNetworkReply *reply) {
    timeoutTimer->stop();

    const QVariant statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    const int httpCode = statusCode.isValid() ? statusCode.toInt() : -1;

    if (reply->error() != QNetworkReply::NoError) {
        const QString errorMessage =
            QString("Keyword sync failed: %1 (HTTP %2)")
                .arg(reply->errorString())
                .arg(httpCode);
        qDebug() << errorMessage;
        emit syncFailed(errorMessage);
        reply->deleteLater();
        return;
    }

    const QByteArray payload = reply->readAll();
    const QStringList keywords = parseKeywords(payload);

    if (keywords.isEmpty()) {
        const QString errorMessage = "Keyword sync failed: remote file has no valid keywords";
        qDebug() << errorMessage;
        emit syncFailed(errorMessage);
    } else {
        qDebug() << "Keyword sync succeeded:" << keywords.size() << "keywords fetched";
        emit syncSucceeded(keywords);
    }

    reply->deleteLater();
}

void KeywordSyncService::onRequestTimeout() {
    qDebug() << "Keyword sync timeout after" << kRequestTimeoutMs << "ms";
    emit syncFailed(QString("Keyword sync timeout after %1 ms").arg(kRequestTimeoutMs));
}

QStringList KeywordSyncService::parseKeywords(const QByteArray &data) const {
    QStringList result;
    QSet<QString> seen;

    const QString content = QString::fromUtf8(data);
    const QStringList lines = content.split('\n');

    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }

        line = line.toLower();
        if (!seen.contains(line)) {
            seen.insert(line);
            result.append(line);
        }
    }

    return result;
}
