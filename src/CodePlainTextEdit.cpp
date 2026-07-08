#include "CodePlainTextEdit.h"

#include "StyleManager.h"
#include "CompletionController.h"
#include "LineNumberArea.h"

#include <QAbstractItemView>
#include <QFrame>
#include <QKeyEvent>
#include <QListView>
#include <QMenu>
#include <QScrollBar>
#include <QPainter>
#include <QPaintEvent>
#include <QContextMenuEvent>
#include <QEvent>
#include <QResizeEvent>
#include <QShortcut>
#include <QWheelEvent>
#include <algorithm>
#include <QStringListModel>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextFormat>

CodePlainTextEdit::CodePlainTextEdit(QWidget *parent)
    : QPlainTextEdit(parent)
{
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setUndoRedoEnabled(true);
    setTabStopDistance(fontMetrics().horizontalAdvance(QStringLiteral("    ")));

    auto *undoShortcut = new QShortcut(QKeySequence::Undo, this);
    undoShortcut->setContext(Qt::WidgetShortcut);
    connect(undoShortcut, &QShortcut::activated, this, &CodePlainTextEdit::undo);

    auto *redoShortcut = new QShortcut(QKeySequence::Redo, this);
    redoShortcut->setContext(Qt::WidgetShortcut);
    connect(redoShortcut, &QShortcut::activated, this, &CodePlainTextEdit::redo);

    auto *redoAltShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Y), this);
    redoAltShortcut->setContext(Qt::WidgetShortcut);
    connect(redoAltShortcut, &QShortcut::activated, this, &CodePlainTextEdit::redo);

    m_lineNumberArea = new LineNumberArea(this);

    connect(this, &CodePlainTextEdit::blockCountChanged,
            this, &CodePlainTextEdit::updateLineNumberAreaWidth);
    connect(this, &CodePlainTextEdit::updateRequest,
            this, &CodePlainTextEdit::updateLineNumberArea);
    connect(this, &CodePlainTextEdit::cursorPositionChanged,
            this, &CodePlainTextEdit::onCursorPositionChanged);

    setupCompletionPopup();

    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this]() {
        hideCompletionPopup();
    });

    updateLineNumberAreaWidth();
    refreshExtraSelections();
}

void CodePlainTextEdit::setupCompletionPopup()
{
    m_completionPopup = new QListView(viewport());
    m_completionPopup->setObjectName(QStringLiteral("completionPopup"));
    m_completionPopup->setUniformItemSizes(true);
    m_completionPopup->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_completionPopup->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_completionPopup->setFocusPolicy(Qt::NoFocus);
    m_completionPopup->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_completionPopup->setSelectionMode(QAbstractItemView::SingleSelection);
    m_completionPopup->setAttribute(Qt::WA_ShowWithoutActivating, true);
    m_completionPopup->setFrameShape(QFrame::StyledPanel);
    m_completionPopup->hide();

    connect(m_completionPopup, &QListView::clicked, this, [this](const QModelIndex &index) {
        insertCompletion(index.data(Qt::DisplayRole).toString());
    });
    connect(m_completionPopup, &QListView::activated, this, [this](const QModelIndex &index) {
        insertCompletion(index.data(Qt::DisplayRole).toString());
    });
}

bool CodePlainTextEdit::isCompletionPopupVisible() const
{
    return m_completionPopup && m_completionPopup->isVisible();
}

void CodePlainTextEdit::setCompletionSystem(CompletionController *controller, QStringListModel *model)
{
    m_completionController = controller;
    m_completionModel = model;

    if (m_completionPopup && m_completionModel) {
        m_completionPopup->setModel(m_completionModel);
    }

    if (m_completionController) {
        m_completionController->updateDocument(toPlainText());
    }
}

bool CodePlainTextEdit::completionActive() const
{
    return m_completionController && m_completionController->isEnabled();
}

void CodePlainTextEdit::hideCompletionPopup()
{
    if (m_completionPopup) {
        m_completionPopup->hide();
    }
}

void CodePlainTextEdit::dismissCompletionPopup()
{
    m_activeCompletionPrefix.clear();
    m_lastPopupRow = 0;
    m_completionSuppressed = true;
    hideCompletionPopup();
}

void CodePlainTextEdit::refreshCompletionUi()
{
    if (!completionActive()) {
        hideCompletionPopup();
        return;
    }
    if (m_completionSuppressed) {
        hideCompletionPopup();
        return;
    }
    updateCompleter();
}

