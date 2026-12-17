#include "youtube_network_service.h"
#include "youtube_upload_manager.h"
#include "test_fake_youtube_api.h"

#include <gtest/gtest.h>

#include <QEventLoop>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include <map>
#include <memory>

namespace {

struct ReplyResult {
    int status = 0;
    QByteArray body;
    QList<QPair<QByteArray, QByteArray>> headers;
};

ReplyResult runFakeRequest(const QByteArray &response,
                           const youtube_sync::HttpRequest &request,
                           QByteArray *captured = nullptr) {
    QTcpServer server;
    EXPECT_TRUE(server.listen(QHostAddress::LocalHost, 0));
    youtube_sync::YouTubeNetworkService service;
    QEventLoop loop;
    ReplyResult result;
    QByteArray incoming;
    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        auto *socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::readyRead, [&, socket]() {
            incoming += socket->readAll();
            if (captured) *captured = incoming;
            const int split = incoming.indexOf("\r\n\r\n");
            const int contentLengthAt = incoming.indexOf("Content-Length:");
            int expected = 0;
            if (contentLengthAt >= 0) {
                const int end = incoming.indexOf("\r\n", contentLengthAt);
                expected = incoming.mid(contentLengthAt + 15,
                    end - contentLengthAt - 15).trimmed().toInt();
            }
            if (split >= 0 && incoming.size() - split - 4 >= expected) {
                socket->write(response);
                socket->disconnectFromHost();
            }
        });
    });
    QObject::connect(&service,
        &youtube_sync::YouTubeNetworkService::responseReady,
        [&](const int status, const QByteArray body,
            const QList<QPair<QByteArray, QByteArray>> headers) {
        result = {status, body, headers};
        loop.quit();
    });
    QObject::connect(&service,
        &youtube_sync::YouTubeNetworkService::networkFailed,
        [&](const QString &, const QString &) { loop.quit(); });
    auto local = request;
    local.url = QStringLiteral("http://127.0.0.1:%1/test")
        .arg(server.serverPort()).toStdString();
    service.execute(local);
    QTimer::singleShot(3000, &loop, &QEventLoop::quit);
    loop.exec();
    return result;
}

} // namespace

TEST(YouTubeNetworkFakeHttp, PlaylistStylePostUsesInjectedEndpoint) {
    QByteArray captured;
    youtube_sync::HttpRequest request{
        "POST", "ignored", {{"Content-Type", "application/json"}},
        "{\"snippet\":{\"title\":\"Set\"}}"};
    const auto result = runFakeRequest(
        "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 17\r\nConnection: close\r\n\r\n{\"id\":\"playlist\"}",
        request, &captured);
    EXPECT_EQ(result.status, 200);
    EXPECT_EQ(result.body, "{\"id\":\"playlist\"}");
    EXPECT_TRUE(captured.startsWith("POST /test HTTP/1.1"));
    EXPECT_TRUE(captured.contains("\"title\":\"Set\""));
}

TEST(YouTubeNetworkFakeHttp, Preserves308RangeForResumableDecision) {
    youtube_sync::HttpRequest request{
        "PUT", "ignored",
        {{"Content-Type", "video/*"},
         {"Content-Range", "bytes 0-524287/1000000"}},
        std::string(524288, 'V')};
    const auto result = runFakeRequest(
        "HTTP/1.1 308 Resume Incomplete\r\nRange: bytes=0-524287\r\nContent-Length: 0\r\nConnection: close\r\n\r\n",
        request);
    EXPECT_EQ(result.status, 308);
    QByteArray range;
    for (const auto &header : result.headers)
        if (header.first.compare("Range", Qt::CaseInsensitive) == 0)
            range = header.second;
    EXPECT_EQ(range, "bytes=0-524287");
    const auto decision = youtube_sync::decide_upload_response(
        result.status, range.toStdString(), result.body.toStdString());
    EXPECT_EQ(decision.action,
        youtube_sync::UploadResponseDecision::Action::NextChunk);
    EXPECT_EQ(decision.next_offset, 524288u);
}

TEST(YouTubeNetworkFakeHttp, GuiUploadSessionConsumesAlreadyBufferedRequest) {
    // A readyRead signal is not replayed when the handler is connected later.
    // Attach only once bytes arrive, forcing data to precede the normal handler.
    FakeYouTubeApi server(nullptr, true);
    ASSERT_TRUE(server.start());
    youtube_sync::YouTubeNetworkService service;
    QEventLoop loop;
    int status = 0;
    QByteArray location;
    QObject::connect(&service,
        &youtube_sync::YouTubeNetworkService::responseReady,
        [&](int code, const QByteArray &, const QList<QPair<QByteArray, QByteArray>> &headers) {
            status = code;
            for (const auto &header : headers)
                if (header.first.compare("Location", Qt::CaseInsensitive) == 0)
                    location = header.second;
            loop.quit();
        });
    QObject::connect(&service, &youtube_sync::YouTubeNetworkService::networkFailed,
        [&](const QString &, const QString &) { loop.quit(); });
    service.execute({"POST", server.uploadBase().toStdString() +
        "/videos?uploadType=resumable&part=snippet,status",
        {{"Authorization", "Bearer gui-e2e-access"},
         {"Content-Type", "application/json"}}, "{}"});
    QTimer::singleShot(2000, &loop, &QEventLoop::quit);
    loop.exec();
    ASSERT_GT(server.bufferedConnections(), 0);
    EXPECT_EQ(status, 200);
    EXPECT_TRUE(location.startsWith("http://127.0.0.1:"));
    EXPECT_TRUE(location.endsWith("/session/1"));
}

TEST(YouTubeNetworkFakeHttp, ResponsesCarryTheIdOfTheirRequest) {
    // Two requests in flight at once: each response must be reported with
    // the ID execute() returned for it, so the GUI can drop answers to
    // requests it no longer waits for.
    QTcpServer server;
    ASSERT_TRUE(server.listen(QHostAddress::LocalHost, 0));
    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        while (auto *socket = server.nextPendingConnection()) {
            auto buffer = std::make_shared<QByteArray>();
            QObject::connect(socket, &QTcpSocket::readyRead, [socket, buffer]() {
                buffer->append(socket->readAll());
                if (!buffer->contains("\r\n\r\n")) return;
                const QByteArray name = buffer->contains("/first") ? "first" : "second";
                socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: " +
                              QByteArray::number(name.size()) + "\r\nConnection: close\r\n\r\n" + name);
                socket->disconnectFromHost();
            });
        }
    });
    youtube_sync::YouTubeNetworkService service;
    std::map<quint64, QByteArray> seen;
    QEventLoop loop;
    QObject::connect(&service, &youtube_sync::YouTubeNetworkService::responseReady,
        [&](int, const QByteArray body, const QList<QPair<QByteArray, QByteArray>> &) {
            seen[service.currentResponseId()] = body;
            if (seen.size() == 2) loop.quit();
        });
    const auto base = QStringLiteral("http://127.0.0.1:%1/").arg(server.serverPort()).toStdString();
    const quint64 first = service.execute({"GET", base + "first", {}, {}});
    const quint64 second = service.execute({"GET", base + "second", {}, {}});
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    loop.exec();
    ASSERT_EQ(seen.size(), 2u);
    EXPECT_NE(first, second);
    EXPECT_EQ(seen[first], "first");
    EXPECT_EQ(seen[second], "second");
    EXPECT_EQ(service.currentResponseId(), 0u);
}
