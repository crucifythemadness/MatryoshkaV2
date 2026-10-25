#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// AppInfo for QML (About dialog). All values are compile/run-time constants.
class BuildInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString tagline READ tagline CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString buildDate READ buildDate CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString qtRuntimeVersion READ qtRuntimeVersion CONSTANT)
    Q_PROPERTY(QString compiler READ compiler CONSTANT)
    Q_PROPERTY(QString platform READ platform CONSTANT)
    Q_PROPERTY(QString license READ license CONSTANT)

public:
    explicit BuildInfo(QObject *parent = nullptr) : QObject(parent) {}

    QString name() const;
    QString tagline() const;
    QString version() const;
    QString buildDate() const;
    QString qtVersion() const;   // "6.10.2 (built with 6.10.2)"
    QString qtRuntimeVersion() const;   // "6.10.2", for the About Qt page
    QString compiler() const;
    QString platform() const;
    QString license() const;
};
