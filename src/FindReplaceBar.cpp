#include "FindReplaceBar.h"

#include <QCheckBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTextCursor>
#include <QVBoxLayout>

namespace {

QTextDocument::FindFlags buildFindFlags(bool backward, bool caseSensitive)
{
    QTextDocument::FindFlags flags;
    if (backward) {
        flags |= QTextDocument::FindBackward;
    }
    if (caseSensitive) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    return flags;
}

QTextCursor searchStartCursor(QPlainTextEdit *editor, bool backward)
{
    QTextCursor cursor = editor->textCursor();
    const int anchor = cursor.anchor();
    const int position = cursor.position();

    if (backward) {
        const int start = qMin(anchor, position);
        cursor.setPosition(start);
        if (cursor.hasSelection()) {
            cursor.setPosition(cursor.selectionStart());
        } else if (start > 0) {
            cursor.movePosition(QTextCursor::PreviousCharacter);
        }
    } else {
        const int end = qMax(anchor, position);
        cursor.setPosition(end);
        if (cursor.hasSelection()) {
            cursor.setPosition(cursor.selectionEnd());
        } else if (end < editor->document()->characterCount() - 1) {
            cursor.movePosition(QTextCursor::NextCharacter);
        }
    }

    return cursor;
}

QTextCursor wrapCursor(QTextDocument *document, bool backward)
{
    QTextCursor cursor(document);
    cursor.movePosition(backward ? QTextCursor::End : QTextCursor::Start);
    return cursor;
}

} // namespace

FindReplaceBar::FindReplaceBar(QPlainTextEdit *editor, QWidget *parent)
    : QWidget(parent)
    , m_editor(editor)
{
    setObjectName(QStringLiteral("findReplaceBar"));
    hide();

    m_findEdit = new QLineEdit(this);
    m_findEdit->setObjectName(QStringLiteral("findEdit"));
    m_findEdit->setPlaceholderText(QStringLiteral("查找…"));

    m_replaceEdit = new QLineEdit(this);
    m_replaceEdit->setObjectName(QStringLiteral("replaceEdit"));
    m_replaceEdit->setPlaceholderText(QStringLiteral("替换为…"));

    m_caseCheck = new QCheckBox(QStringLiteral("区分大小写"), this);

    auto *findPrevButton = new QPushButton(QStringLiteral("上一个"), this);
    auto *findNextButton = new QPushButton(QStringLiteral("下一个"), this);
    auto *replaceButton = new QPushButton(QStringLiteral("替换"), this);
    auto *replaceAllButton = new QPushButton(QStringLiteral("全部替换"), this);
    m_closeButton = new QPushButton(QStringLiteral("×"), this);
    m_closeButton->setFixedWidth(28);

    auto *findRow = new QHBoxLayout();
    findRow->setContentsMargins(8, 6, 8, 0);
    findRow->setSpacing(6);
    findRow->addWidget(new QLabel(QStringLiteral("查找:"), this));
    findRow->addWidget(m_findEdit, 1);
    findRow->addWidget(findPrevButton);
    findRow->addWidget(findNextButton);
    findRow->addWidget(m_caseCheck);
    findRow->addWidget(m_closeButton);

    m_replaceRow = new QWidget(this);
    auto *replaceRowLayout = new QHBoxLayout(m_replaceRow);
    replaceRowLayout->setContentsMargins(8, 4, 8, 6);
    replaceRowLayout->setSpacing(6);
    replaceRowLayout->addWidget(new QLabel(QStringLiteral("替换:"), m_replaceRow));
    replaceRowLayout->addWidget(m_replaceEdit, 1);
    replaceRowLayout->addWidget(replaceButton);
    replaceRowLayout->addWidget(replaceAllButton);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(findRow);
    layout->addWidget(m_replaceRow);

    connect(findNextButton, &QPushButton::clicked, this, [this]() { findNext(false); });
    connect(findPrevButton, &QPushButton::clicked, this, [this]() { findNext(true); });
    connect(replaceButton, &QPushButton::clicked, this, [this]() { replaceOne(); });
    connect(replaceAllButton, &QPushButton::clicked, this, [this]() { replaceAll(); });
    connect(m_closeButton, &QPushButton::clicked, this, [this]() { hideBar(); });
    connect(m_findEdit, &QLineEdit::returnPressed, this, [this]() { findNext(false); });
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, [this]() { replaceAll(); });

    auto *findNextShortcut = new QShortcut(QKeySequence(Qt::Key_F3), this);
    findNextShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(findNextShortcut, &QShortcut::activated, this, [this]() {
        if (isVisible()) {
            findNext(false);
        }
    });

    m_editor->installEventFilter(this);
}

