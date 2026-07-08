#include "CodeEditor.h"

#include "CodePlainTextEdit.h"
#include "CompletionEngine.h"
#include "EditorPage.h"
#include "SettingsManager.h"
#include "UiStrings.h"
#include "WorkspaceManager.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStringListModel>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

CodeEditor::CodeEditor(QWidget *parent)
    : QWidget(parent)
{
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName(QStringLiteral("editorTabWidget"));
    m_tabWidget->setTabsClosable(true);
    m_tabWidget->setMovable(true);
    m_tabWidget->setDocumentMode(true);

    if (QTabBar *tabBar = m_tabWidget->tabBar()) {
        tabBar->setExpanding(false);
        tabBar->setUsesScrollButtons(true);
        tabBar->setElideMode(Qt::ElideRight);
        tabBar->setTabsClosable(true);
    }

    m_completionModel = new QStringListModel(CompletionEngine::defaultWordBank(), this);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_tabWidget);

    connect(m_tabWidget, &QTabWidget::tabCloseRequested,
            this, &CodeEditor::onTabCloseRequested);
    connect(m_tabWidget, &QTabWidget::currentChanged,
            this, &CodeEditor::onCurrentTabChanged);

    loadTabModeFromSettings();
    loadAutoCompleteFromSettings();
    addPage();
    retranslateUi();
}

CodePlainTextEdit *CodeEditor::editor() const
{
    EditorPage *page = currentPage();
    return page ? page->editor() : nullptr;
}

EditorPage *CodeEditor::currentPage() const
{
    return pageAt(m_tabWidget->currentIndex());
}

EditorPage *CodeEditor::pageAt(int index) const
{
    if (index < 0 || index >= m_tabWidget->count()) {
        return nullptr;
    }
    return qobject_cast<EditorPage *>(m_tabWidget->widget(index));
}

int CodeEditor::indexOfPage(EditorPage *page) const
{
    if (!page) {
        return -1;
    }
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (pageAt(i) == page) {
            return i;
        }
    }
    return -1;
}

int CodeEditor::indexOfFilePath(const QString &filePath) const
{
    if (filePath.isEmpty()) {
        return -1;
    }
    const QString normalized = QFileInfo(filePath).absoluteFilePath();
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        EditorPage *page = pageAt(i);
        if (page && !page->currentFilePath().isEmpty()
            && QFileInfo(page->currentFilePath()).absoluteFilePath() == normalized) {
            return i;
        }
    }
    return -1;
}