void CodePlainTextEdit::applyTheme()
{
    m_lastHighlightBlock = -1;
    refreshExtraSelections();
    if (m_lineNumberArea) {
        m_lineNumberArea->update();
    }
    viewport()->update();
}

QList<int> CodePlainTextEdit::breakpoints() const
{
    QList<int> lines = m_breakpoints.values();
    std::sort(lines.begin(), lines.end());
    return lines;
}

bool CodePlainTextEdit::hasBreakpoint(int lineNumber) const
{
    return m_breakpoints.contains(lineNumber);
}

void CodePlainTextEdit::toggleBreakpoint(int lineNumber)
{
    if (lineNumber < 1) {
        return;
    }

    if (m_breakpoints.contains(lineNumber)) {
        m_breakpoints.remove(lineNumber);
    } else {
        m_breakpoints.insert(lineNumber);
    }

    if (m_lineNumberArea) {
        m_lineNumberArea->update();
    }
    emit breakpointsChanged();
}

void CodePlainTextEdit::toggleBreakpointAtCurrentLine()
{
    toggleBreakpoint(textCursor().blockNumber() + 1);
}

void CodePlainTextEdit::toggleBreakpointAtPosition(const QPoint &pos)
{
    const int lineNumber = lineNumberAtPosition(pos);
    if (lineNumber > 0) {
        toggleBreakpoint(lineNumber);
    }
}

void CodePlainTextEdit::clearBreakpoints()
{
    if (m_breakpoints.isEmpty()) {
        return;
    }
    m_breakpoints.clear();
    if (m_lineNumberArea) {
        m_lineNumberArea->update();
    }
    emit breakpointsChanged();
}

void CodePlainTextEdit::setBreakpointGutterToolTip(const QString &tip)
{
    if (m_lineNumberArea) {
        m_lineNumberArea->setToolTip(tip);
    }
}

int CodePlainTextEdit::lineNumberAtPosition(const QPoint &pos) const
{
    const int y = pos.y();
    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid()) {
        if (block.isVisible() && y >= top && y < bottom) {
            return blockNumber + 1;
        }
        block = block.next();
        top = bottom;
        ++blockNumber;
        bottom = top + qRound(blockBoundingRect(block).height());
    }

    return -1;
}

void CodePlainTextEdit::onCursorPositionChanged()
{
    const int blockNumber = textCursor().blockNumber();
    if (blockNumber != m_lastHighlightBlock) {
        m_lastHighlightBlock = blockNumber;
        refreshExtraSelections();
    }
}

void CodePlainTextEdit::goToLine(int lineNumber)
{
    if (lineNumber < 1) {
        return;
    }

    QTextBlock block = document()->findBlockByNumber(lineNumber - 1);
    if (!block.isValid()) {
        return;
    }

    QTextCursor cursor(block);
    setTextCursor(cursor);
    centerCursor();
    setFocus();
}

void CodePlainTextEdit::setErrorLine(int lineNumber)
{
    m_errorLineNumber = lineNumber;
    refreshExtraSelections();
    if (m_lineNumberArea) {
        m_lineNumberArea->update();
    }
}

void CodePlainTextEdit::clearErrorLine()
{
    if (m_errorLineNumber < 0) {
        return;
    }
    m_errorLineNumber = -1;
    refreshExtraSelections();
    if (m_lineNumberArea) {
        m_lineNumberArea->update();
    }
}

QString CodePlainTextEdit::completionPrefix() const
{
    const QTextCursor cursor = textCursor();
    const QString lineText = cursor.block().text();
    const int column = cursor.columnNumber();

    int start = column;
    while (start > 0) {
        const QChar previous = lineText.at(start - 1);
        if (previous.isLetterOrNumber() || previous == QLatin1Char('_')) {
            --start;
        } else {
            break;
        }
    }

    return lineText.mid(start, column - start);
}

QRect CodePlainTextEdit::completionRectForPrefix(int prefixLength) const
{
    QTextCursor cursor = textCursor();
    if (prefixLength > 0) {
        cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, prefixLength);
    }

    QRect rect = cursorRect(cursor);
    rect.setWidth(qMax(rect.width(), 160));
    return rect;
}

