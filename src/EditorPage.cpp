#include "EditorPage.h"

#include "CodePlainTextEdit.h"
#include "CompletionEngine.h"
#include "FileEncoding.h"
#include "FindReplaceBar.h"
#include "PythonSyntaxHighlighter.h"
#include "SettingsManager.h"
#include "UiStrings.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QMessageBox>
#include <QSaveFile>
#include <QShortcut>
#include <QStringListModel>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>

EditorPage::EditorPage(QWidget *parent)
    : QWidget(parent)
{
    m_editor = new CodePlainTextEdit(this);
    m_editor->setObjectName(QStringLiteral("codePlainTextEdit"));

    const QFont monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    m_editor->setFont(monoFont);

    m_highlighter = new PythonSyntaxHighlighter(m_editor->document());
    m_findBar = new FindReplaceBar(m_editor, this);

    connect(m_editor->document(), &QTextDocument::modificationChanged,
            this, [this](bool changed) { setModified(changed); });

    connect(m_editor, &CodePlainTextEdit::sendToAiTriggered,
            this, &EditorPage::requestSendToAi);

    connect(m_editor, &CodePlainTextEdit::cursorPositionChanged,
            this, &EditorPage::cursorPositionChanged);

    auto *sendToAiShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_I), m_editor);
    sendToAiShortcut->setContext(Qt::WidgetShortcut);
    connect(sendToAiShortcut, &QShortcut::activated, this, &EditorPage::requestSendToAi);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_findBar);
    layout->addWidget(m_editor, 1);

    setupCompletionSystem();
    loadDefaultEncodingFromSettings();
    retranslateUi();
    updateTabTitle();
}

void EditorPage::loadDefaultEncodingFromSettings()
{
    SettingsManager::instance().load();
    m_fileEncoding = FileEncoding::defaultEncodingId();
}

void EditorPage::retranslateUi()
{
    m_editor->setPlaceholderText(UI("editor.placeholder"));
    m_editor->setBreakpointGutterToolTip(UI("editor.breakpoint_gutter_tip"));
    updateTabTitle();
}

void EditorPage::applyTheme()
{
    if (m_highlighter) {
        m_highlighter->applyTheme();
    }
    m_editor->applyTheme();
}

QString EditorPage::displayName() const
{
    if (m_filePath.isEmpty()) {
        return m_untitledName.isEmpty() ? UI("editor.untitled") : m_untitledName;
    }
    return QFileInfo(m_filePath).fileName();
}

int EditorPage::currentLineNumber() const
{
    return m_editor ? m_editor->textCursor().blockNumber() + 1 : 1;
}

int EditorPage::currentColumnNumber() const
{
    return m_editor ? m_editor->textCursor().columnNumber() + 1 : 1;
}

int EditorPage::fileSizeBytes() const
{
    if (!m_filePath.isEmpty()) {
        return static_cast<int>(QFileInfo(m_filePath).size());
    }
    return m_editor ? m_editor->toPlainText().toUtf8().size() : 0;
}

QList<int> EditorPage::breakpoints() const
{
    return m_editor ? m_editor->breakpoints() : QList<int>{};
}

void EditorPage::toggleBreakpointAtCurrentLine()
{
    if (m_editor) {
        m_editor->toggleBreakpointAtCurrentLine();
    }
}

void EditorPage::clearBreakpoints()
{
    if (m_editor) {
        m_editor->clearBreakpoints();
    }
}

void EditorPage::goToLine(int lineNumber)
{
    if (m_editor && lineNumber > 0) {
        m_editor->goToLine(lineNumber);
    }
}

void EditorPage::setErrorLine(int lineNumber)
{
    if (m_editor) {
        m_editor->setErrorLine(lineNumber);
    }
}

void EditorPage::clearErrorLine()
{
    if (m_editor) {
        m_editor->clearErrorLine();
    }
}

void EditorPage::setFileEncoding(const QString &encodingId)
{
    const QString normalized = encodingId.trimmed().isEmpty() ? FileEncoding::defaultEncodingId() : encodingId;
    if (m_fileEncoding == normalized) {
        return;
    }
    m_fileEncoding = normalized;
    updateTabTitle();
    emit fileEncodingChanged(m_fileEncoding);
}

void EditorPage::setupCompletionSystem()
{
    m_completionModel = new QStringListModel(CompletionEngine::defaultWordBank(), this);
    m_completionController.updateDocument(QString());
    m_editor->setCompletionSystem(&m_completionController, m_completionModel);

    m_completionUpdateTimer = new QTimer(this);
    m_completionUpdateTimer->setSingleShot(true);
    m_completionUpdateTimer->setInterval(200);
    connect(m_completionUpdateTimer, &QTimer::timeout,
            this, &EditorPage::updateCompletionData);
    connect(m_editor->document(), &QTextDocument::contentsChanged,
            this, &EditorPage::scheduleCompletionUpdate);
}

void EditorPage::scheduleCompletionUpdate()
{
    if (m_completionUpdateTimer) {
        m_completionUpdateTimer->start();
    }
}

void EditorPage::updateCompletionData()
{
    if (!m_editor) {
        return;
    }
    m_completionController.updateDocument(m_editor->toPlainText());
    m_editor->refreshCompletionUi();
}

void EditorPage::setCompletionEnabled(bool enabled)
{
    m_completionController.setEnabled(enabled);
    m_editor->refreshCompletionUi();
}

void EditorPage::setTabMode(EditorTabMode mode)
{
    m_editor->setTabMode(mode);
}

