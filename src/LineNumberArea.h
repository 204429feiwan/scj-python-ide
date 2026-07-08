#ifndef LINENUMBERAREA_H
#define LINENUMBERAREA_H

#include <QWidget>

class CodePlainTextEdit;

class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(CodePlainTextEdit *editor);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    CodePlainTextEdit *m_editor = nullptr;
};

#endif // LINENUMBERAREA_H
