#include "AiAssistantPanel.h"

#include "AiAssistantClient.h"

#include "StyleManager.h"

#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTextBrowser>
#include <QTextEdit>
#include <QVBoxLayout>

namespace {

QString escapeHtml(const QString &text)
{
    return QString(text)
        .replace(QLatin1Char('&'), QStringLiteral("&amp;"))
        .replace(QLatin1Char('<'), QStringLiteral("&lt;"))
        .replace(QLatin1Char('>'), QStringLiteral("&gt;"));
}

QString extractSectionFromRaw(const QString &text, const QString &heading)
{
    const QString marker = QStringLiteral("## %1").arg(heading);
    const int start = text.indexOf(marker, 0, Qt::CaseInsensitive);
    if (start < 0) {
        return {};
    }
    return text.mid(start + marker.size()).trimmed();
}

QString formatSectionHtml(const QString &title, const QString &body)
{
    if (body.trimmed().isEmpty()) {
        return {};
    }

    return QStringLiteral("<div class='section'><div class='section-title'>%1</div>"
                          "<pre class='section-body'>%2</pre></div>")
        .arg(escapeHtml(title), escapeHtml(body));
}

QString buildAssistantHtml(const AiAssistantResponse &response)
{
    QString html = formatSectionHtml(QStringLiteral("代码解释"), response.explanation);
    html += formatSectionHtml(QStringLiteral("优化建议"), response.suggestions);

    if (!response.diffText.isEmpty()) {
        html += formatSectionHtml(QStringLiteral("修改建议 (diff)"), response.diffText);
    } else if (response.hasModification()) {
        html += QStringLiteral("<div class='section'><div class='section-title'>修改建议</div>"
                               "<div class='section-note'>AI 提供了可应用的代码修改，请点击下方「应用修改」确认写入编辑器。</div></div>");
    } else {
        const QString modificationHint = extractSectionFromRaw(response.rawText, QStringLiteral("修改建议"));
        if (!modificationHint.isEmpty()) {
            html += formatSectionHtml(QStringLiteral("修改建议"), modificationHint);
        }
    }

    if (html.isEmpty()) {
        html = formatSectionHtml(QStringLiteral("AI 回复"), response.rawText);
    }

    return html;
}

QTextBrowser *createMessageBrowser(QWidget *parent)
{
    auto *browser = new QTextBrowser(parent);
    browser->setObjectName(QStringLiteral("aiAssistantMessage"));
    browser->setOpenExternalLinks(false);
    browser->setFrameShape(QFrame::NoFrame);
    browser->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    browser->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    browser->document()->setDocumentMargin(8);
    browser->setMinimumHeight(80);
    browser->setMaximumHeight(480);

    QPalette pal = browser->palette();
    pal.setColor(QPalette::Base, StyleManager::aiMessageBaseColor());
    pal.setColor(QPalette::Text, StyleManager::colorText());
    browser->setPalette(pal);

    return browser;
}

void fitBrowserHeight(QTextBrowser *browser)
{
    if (!browser) {
        return;
    }

    const int viewportWidth = qMax(120, browser->viewport()->width());
    browser->document()->setTextWidth(viewportWidth);
    const int height = qBound(80, int(browser->document()->size().height()) + 12, 480);
    browser->setMinimumHeight(height);
    browser->setMaximumHeight(height);
}

void removeThinkingMessage(QWidget *container)
{
    if (QLabel *thinking = container->findChild<QLabel *>(QStringLiteral("aiThinkingMessage"))) {
        thinking->deleteLater();
    }
}

} // namespace