void CodePlainTextEdit::showCompletionPopup(const QStringList &words, const QString &prefix)
{
    if (!m_completionPopup || !m_completionModel || words.isEmpty()) {
        return;
    }

    m_activeCompletionPrefix = prefix;
    m_completionModel->setStringList(words);

    const int rowHeight = qMax(m_completionPopup->sizeHintForRow(0), fontMetrics().height() + 6);
    const int visibleRows = qMin(words.size(), kCompletionVisibleRows);
    const int popupHeight = visibleRows * rowHeight + 6;

    int popupWidth = fontMetrics().horizontalAdvance(prefix) + 32;
    for (const QString &word : words) {
        popupWidth = qMax(popupWidth, fontMetrics().horizontalAdvance(word) + 28);
    }
    popupWidth = qBound(120, popupWidth, qMax(160, viewport()->width() - 12));

    const QRect rect = completionRectForPrefix(prefix.size());
    int x = rect.left();
    int y = rect.bottom() + 2;
    if (y + popupHeight > viewport()->height()) {
        y = qMax(0, rect.top() - popupHeight - 2);
    }
    if (x + popupWidth > viewport()->width()) {
        x = qMax(0, viewport()->width() - popupWidth);
    }

    m_completionPopup->setFixedSize(popupWidth, popupHeight);
    m_completionPopup->move(x, y);

    const int row = qBound(0, m_lastPopupRow, words.size() - 1);
    m_completionPopup->setCurrentIndex(m_completionModel->index(row, 0));
    m_completionPopup->show();
    m_completionPopup->raise();
}

void CodePlainTextEdit::updateCompleter()
{
    if (!completionActive() || !m_completionPopup || !m_completionModel || !m_completionController) {
        hideCompletionPopup();
        return;
    }

    if (m_completionSuppressed) {
        hideCompletionPopup();
        return;
    }

    const QString prefix = completionPrefix();
    if (prefix.isEmpty()) {
        m_activeCompletionPrefix.clear();
        hideCompletionPopup();
        return;
    }

    const QStringList filteredWords = m_completionController->filteredCandidates(prefix);
    if (filteredWords.isEmpty()) {
        m_activeCompletionPrefix.clear();
        hideCompletionPopup();
        return;
    }

    if (filteredWords.size() == 1
        && filteredWords.first().compare(prefix, Qt::CaseInsensitive) == 0) {
        m_activeCompletionPrefix.clear();
        hideCompletionPopup();
        return;
    }

    if (isCompletionPopupVisible()) {
        m_lastPopupRow = qBound(0, m_completionPopup->currentIndex().row(), filteredWords.size() - 1);
    } else {
        m_lastPopupRow = 0;
    }

    showCompletionPopup(filteredWords, prefix);
}

void CodePlainTextEdit::insertCompletion(const QString &completion)
{
    if (completion.isEmpty()) {
        return;
    }

    QTextCursor cursor = textCursor();
    const int prefixLength = m_activeCompletionPrefix.size();
    if (prefixLength > 0) {
        cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, prefixLength);
    }
    cursor.insertText(completion);
    setTextCursor(cursor);
    dismissCompletionPopup();
}

bool CodePlainTextEdit::handleCompletionNavigation(QKeyEvent *event)
{
    if (!completionActive() || !isCompletionPopupVisible() || !m_completionPopup || !m_completionModel) {
        return false;
    }

    switch (event->key()) {
    case Qt::Key_Tab:
    case Qt::Key_Enter:
    case Qt::Key_Return: {
        const QModelIndex index = m_completionPopup->currentIndex();
        if (index.isValid()) {
            insertCompletion(index.data(Qt::DisplayRole).toString());
            return true;
        }
        hideCompletionPopup();
        return false;
    }
    case Qt::Key_Escape:
        dismissCompletionPopup();
        return true;
    case Qt::Key_Down: {
        const int row = m_completionPopup->currentIndex().row();
        if (row + 1 < m_completionModel->rowCount()) {
            m_completionPopup->setCurrentIndex(m_completionModel->index(row + 1, 0));
            m_lastPopupRow = row + 1;
        }
        return true;
    }
    case Qt::Key_Up: {
        const int row = m_completionPopup->currentIndex().row();
        if (row > 0) {
            m_completionPopup->setCurrentIndex(m_completionModel->index(row - 1, 0));
            m_lastPopupRow = row - 1;
        }
        return true;
    }
    case Qt::Key_PageDown: {
        const int row = qMin(m_completionPopup->currentIndex().row() + 5,
                             m_completionModel->rowCount() - 1);
        m_completionPopup->setCurrentIndex(m_completionModel->index(row, 0));
        m_lastPopupRow = row;
        return true;
    }
    case Qt::Key_PageUp: {
        const int row = qMax(m_completionPopup->currentIndex().row() - 5, 0);
        m_completionPopup->setCurrentIndex(m_completionModel->index(row, 0));
        m_lastPopupRow = row;
        return true;
    }
    default:
        break;
    }

    return false;
}

