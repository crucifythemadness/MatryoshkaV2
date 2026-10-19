#pragma once

#include <QJsonObject>
#include <QString>

// Small helpers for reading/writing JSON documents. Writes are atomic
// (QSaveFile: temp file + rename), so a crash never leaves a half-written file.
namespace JsonFile {

// Returns an empty object if the file is missing or invalid; `error` (optional)
// receives a description in the invalid case.
QJsonObject readObject(const QString &path, QString *error = nullptr);

bool writeObject(const QString &path, const QJsonObject &object,
                 bool compact = false, QString *error = nullptr);

} // namespace JsonFile
