#pragma once

#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// MediaInfoLib availability for the Settings page.
class MediaInfoStatus : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString version READ version NOTIFY changed)
    Q_PROPERTY(QString loadedFrom READ loadedFrom NOTIFY changed)

public:
    explicit MediaInfoStatus(QObject *parent = nullptr) : QObject(parent) {}

    bool available() const;
    QString version() const;
    QString loadedFrom() const;

    // Tries to load the library (configured path first). Once loaded, a new
    // path takes effect after a restart.
    Q_INVOKABLE bool load(const QString &configuredPath);
    // file:// URL from a dialog -> native local path (handles UNC paths).
    Q_INVOKABLE QString localPath(const QUrl &url) const;

signals:
    void changed();
};
