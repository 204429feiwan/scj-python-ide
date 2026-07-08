#include "AiAssistantClient.h"

#include "SettingsManager.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>

namespace {

QString extractSection(const QString &text, const QString &heading)
{
    const QString marker = QStringLiteral("## %1").arg(heading);
    const int start = text.indexOf(marker, 0, Qt::CaseInsensitive);
    if (start < 0) {
        return {};
    }

    const int contentStart = start + marker.size();
    const QRegularExpression nextHeading(QStringLiteral("^##\\s+"), QRegularExpression::MultilineOption);
    const int next = text.indexOf(nextHeading, contentStart);
    const QString section = next < 0
                                ? text.mid(contentStart).trimmed()
                                : text.mid(contentStart, next - contentStart).trimmed();
    return section;
}

QString extractFencedBlock(const QString &text, const QString &language)
{
    const QString pattern = QStringLiteral("```%1\\s*\\r?\\n([\\s\\S]*?)```").arg(language);
    const QRegularExpression regex(pattern, QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = regex.match(text);
    if (!match.hasMatch()) {
        return {};
    }
    return match.captured(1).trimmed();
}

AiAssistantResponse parseAssistantResponse(const QString &rawText)
{
    AiAssistantResponse response;
    response.rawText = rawText.trimmed();
    response.explanation = extractSection(rawText, QStringLiteral("代码解释"));
    response.suggestions = extractSection(rawText, QStringLiteral("优化建议"));

    const QString modificationSection = extractSection(rawText, QStringLiteral("修改建议"));
    if (!modificationSection.isEmpty()) {
        response.diffText = extractFencedBlock(modificationSection, QStringLiteral("diff"));
        response.suggestedCode = extractFencedBlock(modificationSection, QStringLiteral("python"));
        if (response.suggestedCode.isEmpty()) {
            response.suggestedCode = extractFencedBlock(modificationSection, QString());
        }
    }

    if (response.suggestedCode.isEmpty()) {
        response.suggestedCode = extractFencedBlock(rawText, QStringLiteral("python"));
    }

    if (response.explanation.isEmpty() && response.suggestions.isEmpty()
        && modificationSection.isEmpty()) {
        response.explanation = response.rawText;
    }

    return response;
}

} // namespace

AiAssistantClient::AiAssistantClient(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

bool AiAssistantClient::isConfigured() const
{
    SettingsManager::instance().load();
    return !SettingsManager::instance().aiApiKey().isEmpty();
}

void AiAssistantClient::requestAssistant(
    const QString &userMessage,
    const QString &codeContext,
    const QString &fileName,
    RequestMode mode)
{
    if (m_busy) {
        return;
    }

    SettingsManager::instance().load();
    const QString apiKey = SettingsManager::instance().aiApiKey();
    if (apiKey.isEmpty()) {
        emit errorOccurred(
            QStringLiteral("未配置 AI API Key。\n\n"
                           "请通过菜单「工具 → 设置…」填写 API Key，\n"
                           "或编辑配置文件：\n%1\n\n"
                           "示例：\n"
                           "[ai]\n"
                           "apiKey=你的密钥\n"
                           "baseUrl=https://api.deepseek.com\n"
                           "model=deepseek-chat")
                .arg(SettingsManager::settingsFilePath()));
        return;
    }

    const QString baseUrl = SettingsManager::instance().aiBaseUrl();
    const QUrl url(baseUrl.endsWith(QLatin1Char('/'))
                       ? baseUrl + QStringLiteral("v1/chat/completions")
                       : baseUrl + QStringLiteral("/v1/chat/completions"));

    QJsonObject body;
    body.insert(QStringLiteral("model"), SettingsManager::instance().aiModel());
    body.insert(QStringLiteral("temperature"), 0.2);

    QJsonArray messages;
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("system")},
        {QStringLiteral("content"), buildSystemPrompt()},
    });
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("user")},
        {QStringLiteral("content"),
         buildUserPrompt(userMessage, codeContext, fileName, mode)},
    });
    body.insert(QStringLiteral("messages"), messages);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", QByteArray("Bearer ") + apiKey.toUtf8());

    setBusy(true);
    QNetworkReply *reply = m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
    });
}

QString AiAssistantClient::buildSystemPrompt() const
{
    return QStringLiteral(
        "你是 SCJ Python IDE 的 AI 编程助手，面向初学者。\n"
        "请始终使用简体中文回答，并严格按以下 Markdown 结构输出：\n\n"
        "## 代码解释\n"
        "（解释选中或相关代码的作用）\n\n"
        "## 优化建议\n"
        "（列出可改进之处，条目清晰）\n\n"
        "## 修改建议\n"
        "（可选；若需要改代码，提供 unified diff 与完整替换代码）\n"
        "```diff\n"
        "... diff ...\n"
        "```\n"
        "```python\n"
        "... 完整替换后的代码 ...\n"
        "```\n\n"
        "若无需修改代码，可省略「修改建议」章节或说明“无需修改”。");
}

QString AiAssistantClient::buildUserPrompt(
    const QString &userMessage,
    const QString &codeContext,
    const QString &fileName,
    RequestMode mode) const
{
    QString prompt;
    switch (mode) {
    case RequestMode::Explain:
        prompt = QStringLiteral("请解释以下 Python 代码。");
        break;
    case RequestMode::Optimize:
        prompt = QStringLiteral("请分析以下 Python 代码并给出优化建议；如有必要，给出 diff 与完整修改后代码。");
        break;
    case RequestMode::General:
    default:
        prompt = userMessage.trimmed();
        if (prompt.isEmpty()) {
            prompt = QStringLiteral("请分析以下 Python 代码。");
        }
        break;
    }

    if (!fileName.isEmpty()) {
        prompt += QStringLiteral("\n\n文件：%1").arg(fileName);
    }

    if (!codeContext.trimmed().isEmpty()) {
        prompt += QStringLiteral("\n\n```python\n") + codeContext.trimmed()
                  + QStringLiteral("\n```");
    }

    return prompt;
}

void AiAssistantClient::onReplyFinished(QNetworkReply *reply)
{
    reply->deleteLater();
    setBusy(false);

    if (reply->error() != QNetworkReply::NoError) {
        const QByteArray body = reply->readAll();
        finishWithError(
            QStringLiteral("AI 请求失败：%1\n%2")
                .arg(reply->errorString(),
                     QString::fromUtf8(body.left(500))));
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
    const QJsonObject root = document.object();
    const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
    if (choices.isEmpty()) {
        finishWithError(QStringLiteral("AI 返回为空。"));
        return;
    }

    const QJsonObject message = choices.first().toObject().value(QStringLiteral("message")).toObject();
    const QString content = message.value(QStringLiteral("content")).toString();
    if (content.trimmed().isEmpty()) {
        finishWithError(QStringLiteral("AI 未返回有效内容。"));
        return;
    }

    emit responseReady(parseAssistantResponse(content));
}

void AiAssistantClient::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged(busy);
}

void AiAssistantClient::finishWithError(const QString &message)
{
    emit errorOccurred(message);
}
