#ifndef AIASSISTANTCLIENT_H
#define AIASSISTANTCLIENT_H

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

struct AiAssistantResponse
{
    QString explanation;
    QString suggestions;
    QString diffText;
    QString suggestedCode;
    QString rawText;
    bool hasModification() const { return !suggestedCode.isEmpty(); }
};

class AiAssistantClient : public QObject
{
    Q_OBJECT

public:
    enum class RequestMode {
        General,
        Explain,
        Optimize,
    };

    explicit AiAssistantClient(QObject *parent = nullptr);

    bool isBusy() const { return m_busy; }
    bool isConfigured() const;

    void requestAssistant(
        const QString &userMessage,
        const QString &codeContext,
        const QString &fileName,
        RequestMode mode = RequestMode::General);

signals:
    void responseReady(const AiAssistantResponse &response);
    void errorOccurred(const QString &message);
    void busyChanged(bool busy);

private:
    void setBusy(bool busy);
    void finishWithError(const QString &message);
    void onReplyFinished(QNetworkReply *reply);

    QString buildSystemPrompt() const;
    QString buildUserPrompt(
        const QString &userMessage,
        const QString &codeContext,
        const QString &fileName,
        RequestMode mode) const;

    QNetworkAccessManager *m_network = nullptr;
    bool m_busy = false;
};

#endif // AIASSISTANTCLIENT_H
