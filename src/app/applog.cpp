#include "applog.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>

namespace {

QFile *g_file = nullptr;
QMutex g_mutex;
QtMessageHandler g_previous = nullptr;

char levelChar(QtMsgType type)
{
    switch (type) {
    case QtInfoMsg: return 'I';
    case QtWarningMsg: return 'W';
    case QtCriticalMsg: return 'E';
    case QtFatalMsg: return 'F';
    default: return 'D';
    }
}

// Any thread (mpv's render thread logs too), hence the mutex.
void handler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    if (type != QtDebugMsg) {
        const QByteArray line = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")).toUtf8()
                                + " [" + levelChar(type) + "] " + msg.toUtf8() + '\n';
        QMutexLocker lock(&g_mutex);
        g_file->write(line);
        g_file->flush();
    }
    if (g_previous)
        g_previous(type, context, msg);
}

} // namespace

void AppLog::install(const QString &logDir)
{
    QDir().mkpath(logDir);
    const QString path = logDir + QStringLiteral("/matryoshka.log");
    QFile::remove(path + QStringLiteral(".old"));
    QFile::rename(path, path + QStringLiteral(".old"));
    auto *file = new QFile(path);   // lives until the process ends
    if (!file->open(QIODevice::WriteOnly | QIODevice::Text)) {
        delete file;
        return;
    }
    g_file = file;
    g_previous = qInstallMessageHandler(handler);
}