void FindReplaceBar::showFind()
{
    m_replaceRow->hide();
    show();
    m_findEdit->setFocus();
    m_findEdit->selectAll();
    if (!m_findEdit->text().isEmpty()) {
        findNext(false);
    }
}

void FindReplaceBar::showReplace()
{
    m_replaceRow->show();
    show();
    m_findEdit->setFocus();
    m_findEdit->selectAll();
    if (!m_findEdit->text().isEmpty()) {
        findNext(false);
    }
}

void FindReplaceBar::hideBar()
{
    hide();
    m_editor->setFocus();
}

bool FindReplaceBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_editor && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->matches(QKeySequence::Find)) {
            showFind();
            return true;
        }
        if (keyEvent->matches(QKeySequence::Replace)) {
            showReplace();
            return true;
        }
        if (keyEvent->key() == Qt::Key_F3) {
            if (isVisible() && !m_findEdit->text().isEmpty()) {
                findNext(false);
                return true;
            }
        }
        if (keyEvent->key() == Qt::Key_Escape && isVisible()) {
            hideBar();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FindReplaceBar::findNext(bool backward)
{
    const QString term = m_findEdit->text();
    if (term.isEmpty() || !m_editor) {
        return;
    }

    const QTextDocument::FindFlags flags = buildFindFlags(backward, m_caseCheck->isChecked());

    QTextCursor cursor = searchStartCursor(m_editor, backward);
    QTextCursor found = m_editor->document()->find(term, cursor, flags);

    if (found.isNull()) {
        found = m_editor->document()->find(term, wrapCursor(m_editor->document(), backward), flags);
    }

    if (!found.isNull()) {
        m_editor->setTextCursor(found);
        m_editor->centerCursor();
        m_editor->setFocus();
    }
}

void FindReplaceBar::replaceOne()
{
    const QString term = m_findEdit->text();
    const QString replacement = m_replaceEdit->text();
    if (term.isEmpty() || !m_editor) {
        return;
    }

    const QTextDocument::FindFlags flags = buildFindFlags(false, m_caseCheck->isChecked());
    QTextCursor cursor = m_editor->textCursor();

    if (!cursor.hasSelection()) {
        cursor = m_editor->document()->find(term, cursor, flags);
    }

    if (!cursor.isNull() && cursor.hasSelection()) {
        cursor.insertText(replacement);
        m_editor->setTextCursor(cursor);
    }

    findNext(false);
}

void FindReplaceBar::replaceAll()
{
    const QString term = m_findEdit->text();
    const QString replacement = m_replaceEdit->text();
    if (term.isEmpty() || !m_editor) {
        return;
    }

    const QTextDocument::FindFlags flags = buildFindFlags(false, m_caseCheck->isChecked());

    QTextCursor cursor(m_editor->document());
    cursor.beginEditBlock();
    cursor.movePosition(QTextCursor::Start);

    int replaceCount = 0;
    while (true) {
        cursor = m_editor->document()->find(term, cursor, flags);
        if (cursor.isNull()) {
            break;
        }
        cursor.insertText(replacement);
        ++replaceCount;
    }

    cursor.endEditBlock();

    if (replaceCount > 0) {
        m_editor->setFocus();
    }
}
