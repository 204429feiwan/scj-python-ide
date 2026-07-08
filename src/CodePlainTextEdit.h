#ifndef CODEPLAINTEXTEDIT_H
#define CODEPLAINTEXTEDIT_H

#include <QPlainTextEdit>
#include <QSet>
#include <QList>

#include "EditorTabMode.h"

class CompletionController;
class QStringListModel;
class QListView;
class LineNumberArea;

class CodePlainTextEdit : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodePlainTextEdit(QWidget *parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent *event);
    int lineNumberAreaWidth() const;

    void setTabMode(EditorTabMode mode);
    EditorTabMode tabMode() const { return m_tabMode; }

    void setCompletionSystem(CompletionController *controller, QStringListModel *model);
    void refreshCompletionUi();
    void applyTheme();

    QList<int> breakpoints() const;
    bool hasBreakpoint(int lineNumber) const;
    void toggleBreakpoint(int lineNumber);
    void toggleBreakpointAtCurrentLine();
    void toggleBreakpointAtPosition(const QPoint &pos);
    void clearBreakpoints();
    void setBreakpointGutterToolTip(const QString &tip);

    void goToLine(int lineNumber);
    void setErrorLine(int lineNumber);
    void clearErrorLine();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

signals:
    void sendToAiTriggered();
    void breakpointsChanged();

private slots:
    void updateLineNumberAreaWidth();
    void updateLineNumberArea(const QRect &rect, int dy);
    void onCursorPositionChanged();
    void insertCompletion(const QString &completion);

private:
    void setupCompletionPopup();
    void updateCompleter();
    void hideCompletionPopup();
    void dismissCompletionPopup();
    void showCompletionPopup(const QStringList &words, const QString &prefix);
    QString completionPrefix() const;
    QRect completionRectForPrefix(int prefixLength) const;
    bool handleCompletionNavigation(QKeyEvent *event);
    bool completionActive() const;
    bool isCompletionPopupVisible() const;

    bool tryExpandSnippet();
    void insertIndentSpaces();
    int lineNumberAtPosition(const QPoint &pos) const;
    bool toggleComment();
    bool handleBracketAutoInsert(QKeyEvent *event);
    void refreshExtraSelections();

    LineNumberArea *m_lineNumberArea = nullptr;
    CompletionController *m_completionController = nullptr;
    QListView *m_completionPopup = nullptr;
    QStringListModel *m_completionModel = nullptr;
    QString m_activeCompletionPrefix;
    QSet<int> m_breakpoints;
    int m_lastHighlightBlock = -1;
    int m_errorLineNumber = -1;
    int m_lastPopupRow = 0;
    bool m_completionSuppressed = false;
    static constexpr int kCompletionVisibleRows = 10;
    EditorTabMode m_tabMode = EditorTabMode::Indent;
};

#endif // CODEPLAINTEXTEDIT_H
