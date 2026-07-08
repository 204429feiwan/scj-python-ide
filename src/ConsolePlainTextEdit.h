#ifndef CONSOLEPLAINTEXTEDIT_H
#define CONSOLEPLAINTEXTEDIT_H

#include <QColor>
#include <QPlainTextEdit>

class ConsolePlainTextEdit : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit ConsolePlainTextEdit(QWidget *parent = nullptr);

    void setConsoleActive(bool active);
    bool isConsoleActive() const { return m_consoleActive; }

    void appendProgramText(const QString &text, const QColor &color);
    void appendProgramTextBatch(const QString &text, const QColor &color);
    void flushPendingText();

signals:
    void lineSubmitted(const QString &line);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void submitCurrentLine();
    void ensureCursorInInputRegion();
    int documentEnd() const;

    bool m_consoleActive = false;
    int m_inputAnchor = 0;
    bool m_scrollPending = false;
    static constexpr int kMaxOutputBlocks = 10000;
};

#endif // CONSOLEPLAINTEXTEDIT_H