AiAssistantPanel::AiAssistantPanel(QWidget *parent)
    : QWidget(parent)
    , m_client(new AiAssistantClient(this))
{
    setObjectName(QStringLiteral("aiAssistantPanel"));

    m_titleLabel = new QLabel(QStringLiteral("AI 助手"), this);
    m_titleLabel->setObjectName(QStringLiteral("panelTitle"));

    m_clearButton = new QPushButton(QStringLiteral("清空"), this);
    m_clearButton->setObjectName(QStringLiteral("aiClearButton"));
    m_clearButton->setToolTip(QStringLiteral("清空对话记录"));

    auto *headerRow = new QHBoxLayout();
    headerRow->setSpacing(6);
    headerRow->addWidget(m_titleLabel, 1);
    headerRow->addWidget(m_clearButton);

    m_contextLabel = new QLabel(QStringLiteral("未选中代码"), this);
    m_contextLabel->setObjectName(QStringLiteral("aiContextLabel"));
    m_contextLabel->setWordWrap(true);

    m_chatContainer = new QWidget(this);
    m_chatContainer->setObjectName(QStringLiteral("aiChatContainer"));
    m_chatLayout = new QVBoxLayout(m_chatContainer);
    m_chatLayout->setContentsMargins(8, 8, 8, 8);
    m_chatLayout->setSpacing(8);

    m_placeholderLabel = new QLabel(
        QStringLiteral("使用 Ctrl+I 或右键 Send to AI 发送选中代码。\n\n"
                       "AI 将返回：\n"
                       "· 代码解释\n"
                       "· 优化建议\n"
                       "· 可选 diff / 修改建议（需手动应用）"),
        m_chatContainer);
    m_placeholderLabel->setObjectName(QStringLiteral("aiPlaceholderLabel"));
    m_placeholderLabel->setWordWrap(true);
    m_placeholderLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_chatLayout->addWidget(m_placeholderLabel);
    m_chatLayout->addStretch();

    m_chatScroll = new QScrollArea(this);
    m_chatScroll->setObjectName(QStringLiteral("aiChatScroll"));
    m_chatScroll->setWidgetResizable(true);
    m_chatScroll->setWidget(m_chatContainer);
    m_chatScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_chatScroll->viewport()->installEventFilter(this);

    m_explainButton = new QPushButton(QStringLiteral("解释代码"), this);
    m_optimizeButton = new QPushButton(QStringLiteral("优化建议"), this);
    m_explainButton->setObjectName(QStringLiteral("aiQuickButton"));
    m_optimizeButton->setObjectName(QStringLiteral("aiQuickButton"));

    auto *quickRow = new QHBoxLayout();
    quickRow->setSpacing(6);
    quickRow->addWidget(m_explainButton);
    quickRow->addWidget(m_optimizeButton);

    m_inputEdit = new QTextEdit(this);
    m_inputEdit->setObjectName(QStringLiteral("aiInputEdit"));
    m_inputEdit->setPlaceholderText(QStringLiteral("输入问题…（Enter 发送，Shift+Enter 换行）"));
    m_inputEdit->setAcceptRichText(false);
    m_inputEdit->setLineWrapMode(QTextEdit::WidgetWidth);
    m_inputEdit->setMaximumHeight(96);
    m_inputEdit->setMinimumHeight(56);
    m_inputEdit->installEventFilter(this);

    m_sendButton = new QPushButton(QStringLiteral("发送"), this);
    m_sendButton->setObjectName(QStringLiteral("aiSendButton"));

    m_applyButton = new QPushButton(QStringLiteral("应用修改"), this);
    m_applyButton->setObjectName(QStringLiteral("aiApplyButton"));
    m_applyButton->setVisible(false);
    m_applyButton->setEnabled(false);

    auto *inputRow = new QHBoxLayout();
    inputRow->setSpacing(6);
    inputRow->addWidget(m_inputEdit, 1);
    inputRow->addWidget(m_sendButton);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);
    layout->addLayout(headerRow);
    layout->addWidget(m_contextLabel);
    layout->addWidget(m_chatScroll, 1);
    layout->addLayout(quickRow);
    layout->addLayout(inputRow);
    layout->addWidget(m_applyButton);

    connect(m_sendButton, &QPushButton::clicked, this, &AiAssistantPanel::onSendClicked);
    connect(m_clearButton, &QPushButton::clicked, this, &AiAssistantPanel::onClearChatClicked);
    connect(m_explainButton, &QPushButton::clicked, this, &AiAssistantPanel::onExplainClicked);
    connect(m_optimizeButton, &QPushButton::clicked, this, &AiAssistantPanel::onOptimizeClicked);
    connect(m_applyButton, &QPushButton::clicked, this, &AiAssistantPanel::onApplyClicked);

    connect(m_client, &AiAssistantClient::responseReady, this, &AiAssistantPanel::onResponseReady);
    connect(m_client, &AiAssistantClient::errorOccurred, this, &AiAssistantPanel::onClientError);
    connect(m_client, &AiAssistantClient::busyChanged, this, &AiAssistantPanel::onBusyChanged);
}

void AiAssistantPanel::receiveEditorContext(const QString &selectedCode, const QString &filePath)
{
    setCodeContext(selectedCode, filePath);
    m_inputEdit->setFocus();
}

