#ifndef PYTHONSYNTAXHIGHLIGHTER_H
#define PYTHONSYNTAXHIGHLIGHTER_H

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QVector>

class PythonSyntaxHighlighter : public QSyntaxHighlighter
{
public:
    explicit PythonSyntaxHighlighter(QTextDocument *parent = nullptr);

    void applyTheme();

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule
    {
        QRegularExpression pattern;
        QTextCharFormat format;
    };

    void rebuildRules();

    QVector<Rule> m_rules;
    QTextCharFormat m_commentFormat;
    QTextCharFormat m_stringFormat;
    QTextCharFormat m_tripleStringFormat;
};

#endif // PYTHONSYNTAXHIGHLIGHTER_H
