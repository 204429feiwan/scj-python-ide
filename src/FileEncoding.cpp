#include "FileEncoding.h"

#include "SettingsManager.h"

#include <QStringDecoder>
#include <QStringEncoder>

namespace {

QString normalizeEncodingId(const QString &encodingId)
{
    const QString trimmed = encodingId.trimmed();
    if (trimmed.isEmpty()) {
        return FileEncoding::defaultEncodingId();
    }
    if (trimmed.compare(QStringLiteral("UTF-8"), Qt::CaseInsensitive) == 0
        || trimmed.compare(QStringLiteral("utf8"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("UTF-8");
    }
    if (trimmed.compare(QStringLiteral("UTF-8-BOM"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("UTF-8-BOM");
    }
    if (trimmed.compare(QStringLiteral("GBK"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("GBK");
    }
    if (trimmed.compare(QStringLiteral("GB18030"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("GB18030");
    }
    if (trimmed.compare(QStringLiteral("Latin-1"), Qt::CaseInsensitive) == 0
        || trimmed.compare(QStringLiteral("ISO-8859-1"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("Latin-1");
    }
    return trimmed;
}

bool looksLikeValidUtf8(const QByteArray &data)
{
    QStringDecoder decoder(QStringConverter::Utf8);
    decoder.decode(data);
    return !decoder.hasError();
}

} // namespace

QString FileEncoding::defaultEncodingId()
{
    SettingsManager::instance().load();
    return normalizeEncodingId(SettingsManager::instance().defaultFileEncoding());
}

QStringList FileEncoding::supportedEncodingIds()
{
    return {
        QStringLiteral("UTF-8"),
        QStringLiteral("UTF-8-BOM"),
        QStringLiteral("GBK"),
        QStringLiteral("GB18030"),
        QStringLiteral("Latin-1"),
    };
}

QString FileEncoding::displayName(const QString &encodingId)
{
    const QString id = normalizeEncodingId(encodingId);
    if (id == QStringLiteral("UTF-8")) {
        return QStringLiteral("UTF-8");
    }
    if (id == QStringLiteral("UTF-8-BOM")) {
        return QStringLiteral("UTF-8 with BOM");
    }
    if (id == QStringLiteral("GBK")) {
        return QStringLiteral("GBK");
    }
    if (id == QStringLiteral("GB18030")) {
        return QStringLiteral("GB18030");
    }
    if (id == QStringLiteral("Latin-1")) {
        return QStringLiteral("Latin-1");
    }
    return id;
}

std::optional<QStringConverter::Encoding> FileEncoding::converterEncoding(const QString &encodingId)
{
    const QString id = normalizeEncodingId(encodingId);
    if (id == QStringLiteral("UTF-8") || id == QStringLiteral("UTF-8-BOM")) {
        return QStringConverter::Utf8;
    }
    if (id == QStringLiteral("Latin-1")) {
        return QStringConverter::Latin1;
    }
    return std::nullopt;
}

QString FileEncoding::detectEncodingId(const QByteArray &data)
{
    if (data.startsWith("\xEF\xBB\xBF")) {
        return QStringLiteral("UTF-8-BOM");
    }
    if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
        return QStringLiteral("UTF-16");
    }
    if (looksLikeValidUtf8(data)) {
        return QStringLiteral("UTF-8");
    }
    return defaultEncodingId();
}

QString FileEncoding::decodeWithEncoding(const QByteArray &data, const QString &encodingId, bool *ok)
{
    const QString id = normalizeEncodingId(encodingId);
    bool success = false;

    if (id == QStringLiteral("UTF-8-BOM")) {
        QByteArray payload = data;
        if (payload.startsWith("\xEF\xBB\xBF")) {
            payload = payload.mid(3);
        }
        QStringDecoder decoder(QStringConverter::Utf8);
        const QString text = decoder.decode(payload);
        success = !decoder.hasError();
        if (ok) {
            *ok = success;
        }
        return success ? text : QString();
    }

    if (id == QStringLiteral("GBK") || id == QStringLiteral("GB18030")) {
        QStringDecoder decoder(QStringLiteral("GB18030"));
        const QString text = decoder.decode(data);
        success = !decoder.hasError();
        if (ok) {
            *ok = success;
        }
        return success ? text : QString();
    }

    if (const auto encoding = converterEncoding(id)) {
        QStringDecoder decoder(*encoding);
        const QString text = decoder.decode(data);
        success = !decoder.hasError();
        if (ok) {
            *ok = success;
        }
        return success ? text : QString();
    }

    if (ok) {
        *ok = false;
    }
    return {};
}

FileEncoding::DecodeResult FileEncoding::decodeBytes(const QByteArray &data, const QString &encodingId)
{
    DecodeResult result;
    if (encodingId.isEmpty()) {
        result.encodingId = detectEncodingId(data);
    } else {
        result.encodingId = normalizeEncodingId(encodingId);
    }

    bool ok = false;
    result.text = decodeWithEncoding(data, result.encodingId, &ok);
    result.ok = ok;
    return result;
}

QByteArray FileEncoding::encodeText(const QString &text, const QString &encodingId, bool *ok)
{
    const QString id = normalizeEncodingId(encodingId);
    bool success = false;

    if (id == QStringLiteral("UTF-8-BOM")) {
        QStringEncoder encoder(QStringConverter::Utf8);
        QByteArray bytes = encoder.encode(text);
        success = !encoder.hasError();
        if (success) {
            bytes.prepend("\xEF\xBB\xBF");
        }
        if (ok) {
            *ok = success;
        }
        return bytes;
    }

    if (id == QStringLiteral("GBK") || id == QStringLiteral("GB18030")) {
        QStringEncoder encoder(QStringLiteral("GB18030"));
        const QByteArray bytes = encoder.encode(text);
        success = !encoder.hasError();
        if (ok) {
            *ok = success;
        }
        return success ? bytes : QByteArray();
    }

    if (const auto encoding = converterEncoding(id)) {
        QStringEncoder encoder(*encoding);
        const QByteArray bytes = encoder.encode(text);
        success = !encoder.hasError();
        if (ok) {
            *ok = success;
        }
        return success ? bytes : QByteArray();
    }

    if (ok) {
        *ok = false;
    }
    return {};
}
