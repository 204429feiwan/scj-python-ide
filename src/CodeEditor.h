#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QWidget>

#include "EditorTabMode.h"

class CodePlainTextEdit;
class EditorPage;
class QTabWidget;
class QStringListModel;

class CodeEditor : public QWidget
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    CodePlainTextEdit *editor() const;

    void showFind();
    void showReplace();
    void undo();
    void redo();
    void cut();
    void copy();
    void paste();

    void newFile();
    bool loadFile(const QString &filePath, const QString &encodingId = {});
    bool openFileInTab(const QString &filePath, const QString &encodingId = {});
    bool reloadWithEncoding(const QString &encodingId);
    bool save();
    bool saveAs(QWidget *parent);
    bool maybeSave(QWidget *parent, bool closing = false);
    bool maybeSaveAll(QWidget *parent);
    bool closeCurrentTab(QWidget *parent);
    bool closeTabAt(int index, QWidget *parent);

    QString currentFilePath() const;
    QString fileEncoding() const;
    void setFileEncoding(const QString &encodingId);
    QString selectedText() const;
    bool hasSelection() const;
    bool isModified() const;
    bool hasFilePath() const;

    EditorTabMode tabMode() const { return m_tabMode; }
    void setTabMode(EditorTabMode mode);
    void toggleTabMode();

    bool completionEnabled() const { return m_completionEnabled; }
    bool autoCompleteEnabled() const { return completionEnabled(); }
    void setCompletionEnabled(bool enabled);
    void setAutoCompleteEnabled(bool enabled);
    void toggleAutoComplete();

    QStringListModel *completionModel() const { return m_completionModel; }

    void captureAiSelectionContext();
    void applyTheme();
    int currentLineNumber() const;
    int currentColumnNumber() const;
    int fileSizeBytes() const;
    QList<int> breakpoints() const;
    void toggleBreakpointAtCurrentLine();
    void clearBreakpoints();
    void goToLine(int lineNumber);
    void setErrorLine(int lineNumber);
    void clearErrorLine();
    void navigateToError(const QString &filePath, int lineNumber);
    void retranslateUi();

    void restoreSession(const QStringList &filePaths, int currentIndex);
    QStringList openFilePaths() const;
    int currentTabIndex() const;

public slots:
    void requestSendToAi();
    void applyAiSuggestion(const QString &replacementText);

signals:
    void sendToAiRequested(const QString &selectedCode, const QString &filePath);
    void tabModeChanged(EditorTabMode mode);
    void autoCompleteEnabledChanged(bool enabled);
    void fileEncodingChanged(const QString &encodingId);
    void cursorPositionChanged();
    void currentEditorChanged();

private slots:
    void onTabCloseRequested(int index);
    void onCurrentTabChanged(int index);
    void onPageSendToAi(const QString &selectedCode, const QString &filePath);

private:
    EditorPage *currentPage() const;
    EditorPage *pageAt(int index) const;
    int indexOfPage(EditorPage *page) const;
    int indexOfFilePath(const QString &filePath) const;
    EditorPage *addPage(const QString &untitledName = {});
    QString nextUntitledName() const;
    void connectPage(EditorPage *page);
    void updateTabText(EditorPage *page);
    void loadTabModeFromSettings();
    void loadAutoCompleteFromSettings();

    QTabWidget *m_tabWidget = nullptr;
    QStringListModel *m_completionModel = nullptr;
    EditorTabMode m_tabMode = EditorTabMode::Indent;
    bool m_completionEnabled = true;
};

#endif // CODEEDITOR_H
