#include "languages.h"

#include <QLocale>

namespace Languages {

namespace {
QLocale::Language languageOf(const QString &code)
{
    QLocale::Language lang = QLocale::codeToLanguage(code, QLocale::AnyLanguageCode);
    if (lang == QLocale::AnyLanguage) // full names like "German"
        lang = QLocale(code).language();
    return lang;
}
} // namespace

QString normalize(const QString &code)
{
    QString c = code.trimmed().toLower();
    c = c.section(QLatin1Char('-'), 0, 0).section(QLatin1Char('_'), 0, 0);
    if (c.isEmpty() || c == QLatin1String("und") || c == QLatin1String("zxx")
        || c == QLatin1String("mul") || c == QLatin1String("mis"))
        return QString();
    const QLocale::Language lang = languageOf(c);
    if (lang == QLocale::AnyLanguage || lang == QLocale::C)
        return c;
    const QString iso1 = QLocale::languageToCode(lang, QLocale::ISO639Part1);
    return iso1.isEmpty() ? QLocale::languageToCode(lang, QLocale::ISO639Part2) : iso1;
}

QString displayName(const QString &code)
{
    if (code.isEmpty())
        return QStringLiteral("Unknown");
    const QLocale::Language lang = languageOf(code);
    if (lang == QLocale::AnyLanguage || lang == QLocale::C)
        return code;
    return QLocale::languageToString(lang);
}

} // namespace Languages
