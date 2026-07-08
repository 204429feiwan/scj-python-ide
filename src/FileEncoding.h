#ifndef FILEENCODING_H
#define FILEENCODING_H

#include <QByteArray>
#include <QString>
#include <QStringConverter>
#include <QStringList>
#include <optional>

class FileEncoding
{
public:
    static QString defaultEncodingId();
    static QStringList supportedEncodingIds();
    static QString displayName(const QString &encodingId);

    struct DecodeResult {
        QString text;
        QString encodingId;
        bool ok = false;
    };

    static DecodeResult decodeBytes(const QByteArray &data, const QString &encodingId = {});
    static QByteArray encodeText(const QString &text, const QString &encodingId, bool *ok = nullptr);

private:
    static QString detectEncodingId(const QByteArray &data);
    static QString decodeWithEncoding(const QByteArray &data, const QString &encodingId, bool *ok);
    static std::optional<QStringConverter::Encoding> converterEncoding(const QString &encodingId);
};

#endif // FILEENCODING_H