void CodePlainTextEdit::setTabMode(EditorTabMode mode)
{
    m_tabMode = mode;
}

void CodePlainTextEdit::insertIndentSpaces()
{
    insertPlainText(QStringLiteral("    "));
}

bool CodePlainTextEdit::tryExpandSnippet()
{
    QTextCursor cursor = textCursor();
    const QString lineText = cursor.block().text();
    const int col = cursor.columnNumber();

    int wordStart = col;
    while (wordStart > 0 && !lineText.at(wordStart - 1).isSpace()) {
        --wordStart;
    }

    const QString word = lineText.mid(wordStart, col - wordStart);

    int leadingSpaces = 0;
    for (const QChar ch : lineText) {
        if (ch == QLatin1Char(' ')) {
            ++leadingSpaces;
        } else {
            break;
        }
    }

    const QString indent = QString(leadingSpaces, QLatin1Char(' '));
    const QString bodyIndent = indent + QStringLiteral("    ");

    QString snippetText;
    QString placeholder;

    if (word == QStringLiteral("def")) {
        snippetText = indent + QStringLiteral("def function_name():\n") + bodyIndent + QStringLiteral("pass");
        placeholder = QStringLiteral("function_name");
    } else if (word == QStringLiteral("if")) {
        snippetText = indent + QStringLiteral("if condition:\n") + bodyIndent + QStringLiteral("pass");
        placeholder = QStringLiteral("condition");
    } else if (word == QStringLiteral("for")) {
        snippetText = indent + QStringLiteral("for i in range(n):\n") + bodyIndent + QStringLiteral("pass");
        placeholder = QStringLiteral("i");
    } else if (word == QStringLiteral("while")) {
        snippetText = indent + QStringLiteral("while condition:\n") + bodyIndent + QStringLiteral("pass");
        placeholder = QStringLiteral("condition");
    } else {
        return false;
    }

    cursor.beginEditBlock();
    cursor.setPosition(cursor.block().position() + wordStart);
    cursor.setPosition(cursor.block().position() + col, QTextCursor::KeepAnchor);
    cursor.insertText(snippetText);

    QTextCursor selectCursor = cursor;
    selectCursor.movePosition(QTextCursor::StartOfBlock);
    const QString newLine = selectCursor.block().text();
    const int placeholderIndex = newLine.indexOf(placeholder);
    if (placeholderIndex >= 0) {
        selectCursor.movePosition(QTextCursor::StartOfBlock);
        selectCursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, placeholderIndex);
        selectCursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, placeholder.size());
        setTextCursor(selectCursor);
    }

    cursor.endEditBlock();
    return true;
}

int CodePlainTextEdit::lineNumberAreaWidth() const
{
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }

    const QFontMetrics metrics(font());
    const int breakpointGutter = qMax(12, metrics.height() / 2 + 4);
    const int horizontalPadding = qMax(8, metrics.horizontalAdvance(QLatin1Char(' ')) * 2);
    return breakpointGutter + horizontalPadding + metrics.horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodePlainTextEdit::updateLineNumberAreaWidth()
{
    const int width = lineNumberAreaWidth();
    setViewportMargins(width, 0, 0, 0);

    if (!m_lineNumberArea) {
        return;
    }

    m_lineNumberArea->setFont(font());
    const QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), width, cr.height()));
    m_lineNumberArea->update();
}

void CodePlainTextEdit::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy) {
        m_lineNumberArea->scroll(0, dy);
    } else {
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());
    }

    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth();
    }
}

void CodePlainTextEdit::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    hideCompletionPopup();
    updateLineNumberAreaWidth();
}

void CodePlainTextEdit::changeEvent(QEvent *event)
{
    QPlainTextEdit::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        setTabStopDistance(fontMetrics().horizontalAdvance(QStringLiteral("    ")));
        updateLineNumberAreaWidth();
    }
}