void AiAssistantPanel::setCodeContext(const QString &selectedCode, const QString &filePath)
{
    m_codeContext = selectedCode;
    m_filePath = filePath;
    updateContextLabel();
}

void AiAssistantPanel::updateContextLabel()
{
    if (m_codeContext.trimmed().isEmpty()) {
        m_contextLabel->setText(
            QStringLiteral("上下文：%1（未选中代码，将基于当前文件或问题回答）")
                .arg(currentFileLabel()));
    } else {
        const int lineCount = m_codeContext.count(QLatin1Char('\n')) + 1;
        m_contextLabel->setText(
            QStringLiteral("上下文：%1 · 已选中 %2 行")
                .arg(currentFileLabel())
                .arg(lineCount));
    }
}

QString AiAssistantPanel::currentFileLabel() const
{
    if (m_filePath.isEmpty()) {
        return QStringLiteral("未命名.py");
    }
    return QFileInfo(m_filePath).fileName();
}

void AiAssistantPanel::onSendClicked()
{
    submitRequest(AiAssistantClient::RequestMode::General, m_inputEdit->toPlainText());
}

void AiAssistantPanel::onExplainClicked()
{
    submitRequest(AiAssistantClient::RequestMode::Explain);
}

void AiAssistantPanel::onOptimizeClicked()
{
    submitRequest(AiAssistantClient::RequestMode::Optimize);
}

void AiAssistantPanel::submitRequest(AiAssistantClient::RequestMode mode, const QString &userMessage)
{
    if (m_client->isBusy()) {
        return;
    }

    emit refreshContextRequested();

    const QString message = userMessage.trimmed();
    if (mode == AiAssistantClient::RequestMode::General && message.isEmpty()
        && m_codeContext.trimmed().isEmpty()) {
        appendSystemMessage(QStringLiteral("请输入问题，或先在编辑器中选中代码。"),
                            QStringLiteral("aiSystemMessage"));
        return;
    }

    if (mode == AiAssistantClient::RequestMode::General) {
        appendUserMessage(message.isEmpty() ? QStringLiteral("请分析选中的代码。") : message);
    } else if (mode == AiAssistantClient::RequestMode::Explain) {
        appendUserMessage(QStringLiteral("[解释代码]"));
    } else {
        appendUserMessage(QStringLiteral("[优化建议]"));
    }

    clearPendingModification();
    m_client->requestAssistant(message, m_codeContext, currentFileLabel(), mode);

    if (mode == AiAssistantClient::RequestMode::General) {
        m_inputEdit->clear();
    }
}

void AiAssistantPanel::onClearChatClicked()
{
    if (m_client->isBusy()) {
        return;
    }
    clearChat();
}

void AiAssistantPanel::clearChat()
{
    removeThinkingMessage(m_chatContainer);
    clearPendingModification();

    while (QLayoutItem *item = m_chatLayout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            if (widget == m_placeholderLabel) {
                delete item;
                continue;
            }
            widget->deleteLater();
        }
        delete item;
    }

    m_placeholderLabel = new QLabel(
        QStringLiteral("使用 Ctrl+I 或右键 Send to AI 发送选中代码。\n\n"
                       "AI 将返回：\n"
                       "· 代码解释\n"
                       "· 优化建议\n"
                       "· 可选 diff / 修改建议（需手动应用）"),
        m_chatContainer);
    m_placeholderLabel->setObjectName(QStringLiteral("aiPlaceholderLabel"));
    m_placeholderLabel->setWordWrap(true);
    m_placeholderLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_chatLayout->addWidget(m_placeholderLabel);
    m_chatLayout->addStretch();
}

void AiAssistantPanel::onApplyClicked()
{
    if (m_pendingReplacementCode.isEmpty()) {
        return;
    }

    emit applyModificationRequested(m_pendingReplacementCode);
    appendSystemMessage(QStringLiteral("已应用 AI 建议的代码修改。"), QStringLiteral("aiSystemMessage"));
    clearPendingModification();
}

void AiAssistantPanel::onResponseReady(const AiAssistantResponse &response)
{
    removeThinkingMessage(m_chatContainer);
    appendAssistantMessage(response);
    if (response.hasModification()) {
        setPendingModification(response.suggestedCode);
    }
}

void AiAssistantPanel::onClientError(const QString &message)
{
    removeThinkingMessage(m_chatContainer);
    appendSystemMessage(message, QStringLiteral("aiErrorMessage"));
    clearPendingModification();
}