void EditorPage::showFind()
{
    m_findBar->showFind();
}

void EditorPage::showReplace()
{
    m_findBar->showReplace();
}

void EditorPage::undo()
{
    m_editor->undo();
}

void EditorPage::redo()
{
    m_editor->redo();
}

void EditorPage::cut()
{
    m_editor->cut();
}

void EditorPage::copy()
{
    m_editor->copy();
}

void EditorPage::paste()
{
    m_editor->paste();
}

QString EditorPage::selectedText() const
{
    return m_editor->textCursor().selectedText().replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
}

bool EditorPage::hasSelection() const
{
    return m_editor->textCursor().hasSelection();
}

void EditorPage::captureAiSelectionContext()
{
    const QTextCursor cursor = m_editor->textCursor();
    m_aiContextAnchor = cursor.selectionStart();
    m_aiContextPosition = cursor.selectionEnd();
}

void EditorPage::requestSendToAi()
{
    captureAiSelectionContext();
    emit sendToAiRequested(selectedText(), m_filePath);
}

void EditorPage::applyAiSuggestion(const QString &replacementText)
{
    if (replacementText.isEmpty()) {
        return;
    }

    QTextCursor cursor = m_editor->textCursor();
    if (m_aiContextAnchor != m_aiContextPosition) {
        cursor.setPosition(m_aiContextAnchor);
        cursor.setPosition(m_aiContextPosition, QTextCursor::KeepAnchor);
    } else if (!cursor.hasSelection()) {
        cursor.movePosition(QTextCursor::Start);
        cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
    }

    cursor.insertText(replacementText);
    m_editor->setTextCursor(cursor);
    m_editor->setFocus();
}

void EditorPage::resetUntitled(const QString &untitledName)
{
    m_editor->clear();
    m_editor->clearBreakpoints();
    m_editor->clearErrorLine();
    m_completionController.updateDocument(QString());
    m_filePath.clear();
    m_untitledName = untitledName;
    loadDefaultEncodingFromSettings();
    m_editor->document()->setModified(false);
    setModified(false);
    updateTabTitle();
}

bool EditorPage::loadFile(const QString &filePath, const QString &encodingId)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    const QByteArray data = file.readAll();
    const FileEncoding::DecodeResult decoded = FileEncoding::decodeBytes(data, encodingId);
    if (!decoded.ok) {
        return false;
    }

    m_editor->setPlainText(decoded.text);
    m_editor->clearBreakpoints();
    m_editor->clearErrorLine();
    m_filePath = QFileInfo(filePath).absoluteFilePath();
    m_untitledName.clear();
    setFileEncoding(decoded.encodingId);
    m_editor->document()->setModified(false);
    setModified(false);
    updateTabTitle();
    m_completionController.updateDocument(m_editor->toPlainText());
    return true;
}

bool EditorPage::reloadWithEncoding(const QString &encodingId)
{
    if (m_filePath.isEmpty()) {
        setFileEncoding(encodingId);
        return true;
    }
    return loadFile(m_filePath, encodingId);
}

bool EditorPage::save()
{
    if (m_filePath.isEmpty()) {
        return saveAs(window());
    }
    return saveToPath(m_filePath);
}

bool EditorPage::saveAs(QWidget *parent)
{
    const QString defaultName = m_filePath.isEmpty()
                                    ? (m_untitledName.isEmpty() ? QStringLiteral("untitled.py") : m_untitledName + QStringLiteral(".py"))
                                    : m_filePath;
    const QString path = QFileDialog::getSaveFileName(
        parent,
        UI("dialog.save_as"),
        defaultName,
        UI("filter.python"));

    if (path.isEmpty()) {
        return false;
    }

    QString targetPath = path;
    if (!targetPath.endsWith(QStringLiteral(".py"), Qt::CaseInsensitive)) {
        targetPath += QStringLiteral(".py");
    }

    return saveToPath(targetPath);
}

bool EditorPage::maybeSave(QWidget *parent, bool closing)
{
    if (!m_modified) {
        return true;
    }

    const auto answer = QMessageBox::warning(
        parent,
        UI("warn.unsaved"),
        (closing ? UI("warn.unsaved_close_msg") : UI("warn.unsaved_msg")).arg(displayName()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (answer == QMessageBox::Save) {
        return save();
    }
    if (answer == QMessageBox::Discard) {
        return true;
    }
    return false;
}

void EditorPage::setModified(bool modified)
{
    if (m_modified == modified) {
        return;
    }
    m_modified = modified;
    updateTabTitle();
    emit modificationChanged(modified);
}

void EditorPage::updateTabTitle()
{
    emit tabTitleChanged();
}

bool EditorPage::saveToPath(const QString &filePath)
{
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(
            window(),
            UI("error.save_failed"),
            UI("error.save_failed_msg").arg(filePath));
        return false;
    }

    bool ok = false;
    const QByteArray bytes = FileEncoding::encodeText(m_editor->toPlainText(), m_fileEncoding, &ok);
    if (!ok) {
        QMessageBox::warning(
            window(),
            UI("error.save_failed"),
            UI("error.save_failed_msg").arg(filePath));
        return false;
    }

    if (file.write(bytes) != bytes.size() || !file.commit()) {
        QMessageBox::warning(
            window(),
            UI("error.save_failed"),
            UI("error.save_failed_msg").arg(filePath));
        return false;
    }

    m_filePath = QFileInfo(filePath).absoluteFilePath();
    m_untitledName.clear();
    m_editor->document()->setModified(false);
    setModified(false);
    updateTabTitle();
    return true;
}