namespace {

QString untitledNameKey(const QString &fileName)
{
    static const QRegularExpression pattern(
        QStringLiteral("^untitled(\\d*)\\.py$"),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = pattern.match(fileName.trimmed());
    if (!match.hasMatch()) {
        return {};
    }
    return match.captured(1).isEmpty() ? QStringLiteral("plain") : match.captured(1);
}

} // namespace

QString CodeEditor::nextUntitledName() const
{
    QSet<QString> usedKeys;

    const auto markUsed = [&usedKeys](const QString &fileName) {
        const QString key = untitledNameKey(fileName);
        if (!key.isEmpty()) {
            usedKeys.insert(key);
        }
    };

    for (int i = 0; i < m_tabWidget->count(); ++i) {
        EditorPage *page = pageAt(i);
        if (!page) {
            continue;
        }
        if (page->isUntitled()) {
            markUsed(page->displayName());
        } else {
            markUsed(QFileInfo(page->currentFilePath()).fileName());
        }
    }

    WorkspaceManager::instance().load();
    const QString workspacePath = WorkspaceManager::instance().workspacePath();
    if (!workspacePath.isEmpty()) {
        const QDir workspaceDir(workspacePath);
        const QStringList existingNames = workspaceDir.entryList(
            {QStringLiteral("untitled*.py")},
            QDir::Files);
        for (const QString &name : existingNames) {
            markUsed(name);
        }
    }

    if (!usedKeys.contains(QStringLiteral("plain"))) {
        return QStringLiteral("untitled.py");
    }

    for (int index = 0; index <= usedKeys.size() + 100; ++index) {
        const QString key = QString::number(index);
        if (!usedKeys.contains(key)) {
            return QStringLiteral("untitled%1.py").arg(index);
        }
    }

    return QStringLiteral("untitled.py");
}

EditorPage *CodeEditor::addPage(const QString &untitledName)
{
    auto *page = new EditorPage(this);
    page->resetUntitled(untitledName.isEmpty() ? nextUntitledName() : untitledName);
    page->setTabMode(m_tabMode);
    page->setCompletionEnabled(m_completionEnabled);
    connectPage(page);

    const int index = m_tabWidget->addTab(page, page->displayName());
    m_tabWidget->setCurrentIndex(index);
    updateTabText(page);

    return page;
}

void CodeEditor::connectPage(EditorPage *page)
{
    connect(page, &EditorPage::tabTitleChanged, this, [this, page]() {
        updateTabText(page);
    });
    connect(page, &EditorPage::fileEncodingChanged, this, [this, page](const QString &encodingId) {
        if (page == currentPage()) {
            emit fileEncodingChanged(encodingId);
        }
    });
    connect(page, &EditorPage::cursorPositionChanged, this, [this, page]() {
        if (page == currentPage()) {
            emit cursorPositionChanged();
        }
    });
    connect(page, &EditorPage::sendToAiRequested, this, &CodeEditor::onPageSendToAi);
}

void CodeEditor::updateTabText(EditorPage *page)
{
    const int index = indexOfPage(page);
    if (index < 0) {
        return;
    }
    const QString modifiedMark = page->isModified() ? QStringLiteral(" *") : QString();
    m_tabWidget->setTabText(index, page->displayName() + modifiedMark);
    m_tabWidget->setTabToolTip(index, page->currentFilePath().isEmpty()
                                          ? page->displayName()
                                          : page->currentFilePath());
}

void CodeEditor::loadAutoCompleteFromSettings()
{
    SettingsManager::instance().load();
    setCompletionEnabled(SettingsManager::instance().autoCompleteEnabled());
}

void CodeEditor::setCompletionEnabled(bool enabled)
{
    const bool changed = m_completionEnabled != enabled;
    m_completionEnabled = enabled;

    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (EditorPage *page = pageAt(i)) {
            page->setCompletionEnabled(enabled);
        }
    }

    if (changed) {
        SettingsManager::instance().setAutoCompleteEnabled(enabled);
        emit autoCompleteEnabledChanged(enabled);
    }
}

void CodeEditor::setAutoCompleteEnabled(bool enabled)
{
    setCompletionEnabled(enabled);
}

void CodeEditor::toggleAutoComplete()
{
    setCompletionEnabled(!completionEnabled());
}

void CodeEditor::loadTabModeFromSettings()
{
    SettingsManager::instance().load();
    setTabMode(editorTabModeFromString(SettingsManager::instance().editorTabMode()));
}

void CodeEditor::setTabMode(EditorTabMode mode)
{
    const bool changed = m_tabMode != mode;
    m_tabMode = mode;

    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (EditorPage *page = pageAt(i)) {
            page->setTabMode(mode);
        }
    }

    if (changed) {
        SettingsManager::instance().setEditorTabMode(editorTabModeToString(mode));
        emit tabModeChanged(mode);
    }
}

void CodeEditor::toggleTabMode()
{
    setTabMode(m_tabMode == EditorTabMode::Indent ? EditorTabMode::Snippet : EditorTabMode::Indent);
}

void CodeEditor::retranslateUi()
{
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (EditorPage *page = pageAt(i)) {
            page->retranslateUi();
            updateTabText(page);
        }
    }
}

void CodeEditor::applyTheme()
{
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (EditorPage *page = pageAt(i)) {
            page->applyTheme();
        }
    }
}

void CodeEditor::onTabCloseRequested(int index)
{
    QWidget *parent = window();
    if (!parent) {
        parent = this;
    }
    closeTabAt(index, parent);
}

void CodeEditor::onCurrentTabChanged(int index)
{
    Q_UNUSED(index)
    EditorPage *page = currentPage();
    if (page) {
        emit fileEncodingChanged(page->fileEncoding());
        emit cursorPositionChanged();
    }
    emit currentEditorChanged();
}

