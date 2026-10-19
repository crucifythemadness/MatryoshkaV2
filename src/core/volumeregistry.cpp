#include "volumeregistry.h"

#include "jsonfile.h"

#include <QJsonArray>
#include <QSet>

QString VolumeRecord::displayName() const
{
    if (!userName.isEmpty())
        return userName;
    if (!label.isEmpty())
        return label;
    if (lastMountRoot.isEmpty())
        return id;
    // "C:/" -> "C:", "//nas/films/" -> "//nas/films", "/" stays "/"
    return lastMountRoot.size() > 1 && lastMountRoot.endsWith(QLatin1Char('/'))
               ? lastMountRoot.chopped(1) : lastMountRoot;
}

// ── Folders ──────────────────────────────────────────────────────────────

VolumeRegistry::AddResult VolumeRegistry::addFolder(const VolumeIdentity &volume,
                                                    const QString &relativePath)
{
    if (!volume.isValid() || relativePath.isNull())
        return AddResult::Invalid;
    for (const ScanFolder &f : std::as_const(m_folders)) {
        if (f.volumeId != volume.id)
            continue;
        if (VolumeId::samePath(f.relativePath, relativePath))
            return AddResult::AlreadyPresent;
        if (VolumeId::isInside(f.relativePath, relativePath))
            return AddResult::InsideExisting;
    }
    m_folders.removeIf([&](const ScanFolder &f) {
        return f.volumeId == volume.id && VolumeId::isInside(relativePath, f.relativePath);
    });
    upsertVolume(volume);
    m_folders.append({volume.id, relativePath, QDateTime::currentDateTimeUtc()});
    return AddResult::Added;
}

void VolumeRegistry::removeFolder(int index)
{
    if (index < 0 || index >= m_folders.size())
        return;
    m_folders.removeAt(index);
    pruneVolumes();
}

void VolumeRegistry::pruneVolumes()
{
    QSet<QString> used;
    for (const ScanFolder &f : std::as_const(m_folders))
        used.insert(f.volumeId);
    m_volumes.removeIf([&](const VolumeRecord &v) { return !used.contains(v.id); });
}

// ── Volumes ──────────────────────────────────────────────────────────────

const VolumeRecord *VolumeRegistry::volume(const QString &id) const
{
    for (const VolumeRecord &v : m_volumes)
        if (v.id == id)
            return &v;
    return nullptr;
}

VolumeRecord *VolumeRegistry::findVolume(const QString &id)
{
    for (VolumeRecord &v : m_volumes)
        if (v.id == id)
            return &v;
    return nullptr;
}

void VolumeRegistry::upsertVolume(const VolumeIdentity &identity)
{
    if (!findVolume(identity.id)) {
        VolumeRecord rec;
        rec.id = identity.id;
        m_volumes.append(rec);
    }
    markSeen(identity, -1, -1);
}

bool VolumeRegistry::setUserName(const QString &volumeId, const QString &name)
{
    VolumeRecord *v = findVolume(volumeId);
    if (!v || v->userName == name.trimmed())
        return false;
    v->userName = name.trimmed();
    return true;
}

bool VolumeRegistry::markSeen(const VolumeIdentity &identity, qint64 totalBytes, qint64 freeBytes)
{
    VolumeRecord *v = findVolume(identity.id);
    if (!v)
        return false;
    const bool changed = v->lastMountRoot != identity.mountRoot || v->label != identity.label
                         || v->kind != identity.kind;
    v->kind = identity.kind;
    v->label = identity.label;
    v->lastMountRoot = identity.mountRoot;
    if (!identity.fsType.isEmpty())
        v->fsType = identity.fsType;
    if (totalBytes >= 0) {
        v->totalBytes = totalBytes;
        v->freeBytes = freeBytes;
    }
    v->lastSeen = QDateTime::currentDateTimeUtc();
    return changed;
}

// ── JSON ─────────────────────────────────────────────────────────────────

QJsonObject VolumeRegistry::toJson() const
{
    QJsonArray volumes;
    for (const VolumeRecord &v : m_volumes) {
        volumes.append(QJsonObject{
            {QStringLiteral("id"), v.id},
            {QStringLiteral("kind"), VolumeId::kindName(v.kind)},
            {QStringLiteral("label"), v.label},
            {QStringLiteral("userName"), v.userName},
            {QStringLiteral("lastMountRoot"), v.lastMountRoot},
            {QStringLiteral("fsType"), v.fsType},
            {QStringLiteral("totalBytes"), double(v.totalBytes)},
            {QStringLiteral("freeBytes"), double(v.freeBytes)},
            {QStringLiteral("lastSeen"), v.lastSeen.toString(Qt::ISODate)},
        });
    }
    QJsonArray folders;
    for (const ScanFolder &f : m_folders) {
        folders.append(QJsonObject{
            {QStringLiteral("volumeId"), f.volumeId},
            {QStringLiteral("relativePath"), f.relativePath},
            {QStringLiteral("addedAt"), f.addedAt.toString(Qt::ISODate)},
        });
    }
    return {{QStringLiteral("version"), 1},
            {QStringLiteral("volumes"), volumes},
            {QStringLiteral("scanFolders"), folders}};
}

VolumeRegistry VolumeRegistry::fromJson(const QJsonObject &json)
{
    VolumeRegistry reg;
    for (const QJsonValue &value : json.value(QStringLiteral("volumes")).toArray()) {
        const QJsonObject o = value.toObject();
        VolumeRecord v;
        v.id = o.value(QStringLiteral("id")).toString();
        v.kind = VolumeId::kindFromName(o.value(QStringLiteral("kind")).toString());
        v.label = o.value(QStringLiteral("label")).toString();
        v.userName = o.value(QStringLiteral("userName")).toString();
        v.lastMountRoot = o.value(QStringLiteral("lastMountRoot")).toString();
        v.fsType = o.value(QStringLiteral("fsType")).toString();
        v.totalBytes = qint64(o.value(QStringLiteral("totalBytes")).toDouble(-1));
        v.freeBytes = qint64(o.value(QStringLiteral("freeBytes")).toDouble(-1));
        v.lastSeen = QDateTime::fromString(o.value(QStringLiteral("lastSeen")).toString(), Qt::ISODate);
        if (!v.id.isEmpty())
            reg.m_volumes.append(v);
    }
    for (const QJsonValue &value : json.value(QStringLiteral("scanFolders")).toArray()) {
        const QJsonObject o = value.toObject();
        ScanFolder f{o.value(QStringLiteral("volumeId")).toString(),
                     QString(o.value(QStringLiteral("relativePath")).toString()),
                     QDateTime::fromString(o.value(QStringLiteral("addedAt")).toString(), Qt::ISODate)};
        if (reg.volume(f.volumeId))
            reg.m_folders.append(f);
    }
    return reg;
}

bool VolumeRegistry::load(const QString &path)
{
    *this = fromJson(JsonFile::readObject(path));
    return true;
}

bool VolumeRegistry::save(const QString &path) const
{
    return JsonFile::writeObject(path, toJson());
}
