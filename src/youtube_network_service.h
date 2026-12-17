#pragma once

#include "youtube_api_client.h"
#include "youtube_auth.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QTcpServer>
#include <QUrl>
#include <QUrlQuery>

namespace youtube_sync {

class YouTubeNetworkService final : public QObject {
    Q_OBJECT
public:
    explicit YouTubeNetworkService(QObject *parent = nullptr);

    // Starts the request and returns its ID. While responseReady or
    // networkFailed for it is being emitted, currentResponseId() returns that
    // ID (0 for token requests and outside those signals), so a receiver can
    // ignore a late answer to a request it no longer waits for.
    quint64 execute(const HttpRequest &request);
    [[nodiscard]] quint64 currentResponseId() const { return currentResponseId_; }
    [[nodiscard]] bool beginAuthorization(const OAuthClientConfig &config);
    void exchangeAuthorizationCode(const OAuthClientConfig &config,
                                   const OAuthCallback &callback);
    void refreshAccessToken(const OAuthClientConfig &config,
                            QString refreshToken);
    [[nodiscard]] QString redirectUri() const { return redirectUri_; }

signals:
    void responseReady(int status, QByteArray body,
                       QList<QPair<QByteArray, QByteArray>> headers);
    void networkFailed(QString userMessage, QString technicalDetail);
    void authorizationBrowserUrl(QUrl url);
    void authorizationCallbackReceived(bool accepted, QString code,
                                       QString error);
    void tokenResponseReady(QByteArray json);

private:
    void acceptCallback();
    void postForm(const QString &endpoint, const QUrlQuery &form);

    QNetworkAccessManager network_;
    QTcpServer callbackServer_;
    OAuthClientConfig authorizationConfig_;
    PkceAttempt attempt_;
    QString redirectUri_;
    quint64 nextRequestId_ = 0;
    quint64 currentResponseId_ = 0;
};

} // namespace youtube_sync
