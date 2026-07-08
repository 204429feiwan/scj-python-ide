#include "LineNumberArea.h"

#include "CodePlainTextEdit.h"

#include <QMouseEvent>
#include <QPaintEvent>

LineNumberArea::LineNumberArea(CodePlainTextEdit *editor)
    : QWidget(editor)
    , m_editor(editor)
{
    setObjectName(QStringLiteral("lineNumberArea"));
    setCursor(Qt::PointingHandCursor);
}

QSize LineNumberArea::sizeHint() const
{
    return QSize(m_editor->lineNumberAreaWidth(), 0);
}

void LineNumberArea::paintEvent(QPaintEvent *event)
{
    m_editor->lineNumberAreaPaintEvent(event);
}

void LineNumberArea::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_editor->toggleBreakpointAtPosition(event->position().toPoint());
    }
    QWidget::mousePressEvent(event);
}
