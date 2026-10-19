#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QQueue>
#include <QUrl>
#include <QUrlQuery>
#include <functional>

// Minimal asynchronous TMDB REST client.
// * Accepts either a v3 API key (sent as ?api_key=) or a v4 read access token
//   (sent as "Authorization: Bearer"); detected from the key's form.
// * At most kMaxInFlight requests at a time; HTTP 429 is retried after the
//   server's Retry-After delay.
// Base URLs are configurable for tests (fake server).
class TmdbClient : public QObject
{
    Q_OBJECT
public:
    static constexpr int kMaxInFlight = 4;

    using JsonCallback = std::function<void(const QJsonObject &json, int httpStatus, const QString &error)>;
    using DataCallback = std::function<void(const QByteArray &data, const QString &error)>;

    explicit TmdbClient(QObject *parent = nullptr);

    void setApiKey(const QString &key) { m_apiKey = key.trimmed(); }
    void setBaseUrls(const QString &apiBase, const QString &imageBase);
    QString imageBase() const { return m_imageBase; }
    static bool isBearerToken(const QString &key);

    // GET <apiBase><path>?<query>
    void get(const QString &path, const QUrlQuery &query, JsonCallback callback);
    // GET <imageBase>/<size><filePath>, e.g. size "w500", filePath "/abc.jpg"
    void download(const QString &size, const QString &filePath, DataCallback callback);
    void cancelAll();
    int pending() const { return int(m_queue.size()) + m_inFlight; }

private:
    struct Request
    {
        QUrl url;
        bool json = true;
        JsonCallback jsonCallback;
        DataCallback dataCallback;
    };

    void enqueue(Request request);
    void pump();
    void send(const Request &request);
    void finished(QNetworkReply *reply, const Request &request);
    QString errorText(QNetworkReply *reply, int status) const;

    QNetworkAccessManager m_network;
    QString m_apiKey;
    QString m_apiBase = QStringLiteral("https://api.themoviedb.org/3");
    QString m_imageBase = QStringLiteral("https://image.tmdb.org/t/p");
    QQueue<Request> m_queue;
    int m_inFlight = 0;
    quint64 m_generation = 0;   // bumped by cancelAll(): late replies are dropped
};
