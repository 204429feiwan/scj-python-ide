#ifndef EDITORPAGE_H
#define EDITORPAGE_H

#include <QWidget>

#include "CompletionController.h"
#include "EditorTabMode.h"

class CodePlainTextEdit;
class FindReplaceBar;
class PythonSyntaxHighlighter;
class QStringListModel;
class QTimer;

class EditorPage : public QWidget
{
    Q_OBJECT

public:
    explicit EditorPage(QWidget *parent = nullptr);

    CodePlainTextEdit *editor() const { return m_editor; }

    void showFind();
    void showReplace();
    void undo();
    void redo();
    void cut();
    void copy();
    void paste();

    void resetUntitled(const QString &untitledName);
    bool loadFile(const QString &filePath, const QString &encodingId = {});
    bool reloadWithEncoding(const QString &encodingId);
    bool save();
    bool saveAs(QWidget *parent);
    bool maybeSave(QWidget *parent, bool closing = true);

    QString currentFilePath() const { return m_filePath; }
    QString displayName() const;
    QString fileEncoding() const { return m_fileEncoding; }
    void setFileEncoding(const QString &encodingId);
    QString selectedText() const;
    bool hasSelection() const;
    bool isModified() const { return m_modified; }
    bool hasFilePath() const { return !m_filePath.isEmpty(); }
    bool isUntitled() const { return m_filePath.isEmpty(); }

    void setTabMode(EditorTabMode mode);
    void setCompletionEnabled(bool enabled);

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
    void retranslateUi();

public slots:
    void requestSendToAi();
    void applyAiSuggestion(const QString &replacementText);

signals:
    void sendToAiRequested(const QString &selectedCode, const QString &filePath);
    void fileEncodingChanged(const QString &encodingId);
    void modificationChanged(bool modified);
    void cursorPositionChanged();
    void tabTitleChanged();

private slots:
    void updateCompletionData();
    void setModified(bool modified);

private:
    void scheduleCompletionUpdate();
    void updateTabTitle();
    bool saveToPath(const QString &filePath);
    void loadDefaultEncodingFromSettings();
    void setupCompletionSystem();

    CodePlainTextEdit *m_editor = nullptr;
    FindReplaceBar *m_findBar = nullptr;
    PythonSyntaxHighlighter *m_highlighter = nullptr;
    QStringListModel *m_completionModel = nullptr;
    QTimer *m_completionUpdateTimer = nullptr;
    CompletionController m_completionController;

    QString m_filePath;
    QString m_untitledName;
    QString m_fileEncoding = QStringLiteral("UTF-8");
    bool m_modified = false;
    int m_aiContextAnchor = 0;
    int m_aiContextPosition = 0;
};

#endif // EDITORPAGE_H