void CodePlainTextEdit::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), StyleManager::editorColors().lineNumberBackground);
    painter.setFont(font());

    const QFontMetrics metrics(font());
    const int breakpointGutter = qMax(12, metrics.height() / 2 + 4);
    const int textLeft = breakpointGutter + qMax(4, metrics.horizontalAdvance(QLatin1Char(' ')));

    const QColor breakpointColor = StyleManager::breakpointColor();

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    painter.setPen(StyleManager::editorColors().lineNumberForeground);

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const int lineNumber = blockNumber + 1;
            const int lineHeight = metrics.height();

            if (m_breakpoints.contains(lineNumber)) {
                painter.setBrush(breakpointColor);
                painter.setPen(Qt::NoPen);
                const qreal centerY = top + lineHeight / 2.0;
                const qreal dotRadius = qMax(3.5, lineHeight * 0.15);
                painter.drawEllipse(QPointF(breakpointGutter / 2.0, centerY), dotRadius, dotRadius);
                painter.setPen(StyleManager::editorColors().lineNumberForeground);
            }

            const QString number = QString::number(lineNumber);
            painter.drawText(
                textLeft, top,
                m_lineNumberArea->width() - textLeft - 4,
                lineHeight,
                Qt::AlignRight,
                number);
        }

        block = block.next();
        top = bottom;
        ++blockNumber;
        bottom = top + qRound(blockBoundingRect(block).height());
    }
}

void CodePlainTextEdit::refreshExtraSelections()
{
    QList<QTextEdit::ExtraSelection> extraSelections;

    if (m_errorLineNumber > 0) {
        QTextBlock errorBlock = document()->findBlockByNumber(m_errorLineNumber - 1);
        if (errorBlock.isValid()) {
            QTextEdit::ExtraSelection errorSelection;
            errorSelection.format.setBackground(StyleManager::errorLineBackground());
            errorSelection.format.setProperty(QTextFormat::FullWidthSelection, true);
            errorSelection.cursor = QTextCursor(errorBlock);
            errorSelection.cursor.clearSelection();
            extraSelections.append(errorSelection);
        }
    }

    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(StyleManager::editorColors().currentLineBackground);
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }

    setExtraSelections(extraSelections);
}

bool CodePlainTextEdit::toggleComment()
{
    QTextCursor cursor = textCursor();
    const int startBlock = document()->findBlock(cursor.selectionStart()).blockNumber();
    const int endBlock = document()->findBlock(cursor.selectionEnd()).blockNumber();

    bool allCommented = true;
    for (int blockNumber = startBlock; blockNumber <= endBlock; ++blockNumber) {
        const QString lineText = document()->findBlockByNumber(blockNumber).text();
        const QString trimmed = lineText.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (!trimmed.startsWith(QLatin1Char('#'))) {
            allCommented = false;
            break;
        }
    }

    cursor.beginEditBlock();
    for (int blockNumber = startBlock; blockNumber <= endBlock; ++blockNumber) {
        QTextBlock block = document()->findBlockByNumber(blockNumber);
        if (!block.isValid()) {
            continue;
        }

        const QString lineText = block.text();
        if (lineText.trimmed().isEmpty()) {
            continue;
        }

        QTextCursor lineCursor(block);
        if (allCommented) {
            int index = 0;
            while (index < lineText.size() && lineText.at(index).isSpace()) {
                ++index;
            }
            if (index < lineText.size() && lineText.at(index) == QLatin1Char('#')) {
                lineCursor.setPosition(block.position() + index);
                lineCursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1);
                if (index + 1 < lineText.size() && lineText.at(index + 1) == QLatin1Char(' ')) {
                    lineCursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1);
                }
                lineCursor.removeSelectedText();
            }
        } else {
            lineCursor.movePosition(QTextCursor::StartOfBlock);
            lineCursor.insertText(QStringLiteral("# "));
        }
    }
    cursor.endEditBlock();
    return true;
}