void AiAssistantPanel::onBusyChanged(bool busy)
{
    m_sendButton->setEnabled(!busy);
    m_explainButton->setEnabled(!busy);
    m_optimizeButton->setEnabled(!busy);
    m_inputEdit->setEnabled(!busy);

    if (busy) {
        auto *label = new QLabel(QStringLiteral("AI 正在思考…"), m_chatContainer);
        label->setObjectName(QStringLiteral("aiThinkingMessage"));
        m_chatLayout->insertWidget(m_chatLayout->count() - 1, label);
        scrollToBottom();
    }
}

void AiAssistantPanel::appendUserMessage(const QString &text)
{
    if (m_placeholderLabel) {
        m_chatLayout->removeWidget(m_placeholderLabel);
        m_placeholderLabel->deleteLater();
        m_placeholderLabel = nullptr;
    }

    auto *label = new QLabel(text, m_chatContainer);
    label->setObjectName(QStringLiteral("aiUserMessage"));
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setAlignment(Qt::AlignRight | Qt::AlignTop);
    m_chatLayout->insertWidget(m_chatLayout->count() - 1, label);
    scrollToBottom();
}

void AiAssistantPanel::appendAssistantMessage(const AiAssistantResponse &response)
{
    if (m_placeholderLabel) {
        m_chatLayout->removeWidget(m_placeholderLabel);
        m_placeholderLabel->deleteLater();
        m_placeholderLabel = nullptr;
    }

    auto *browser = createMessageBrowser(m_chatContainer);
    browser->setHtml(StyleManager::aiMessageHtmlStyleSheet() + buildAssistantHtml(response));

    m_chatLayout->insertWidget(m_chatLayout->count() - 1, browser);
    fitBrowserHeight(browser);
    scrollToBottom();
}

void AiAssistantPanel::appendSystemMessage(const QString &text, const QString &styleObjectName)
{
    auto *label = new QLabel(text, m_chatContainer);
    label->setObjectName(styleObjectName);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_chatLayout->insertWidget(m_chatLayout->count() - 1, label);
    scrollToBottom();
}

void AiAssistantPanel::scrollToBottom()
{
    if (QScrollBar *bar = m_chatScroll->verticalScrollBar()) {
        bar->setValue(bar->maximum());
    }
}

void AiAssistantPanel::refitMessageBrowsers()
{
    if (!m_chatContainer) {
        return;
    }
    for (QTextBrowser *browser : m_chatContainer->findChildren<QTextBrowser *>()) {
        fitBrowserHeight(browser);
    }
}

void AiAssistantPanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    refitMessageBrowsers();
}

bool AiAssistantPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_inputEdit && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const bool enterKey = keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter;
        if (enterKey && !(keyEvent->modifiers() & Qt::ShiftModifier)) {
            onSendClicked();
            return true;
        }
    }

    if (watched == m_chatScroll->viewport()
        && (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
        refitMessageBrowsers();
    }

    return QWidget::eventFilter(watched, event);
}

void AiAssistantPanel::setPendingModification(const QString &code)
{
    m_pendingReplacementCode = code;
    m_applyButton->setVisible(true);
    m_applyButton->setEnabled(true);
}

void AiAssistantPanel::clearPendingModification()
{
    m_pendingReplacementCode.clear();
    m_applyButton->setVisible(false);
    m_applyButton->setEnabled(false);
}

void AiAssistantPanel::refreshMessageThemeStyles()
{
    if (!m_chatContainer) {
        return;
    }

    const QString styleBlock = StyleManager::aiMessageHtmlStyleSheet();
    static const QRegularExpression styleRe(QStringLiteral("<style>[\\s\\S]*?</style>"));

    const QColor baseColor = StyleManager::aiMessageBaseColor();

    for (QTextBrowser *browser : m_chatContainer->findChildren<QTextBrowser *>()) {
        QString html = browser->toHtml();
        if (styleRe.match(html).hasMatch()) {
            html.replace(styleRe, styleBlock);
        } else {
            html.prepend(styleBlock);
        }
        browser->setHtml(html);

        QPalette pal = browser->palette();
        pal.setColor(QPalette::Base, baseColor);
        pal.setColor(QPalette::Text, StyleManager::colorText());
        browser->setPalette(pal);

        fitBrowserHeight(browser);
    }
}
