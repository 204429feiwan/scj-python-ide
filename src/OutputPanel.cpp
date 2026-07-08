#include "OutputPanel.h"

#include "ConsolePlainTextEdit.h"
#include "StyleManager.h"
#include "UiStrings.h"

#include <QDateTime>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTabWidget>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>

OutputPanel::OutputPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("outputPanel"));

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("outputTabWidget"));

    m_outputView = new ConsolePlainTextEdit(this);
    m_outputView->setObjectName(QStringLiteral("outputPlainTextEdit"));

    m_logView = new QPlainTextEdit(this);
    m_logView->setObjectName(QStringLiteral("logPlainTextEdit"));
    m_logView->setReadOnly(true);
    m_logView->document()->setMaximumBlockCount(5000);

    const QFont monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    m_outputView->setFont(monoFont);
    m_logView->setFont(monoFont);

    m_tabs->addTab(m_outputView, UI("output.tab_output"));
    m_tabs->addTab(m_logView, UI("output.tab_log"));

    m_toolBar = new QWidget(this);
    m_toolBar->setObjectName(QStringLiteral("outputToolBar"));
    m_clearOutputButton = new QPushButton(m_toolBar);
    m_clearOutputButton->setObjectName(QStringLiteral("clearOutputButton"));
    connect(m_clearOutputButton, &QPushButton::clicked, this, [this]() {
        clearOutput();
        clearLog();
    });

    auto *toolLayout = new QHBoxLayout(m_toolBar);
    toolLayout->setContentsMargins(8, 4, 8, 4);
    toolLayout->setSpacing(6);
    toolLayout->addStretch();
    toolLayout->addWidget(m_clearOutputButton);

    m_debugBar = new QWidget(this);
    m_debugBar->setObjectName(QStringLiteral("debugControlBar"));
    m_debugBar->setVisible(false);

    m_debugContinueButton = new QPushButton(m_debugBar);
    m_debugContinueButton->setObjectName(QStringLiteral("debugContinueButton"));
    m_debugStepButton = new QPushButton(m_debugBar);
    m_debugStepButton->setObjectName(QStringLiteral("debugStepButton"));
    m_debugStepIntoButton = new QPushButton(m_debugBar);
    m_debugStepIntoButton->setObjectName(QStringLiteral("debugStepIntoButton"));
    m_debugQuitButton = new QPushButton(m_debugBar);
    m_debugQuitButton->setObjectName(QStringLiteral("debugQuitButton"));

    auto *debugLayout = new QHBoxLayout(m_debugBar);
    debugLayout->setContentsMargins(8, 4, 8, 4);
    debugLayout->setSpacing(6);
    debugLayout->addWidget(m_debugContinueButton);
    debugLayout->addWidget(m_debugStepButton);
    debugLayout->addWidget(m_debugStepIntoButton);
    debugLayout->addStretch();
    debugLayout->addWidget(m_debugQuitButton);

    connect(m_debugContinueButton, &QPushButton::clicked, this, &OutputPanel::onDebugContinue);
    connect(m_debugStepButton, &QPushButton::clicked, this, &OutputPanel::onDebugStepOver);
    connect(m_debugStepIntoButton, &QPushButton::clicked, this, &OutputPanel::onDebugStepInto);
    connect(m_debugQuitButton, &QPushButton::clicked, this, &OutputPanel::onDebugQuit);
    connect(m_outputView, &ConsolePlainTextEdit::lineSubmitted, this, &OutputPanel::runInputSubmitted);

    m_flushTimer = new QTimer(this);
    m_flushTimer->setSingleShot(true);
    m_flushTimer->setInterval(50);
    connect(m_flushTimer, &QTimer::timeout, this, &OutputPanel::flushBufferedText);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_toolBar);
    layout->addWidget(m_tabs, 1);
    layout->addWidget(m_debugBar);

    retranslateUi();
}

