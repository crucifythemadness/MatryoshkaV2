#include "tmdbclient.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

TmdbClient::TmdbClient(QObject *parent)
    : QObject(parent)
{
    m_network.setTransferTimeout(20000);
}

void TmdbClient::setBaseUrls(const QString &apiBase, const QString &imageBase)
{
    m_apiBase = apiBase;
    m_imageBase = imageBase;
}

bool TmdbClient::isBearerToken(const QString &key)
{
    // v3 keys are 32 hex characters; v4 read access tokens are long JWTs.
    return key.size() > 40 && key.count(QLatin1Char('.')) >= 2;
}

void TmdbClient::get(const QString &path, const QUrlQuery &query, JsonCallback callback)
{
    QUrlQuery q = query;
    if (!isBearerToken(m_apiKey))
        q.addQueryItem(QStringLiteral("api_key"), m_apiKey);
    QUrl url(m_apiBase + path);
    url.setQuery(q);
    enqueue({url, true, std::move(callback), {}});
}

void TmdbClient::download(const QString &size, const QString &filePath, DataCallback callback)
{
    enqueue({QUrl(m_imageBase + QLatin1Char('/') + size + filePath), false, {}, std::move(callback)});
}

void TmdbClient::cancelAll()
{
    m_queue.clear();
    ++m_generation;
}

void TmdbClient::enqueue(Request request)
{
    m_queue.enqueue(std::move(request));
    pump();
}

void TmdbClient::pump()
{
    while (m_inFlight < kMaxInFlight && !m_queue.isEmpty())
        send(m_queue.dequeue());
}

void TmdbClient::send(const Request &request)
{
    QNetworkRequest req(request.url);
    req.setRawHeader("Accept", "application/json");
    if (request.json && isBearerToken(m_apiKey))
        req.setRawHeader("Authorization", "Bearer " + m_apiKey.toUtf8());
    ++m_inFlight;
    QNetworkReply *reply = m_network.get(req);
    const quint64 generation = m_generation;
    connect(reply, &QNetworkReply::finished, this, [this, reply, request, generation]() {
        reply->deleteLater();
        --m_inFlight;
        if (generation == m_generation)
            finished(reply, request);
        pump();
    });
}

// Short, user-facing error text. Qt's errorString() contains the full URL,
// i.e. the API key: never show that (toasts end up in screenshots).
QString TmdbClient::errorText(QNetworkReply *reply, int status) const
{
    if (reply->error() == QNetworkReply::NoError)
        return QString();
    if (status >= 400)
        return tr("TMDB answered with HTTP %1").arg(status);
    QString text = reply->errorString();
    if (!m_apiKey.isEmpty())
        text.replace(m_apiKey, QStringLiteral("***"));
    return text.section(QStringLiteral(" - "), -1).trimmed(); // drop "Error transferring <url> - "
}

void TmdbClient::finished(QNetworkReply *reply, const Request &request)
{
    int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    // Over HTTP/2 (api.themoviedb.org) Qt reports a rejected key as
    // AuthenticationRequiredError without a status code.
    if (status == 0 && reply->error() == QNetworkReply::AuthenticationRequiredError)
        status = 401;
    if (status == 429) { // rate limited: retry after the requested delay
        const int seconds = qBound(1, reply->rawHeader("Retry-After").toInt(), 30);
        QTimer::singleShot(seconds * 1000, this, [this, request, gen = m_generation]() {
            if (gen == m_generation)
                enqueue(request);
        });
        return;
    }
    const QByteArray body = reply->readAll();
    const QString error = errorText(reply, status);
    if (request.json)
        request.jsonCallback(QJsonDocument::fromJson(body).object(), status, error);
    else
        request.dataCallback(error.isEmpty() ? body : QByteArray(), error);
}