void CodeEditor::onPageSendToAi(const QString &selectedCode, const QString &filePath)
{
    emit sendToAiRequested(selectedCode, filePath);
}

bool CodeEditor::closeTabAt(int index, QWidget *parent)
{
    EditorPage *page = pageAt(index);
    if (!page) {
        return true;
    }

    const int previousIndex = m_tabWidget->currentIndex();
    m_tabWidget->setCurrentIndex(index);
    if (!page->maybeSave(parent, true)) {
        m_tabWidget->setCurrentIndex(previousIndex);
        return false;
    }

    m_tabWidget->removeTab(index);
    page->deleteLater();

    if (m_tabWidget->count() == 0) {
        addPage();
    }

    return true;
}

bool CodeEditor::closeCurrentTab(QWidget *parent)
{
    return closeTabAt(m_tabWidget->currentIndex(), parent);
}

bool CodeEditor::maybeSave(QWidget *parent, bool closing)
{
    EditorPage *page = currentPage();
    return page ? page->maybeSave(parent, closing) : true;
}

bool CodeEditor::maybeSaveAll(QWidget *parent)
{
    const int previousIndex = m_tabWidget->currentIndex();
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        m_tabWidget->setCurrentIndex(i);
        if (!pageAt(i)->maybeSave(parent, true)) {
            m_tabWidget->setCurrentIndex(previousIndex);
            return false;
        }
    }
    m_tabWidget->setCurrentIndex(previousIndex);
    return true;
}

void CodeEditor::newFile()
{
    addPage();
}

bool CodeEditor::openFileInTab(const QString &filePath, const QString &encodingId)
{
    const int existing = indexOfFilePath(filePath);
    if (existing >= 0) {
        m_tabWidget->setCurrentIndex(existing);
        return true;
    }

    EditorPage *page = addPage(QFileInfo(filePath).fileName());
    if (!page->loadFile(filePath, encodingId)) {
        closeTabAt(indexOfPage(page), window());
        return false;
    }
    return true;
}

bool CodeEditor::loadFile(const QString &filePath, const QString &encodingId)
{
    EditorPage *page = currentPage();
    if (!page) {
        return false;
    }

    if (page->isUntitled() && !page->isModified() && page->editor()->toPlainText().trimmed().isEmpty()) {
        if (page->loadFile(filePath, encodingId)) {
            return true;
        }
        return false;
    }

    return openFileInTab(filePath, encodingId);
}

bool CodeEditor::reloadWithEncoding(const QString &encodingId)
{
    EditorPage *page = currentPage();
    return page ? page->reloadWithEncoding(encodingId) : false;
}

bool CodeEditor::save()
{
    EditorPage *page = currentPage();
    return page ? page->save() : false;
}

bool CodeEditor::saveAs(QWidget *parent)
{
    EditorPage *page = currentPage();
    return page ? page->saveAs(parent) : false;
}

QString CodeEditor::currentFilePath() const
{
    EditorPage *page = currentPage();
    return page ? page->currentFilePath() : QString();
}

QString CodeEditor::fileEncoding() const
{
    EditorPage *page = currentPage();
    return page ? page->fileEncoding() : QStringLiteral("UTF-8");
}

void CodeEditor::setFileEncoding(const QString &encodingId)
{
    if (EditorPage *page = currentPage()) {
        page->setFileEncoding(encodingId);
    }
}

QString CodeEditor::selectedText() const
{
    EditorPage *page = currentPage();
    return page ? page->selectedText() : QString();
}

bool CodeEditor::hasSelection() const
{
    EditorPage *page = currentPage();
    return page && page->hasSelection();
}

bool CodeEditor::isModified() const
{
    EditorPage *page = currentPage();
    return page && page->isModified();
}

bool CodeEditor::hasFilePath() const
{
    EditorPage *page = currentPage();
    return page && page->hasFilePath();
}

void CodeEditor::showFind()
{
    if (EditorPage *page = currentPage()) {
        page->showFind();
    }
}

