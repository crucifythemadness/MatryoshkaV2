// Developer tool: renders resources/icons/matryoshka.svg into
//   resources/app.ico               (16..256 px, PNG-compressed entries)
//   resources/icons/matryoshka.png  (256 px, Linux window/desktop icon)
// Usage: matryoshka-iconbake <svg> <ico-out> <png-out>
// Build with -DMATRYOSHKA_BUILD_TOOLS=ON; the outputs are committed, so this
// only needs to run after the SVG changes.
#include <QBuffer>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QtEndian>

namespace {

QImage render(QSvgRenderer &svg, int size)
{
    QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    svg.render(&p, QRectF(0, 0, size, size));
    return img;
}

QByteArray pngBytes(const QImage &img)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    img.save(&buffer, "PNG");
    return bytes;
}

template<typename T>
void put(QByteArray &out, T value)
{
    T le = qToLittleEndian(value);
    out.append(reinterpret_cast<const char *>(&le), sizeof(T));
}

// ICONDIR + ICONDIRENTRY[n] + PNG payloads (supported since Windows Vista).
QByteArray buildIco(const QList<QByteArray> &pngs, const QList<int> &sizes)
{
    QByteArray out;
    put<quint16>(out, 0);
    put<quint16>(out, 1);
    put<quint16>(out, quint16(pngs.size()));
    quint32 offset = 6 + 16 * quint32(pngs.size());
    for (int i = 0; i < pngs.size(); ++i) {
        const quint8 dim = sizes[i] >= 256 ? 0 : quint8(sizes[i]);
        put<quint8>(out, dim);
        put<quint8>(out, dim);
        put<quint8>(out, 0);
        put<quint8>(out, 0);
        put<quint16>(out, 1);
        put<quint16>(out, 32);
        put<quint32>(out, quint32(pngs[i].size()));
        put<quint32>(out, offset);
        offset += quint32(pngs[i].size());
    }
    for (const QByteArray &png : pngs)
        out.append(png);
    return out;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    if (argc != 4) {
        qWarning("Usage: matryoshka-iconbake <svg> <ico-out> <png-out>");
        return 2;
    }
    QSvgRenderer svg(QString::fromLocal8Bit(argv[1]));
    if (!svg.isValid()) {
        qWarning("Invalid SVG");
        return 1;
    }
    const QList<int> sizes{16, 20, 24, 32, 40, 48, 64, 128, 256};
    QList<QByteArray> pngs;
    for (int size : sizes)
        pngs.append(pngBytes(render(svg, size)));

    QFile ico(QString::fromLocal8Bit(argv[2]));
    if (!ico.open(QIODevice::WriteOnly) || ico.write(buildIco(pngs, sizes)) < 0)
        return 1;
    return render(svg, 256).save(QString::fromLocal8Bit(argv[3]), "PNG") ? 0 : 1;
}