void OutputPanel::retranslateUi()
{
    m_outputView->setPlaceholderText(UI("output.placeholder"));
    m_logView->setPlaceholderText(UI("output.log_placeholder"));
    if (m_tabs->count() >= 2) {
        m_tabs->setTabText(0, UI("output.tab_output"));
        m_tabs->setTabText(1, UI("output.tab_log"));
    }
    if (m_clearOutputButton) {
        m_clearOutputButton->setText(UI("output.clear"));
        m_clearOutputButton->setToolTip(UI("output.clear_tip"));
    }
    if (m_debugContinueButton) {
        m_debugContinueButton->setText(UI("debug.continue"));
        m_debugContinueButton->setToolTip(UI("debug.continue_tip"));
    }
    if (m_debugStepButton) {
        m_debugStepButton->setText(UI("debug.step_over"));
        m_debugStepButton->setToolTip(UI("debug.step_over_tip"));
    }
    if (m_debugStepIntoButton) {
        m_debugStepIntoButton->setText(UI("debug.step_into"));
        m_debugStepIntoButton->setToolTip(UI("debug.step_into_tip"));
    }
    if (m_debugQuitButton) {
        m_debugQuitButton->setText(UI("debug.quit"));
        m_debugQuitButton->setToolTip(UI("debug.quit_tip"));
    }
}

void OutputPanel::setRunInputEnabled(bool enabled)
{
    if (!m_outputView) {
        return;
    }

    m_outputView->setConsoleActive(enabled);
    if (enabled) {
        m_tabs->setCurrentIndex(0);
        m_outputView->setFocus();
    }
}

void OutputPanel::setDebugControlsVisible(bool visible)
{
    if (m_debugBar) {
        m_debugBar->setVisible(visible);
    }
}

void OutputPanel::focusRunInput()
{
    if (m_outputView && m_outputView->isConsoleActive()) {
        m_tabs->setCurrentIndex(0);
        m_outputView->setFocus();
    }
}

void OutputPanel::submitDebugCommand(const QString &command)
{
    if (command.trimmed().isEmpty()) {
        return;
    }
    appendOutput(command + QChar(QLatin1Char('\n')));
    emit runInputSubmitted(command);
}

void OutputPanel::onDebugContinue()
{
    submitDebugCommand(QStringLiteral("c"));
}

void OutputPanel::onDebugStepOver()
{
    submitDebugCommand(QStringLiteral("n"));
}

void OutputPanel::onDebugStepInto()
{
    submitDebugCommand(QStringLiteral("s"));
}

void OutputPanel::onDebugQuit()
{
    submitDebugCommand(QStringLiteral("q"));
}

void OutputPanel::queueProgramText(const QString &text, const QColor &color, bool isError)
{
    if (text.isEmpty()) {
        return;
    }

    if (isError) {
        m_errorBuffer += text;
    } else {
        m_outputBuffer += text;
    }

    if (!m_flushTimer->isActive()) {
        m_flushTimer->start();
    }
}

void OutputPanel::flushBufferedText()
{
    if (!m_outputBuffer.isEmpty()) {
        m_outputView->appendProgramTextBatch(m_outputBuffer, StyleManager::editorColors().outputText);
        m_outputBuffer.clear();
    }
    if (!m_errorBuffer.isEmpty()) {
        m_outputView->appendProgramTextBatch(m_errorBuffer, StyleManager::editorColors().outputError);
        m_errorBuffer.clear();
    }
    m_outputView->flushPendingText();
}

void OutputPanel::appendOutput(const QString &text)
{
    queueProgramText(text, StyleManager::editorColors().outputText, false);
}

void OutputPanel::appendError(const QString &text)
{
    queueProgramText(text, StyleManager::editorColors().outputError, true);
}

void OutputPanel::appendLog(const QString &text)
{
    const QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    appendText(m_logView, QStringLiteral("[%1] %2").arg(timestamp, text),
               StyleManager::editorColors().outputLog);
}

void OutputPanel::clearOutput()
{
    m_outputBuffer.clear();
    m_errorBuffer.clear();
    if (m_flushTimer) {
        m_flushTimer->stop();
    }
    m_outputView->clear();
}

void OutputPanel::clearLog()
{
    m_logView->clear();
}

void OutputPanel::clearForRun()
{
    clearOutput();
}

void OutputPanel::appendText(QPlainTextEdit *view, const QString &text, const QColor &color)
{
    if (!view || text.isEmpty()) {
        return;
    }

    QTextCursor cursor(view->document());
    cursor.movePosition(QTextCursor::End);

    QTextCharFormat format;
    format.setForeground(color);
    cursor.mergeCharFormat(format);
    cursor.insertText(text);

    if (QScrollBar *scrollBar = view->verticalScrollBar()) {
        scrollBar->setValue(scrollBar->maximum());
    }
}
