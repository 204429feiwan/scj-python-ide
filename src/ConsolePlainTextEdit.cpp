#include "ConsolePlainTextEdit.h"

#include <QApplication>
#include <QClipboard>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QTextCharFormat>
#include <QTextCursor>

ConsolePlainTextEdit::ConsolePlainTextEdit(QWidget *parent)
    : QPlainTextEdit(parent)
{
    setReadOnly(true);
    setUndoRedoEnabled(false);
    setLineWrapMode(QPlainTextEdit::WidgetWidth);
    document()->setMaximumBlockCount(kMaxOutputBlocks);
}

void ConsolePlainTextEdit::setConsoleActive(bool active)
{
    m_consoleActive = active;
    setReadOnly(!active);

    if (active) {
        m_inputAnchor = documentEnd();
        QTextCursor cursor = textCursor();
        cursor.movePosition(QTextCursor::End);
        setTextCursor(cursor);
        setFocus();
    }
}

void ConsolePlainTextEdit::appendProgramText(const QString &text, const QColor &color)
{
    appendProgramTextBatch(text, color);
    flushPendingText();
}

void ConsolePlainTextEdit::appendProgramTextBatch(const QString &text, const QColor &color)
{
    if (text.isEmpty()) {
        return;
    }

    QTextCursor cursor(document());
    cursor.movePosition(QTextCursor::End);

    QTextCharFormat format;
    format.setForeground(color);
    cursor.mergeCharFormat(format);
    cursor.insertText(text);

    if (m_consoleActive) {
        m_inputAnchor = documentEnd();
        if (hasFocus()) {
            cursor.movePosition(QTextCursor::End);
            setTextCursor(cursor);
        }
    }

    m_scrollPending = true;
}

void ConsolePlainTextEdit::flushPendingText()
{
    if (!m_scrollPending) {
        return;
    }
    m_scrollPending = false;

    if (QScrollBar *scrollBar = verticalScrollBar()) {
        scrollBar->setValue(scrollBar->maximum());
    }
}

void ConsolePlainTextEdit::submitCurrentLine()
{
    QTextCursor cursor = textCursor();
    cursor.setPosition(m_inputAnchor);
    cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);

    QString line = cursor.selectedText();
    line.replace(QChar::ParagraphSeparator, QChar(QLatin1Char('\n')));
    const int lastNewline = line.lastIndexOf(QLatin1Char('\n'));
    if (lastNewline >= 0) {
        line = line.mid(lastNewline + 1);
    }

    cursor.movePosition(QTextCursor::End);
    cursor.insertText(QStringLiteral("\n"));
    m_inputAnchor = documentEnd();

    cursor.movePosition(QTextCursor::End);
    setTextCursor(cursor);

    emit lineSubmitted(line);

    if (QScrollBar *scrollBar = verticalScrollBar()) {
        scrollBar->setValue(scrollBar->maximum());
    }
}

void ConsolePlainTextEdit::ensureCursorInInputRegion()
{
    if (!m_consoleActive) {
        return;
    }

    QTextCursor cursor = textCursor();
    if (cursor.position() < m_inputAnchor) {
        cursor.setPosition(documentEnd());
        setTextCursor(cursor);
    }
}

int ConsolePlainTextEdit::documentEnd() const
{
    return document()->characterCount() - 1;
}

void ConsolePlainTextEdit::keyPressEvent(QKeyEvent *event)
{
    if (!m_consoleActive) {
        if (event->matches(QKeySequence::Copy) || event->matches(QKeySequence::SelectAll)) {
            QPlainTextEdit::keyPressEvent(event);
        }
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        submitCurrentLine();
        return;
    }

    if (event->key() == Qt::Key_Backspace) {
        QTextCursor cursor = textCursor();
        if (!cursor.hasSelection() && cursor.position() <= m_inputAnchor) {
            return;
        }
        if (cursor.hasSelection() && cursor.selectionStart() < m_inputAnchor) {
            cursor.setPosition(m_inputAnchor);
            cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
            setTextCursor(cursor);
        }
    }

    if (event->key() == Qt::Key_Delete) {
        QTextCursor cursor = textCursor();
        if (!cursor.hasSelection() && cursor.position() < m_inputAnchor) {
            return;
        }
    }

    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Up || event->key() == Qt::Key_Home
        || event->key() == Qt::Key_PageUp) {
        QPlainTextEdit::keyPressEvent(event);
        ensureCursorInInputRegion();
        return;
    }

    if (event->matches(QKeySequence::Paste)) {
        const QString pasteText =
            QApplication::clipboard()->text().replace(QLatin1Char('\r'), QLatin1Char('\n')).replace(
                QLatin1Char('\n'), QLatin1Char(' '));
        if (!pasteText.isEmpty()) {
            insertPlainText(pasteText);
        }
        return;
    }

    if (event->text().isEmpty() || event->matches(QKeySequence::Copy) || event->matches(QKeySequence::Cut)) {
        QPlainTextEdit::keyPressEvent(event);
        ensureCursorInInputRegion();
        return;
    }

    ensureCursorInInputRegion();
    QPlainTextEdit::keyPressEvent(event);
    ensureCursorInInputRegion();
}

void ConsolePlainTextEdit::mousePressEvent(QMouseEvent *event)
{
    QPlainTextEdit::mousePressEvent(event);
    if (m_consoleActive && event->button() == Qt::LeftButton) {
        ensureCursorInInputRegion();
    }
}