bool CodePlainTextEdit::handleBracketAutoInsert(QKeyEvent *event)
{
    if (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
        return false;
    }

    const QString text = event->text();
    if (text.size() != 1) {
        return false;
    }

    const QChar ch = text.at(0);
    struct Pair {
        QChar open;
        QChar close;
    };
    static const Pair pairs[] = {
        {QLatin1Char('('), QLatin1Char(')')},
        {QLatin1Char('['), QLatin1Char(']')},
        {QLatin1Char('{'), QLatin1Char('}')},
        {QLatin1Char('"'), QLatin1Char('"')},
        {QLatin1Char('\''), QLatin1Char('\'')},
    };

    for (const Pair &pair : pairs) {
        if (ch != pair.open) {
            continue;
        }

        insertPlainText(QString(pair.open) + QString(pair.close));
        QTextCursor cursor = textCursor();
        cursor.movePosition(QTextCursor::Left);
        setTextCursor(cursor);
        return true;
    }

    if (ch == QLatin1Char(')') || ch == QLatin1Char(']') || ch == QLatin1Char('}')
        || ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
        QTextCursor cursor = textCursor();
        const QChar nextChar = cursor.block().length() > cursor.positionInBlock()
                                   ? document()->characterAt(cursor.position())
                                   : QChar();
        if (nextChar == ch) {
            cursor.movePosition(QTextCursor::Right);
            setTextCursor(cursor);
            return true;
        }
    }

    return false;
}

void CodePlainTextEdit::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        const int delta = event->angleDelta().y();
        if (delta != 0) {
            QFont editorFont = font();
            const int nextSize = qBound(8, editorFont.pointSize() + (delta > 0 ? 1 : -1), 48);
            if (nextSize != editorFont.pointSize()) {
                editorFont.setPointSize(nextSize);
                setFont(editorFont);
            }
            event->accept();
            return;
        }
    }

    QPlainTextEdit::wheelEvent(event);
}

void CodePlainTextEdit::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();

    if (isCompletionPopupVisible()) {
        if (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Home || key == Qt::Key_End) {
            hideCompletionPopup();
        }
    }

    if (handleCompletionNavigation(event)) {
        return;
    }

    if (event->matches(QKeySequence::Cancel)) {
        hideCompletionPopup();
    }

    if ((event->modifiers() & Qt::ControlModifier) && event->key() == Qt::Key_Slash) {
        hideCompletionPopup();
        toggleComment();
        return;
    }

    if (handleBracketAutoInsert(event)) {
        m_completionSuppressed = false;
        updateCompleter();
        return;
    }

    if (key == Qt::Key_Tab && !(event->modifiers() & Qt::ShiftModifier)) {
        if (isCompletionPopupVisible()) {
            const QModelIndex index = m_completionPopup->currentIndex();
            if (index.isValid()) {
                insertCompletion(index.data(Qt::DisplayRole).toString());
                return;
            }
        }
        if (m_tabMode == EditorTabMode::Snippet && tryExpandSnippet()) {
            return;
        }
        insertIndentSpaces();
        return;
    }

    if (key == Qt::Key_Backtab || (key == Qt::Key_Tab && (event->modifiers() & Qt::ShiftModifier))) {
        hideCompletionPopup();
        QTextCursor cursor = textCursor();
        const int col = cursor.columnNumber();
        const int removeCount = col >= 4 ? 4 : col;
        if (removeCount > 0) {
            cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, removeCount);
            cursor.removeSelectedText();
        }
        return;
    }

    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        hideCompletionPopup();
        QTextCursor cursor = textCursor();
        const QString lineText = cursor.block().text();
        int indent = 0;
        for (const QChar ch : lineText) {
            if (ch == QLatin1Char(' ')) {
                ++indent;
            } else {
                break;
            }
        }

        const QString trimmed = lineText.trimmed();
        if (trimmed.endsWith(QLatin1Char(':')) || trimmed.endsWith(QLatin1Char('{'))) {
            indent += 4;
        }

        QPlainTextEdit::keyPressEvent(event);

        if (indent > 0) {
            insertPlainText(QString(indent, QLatin1Char(' ')));
        }
        return;
    }

    if (key == Qt::Key_Escape && isCompletionPopupVisible()) {
        dismissCompletionPopup();
        return;
    }

    QPlainTextEdit::keyPressEvent(event);

    if (!completionActive()) {
        return;
    }

    if (key == Qt::Key_Backspace || key == Qt::Key_Delete) {
        m_completionSuppressed = false;
        updateCompleter();
        return;
    }

    if (!event->text().isEmpty() && event->text().at(0).isPrint()) {
        m_completionSuppressed = false;
        updateCompleter();
    }
}

void CodePlainTextEdit::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu *menu = createStandardContextMenu();
    menu->addSeparator();
    auto *sendToAiAction = menu->addAction(QStringLiteral("Send to AI"));
    sendToAiAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_I));
    connect(sendToAiAction, &QAction::triggered, this, &CodePlainTextEdit::sendToAiTriggered);
    menu->exec(event->globalPos());
    delete menu;
}