void CodeEditor::showReplace()
{
    if (EditorPage *page = currentPage()) {
        page->showReplace();
    }
}

void CodeEditor::undo()
{
    if (EditorPage *page = currentPage()) {
        page->undo();
    }
}

void CodeEditor::redo()
{
    if (EditorPage *page = currentPage()) {
        page->redo();
    }
}

void CodeEditor::cut()
{
    if (EditorPage *page = currentPage()) {
        page->cut();
    }
}

void CodeEditor::copy()
{
    if (EditorPage *page = currentPage()) {
        page->copy();
    }
}

void CodeEditor::paste()
{
    if (EditorPage *page = currentPage()) {
        page->paste();
    }
}

void CodeEditor::captureAiSelectionContext()
{
    if (EditorPage *page = currentPage()) {
        page->captureAiSelectionContext();
    }
}

void CodeEditor::requestSendToAi()
{
    if (EditorPage *page = currentPage()) {
        page->requestSendToAi();
    }
}

void CodeEditor::applyAiSuggestion(const QString &replacementText)
{
    if (EditorPage *page = currentPage()) {
        page->applyAiSuggestion(replacementText);
    }
}

int CodeEditor::currentLineNumber() const
{
    EditorPage *page = currentPage();
    return page ? page->currentLineNumber() : 1;
}

int CodeEditor::currentColumnNumber() const
{
    EditorPage *page = currentPage();
    return page ? page->currentColumnNumber() : 1;
}

int CodeEditor::fileSizeBytes() const
{
    EditorPage *page = currentPage();
    return page ? page->fileSizeBytes() : 0;
}

QList<int> CodeEditor::breakpoints() const
{
    EditorPage *page = currentPage();
    return page ? page->breakpoints() : QList<int>{};
}

void CodeEditor::toggleBreakpointAtCurrentLine()
{
    if (EditorPage *page = currentPage()) {
        page->toggleBreakpointAtCurrentLine();
    }
}

void CodeEditor::clearBreakpoints()
{
    if (EditorPage *page = currentPage()) {
        page->clearBreakpoints();
    }
}

void CodeEditor::goToLine(int lineNumber)
{
    if (EditorPage *page = currentPage()) {
        page->goToLine(lineNumber);
    }
}

void CodeEditor::setErrorLine(int lineNumber)
{
    if (EditorPage *page = currentPage()) {
        page->setErrorLine(lineNumber);
    }
}

void CodeEditor::clearErrorLine()
{
    if (EditorPage *page = currentPage()) {
        page->clearErrorLine();
    }
}

void CodeEditor::navigateToError(const QString &filePath, int lineNumber)
{
    const int existing = indexOfFilePath(filePath);
    if (existing >= 0) {
        m_tabWidget->setCurrentIndex(existing);
    } else {
        openFileInTab(filePath);
    }

    if (EditorPage *page = currentPage()) {
        page->goToLine(lineNumber);
        page->setErrorLine(lineNumber);
    }
}

QStringList CodeEditor::openFilePaths() const
{
    QStringList paths;
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (EditorPage *page = pageAt(i)) {
            if (!page->currentFilePath().isEmpty()) {
                paths << page->currentFilePath();
            }
        }
    }
    return paths;
}

int CodeEditor::currentTabIndex() const
{
    return m_tabWidget->currentIndex();
}

void CodeEditor::restoreSession(const QStringList &filePaths, int currentIndex)
{
    while (m_tabWidget->count() > 0) {
        QWidget *widget = m_tabWidget->widget(0);
        m_tabWidget->removeTab(0);
        widget->deleteLater();
    }

    if (filePaths.isEmpty()) {
        addPage();
        return;
    }

    for (const QString &path : filePaths) {
        EditorPage *page = addPage(QFileInfo(path).fileName());
        if (!page->loadFile(path)) {
            closeTabAt(indexOfPage(page), window());
        }
    }

    if (m_tabWidget->count() == 0) {
        addPage();
    } else {
        m_tabWidget->setCurrentIndex(qBound(0, currentIndex, m_tabWidget->count() - 1));
    }
}
