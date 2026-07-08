#ifndef FINDREPLACEBAR_H
#define FINDREPLACEBAR_H

#include <QWidget>

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class FindReplaceBar : public QWidget
{
public:
    explicit FindReplaceBar(QPlainTextEdit *editor, QWidget *parent = nullptr);

    void showFind();
    void showReplace();
    void hideBar();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void findNext(bool backward);
    void replaceOne();
    void replaceAll();

    QPlainTextEdit *m_editor = nullptr;
    QLineEdit *m_findEdit = nullptr;
    QLineEdit *m_replaceEdit = nullptr;
    QWidget *m_replaceRow = nullptr;
    QCheckBox *m_caseCheck = nullptr;
    QPushButton *m_closeButton = nullptr;
};

#endif // FINDREPLACEBAR_H
