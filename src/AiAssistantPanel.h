#ifndef AIASSISTANTPANEL_H
#define AIASSISTANTPANEL_H

#include "AiAssistantClient.h"

#include <QWidget>
class QLabel;
class QPushButton;
class QScrollArea;
class QTextBrowser;
class QTextEdit;
class QVBoxLayout;
class QResizeEvent;

class AiAssistantPanel : public QWidget
{
    Q_OBJECT

public:
    explicit AiAssistantPanel(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

public slots:
    void receiveEditorContext(const QString &selectedCode, const QString &filePath);
    void setCodeContext(const QString &selectedCode, const QString &filePath);
    void refreshMessageThemeStyles();

signals:
    void applyModificationRequested(const QString &replacementCode);
    void refreshContextRequested();

private slots:
    void onSendClicked();
    void onExplainClicked();
    void onOptimizeClicked();
    void onApplyClicked();
    void onClearChatClicked();
    void onResponseReady(const AiAssistantResponse &response);
    void onClientError(const QString &message);
    void onBusyChanged(bool busy);

private:
    void appendUserMessage(const QString &text);
    void appendAssistantMessage(const AiAssistantResponse &response);
    void appendSystemMessage(const QString &text, const QString &styleObjectName);
    void scrollToBottom();
    void refitMessageBrowsers();
    void clearChat();
    void setPendingModification(const QString &code);
    void clearPendingModification();
    QString currentFileLabel() const;
    void updateContextLabel();
    void submitRequest(AiAssistantClient::RequestMode mode, const QString &userMessage = {});

    AiAssistantClient *m_client = nullptr;

    QLabel *m_titleLabel = nullptr;
    QPushButton *m_clearButton = nullptr;
    QLabel *m_contextLabel = nullptr;
    QScrollArea *m_chatScroll = nullptr;
    QWidget *m_chatContainer = nullptr;
    QVBoxLayout *m_chatLayout = nullptr;
    QLabel *m_placeholderLabel = nullptr;
    QTextEdit *m_inputEdit = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_explainButton = nullptr;
    QPushButton *m_optimizeButton = nullptr;
    QPushButton *m_applyButton = nullptr;

    QString m_codeContext;
    QString m_filePath;
    QString m_pendingReplacementCode;
};

#endif // AIASSISTANTPANEL_H
