#include "PythonSyntaxHighlighter.h"

#include "StyleManager.h"

#include <QColor>
#include <QFont>
#include <QTextCharFormat>

PythonSyntaxHighlighter::PythonSyntaxHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    rebuildRules();
}

void PythonSyntaxHighlighter::applyTheme()
{
    rebuildRules();
    rehighlight();
}

void PythonSyntaxHighlighter::rebuildRules()
{
    m_rules.clear();

    const EditorThemeColors colors = StyleManager::editorColors();

    QTextCharFormat keywordFormat;
    keywordFormat.setForeground(colors.keyword);
    keywordFormat.setFontWeight(QFont::Bold);

    const QStringList keywords = {
        QStringLiteral("and"),  QStringLiteral("as"),       QStringLiteral("assert"),
        QStringLiteral("break"), QStringLiteral("class"),   QStringLiteral("continue"),
        QStringLiteral("def"),  QStringLiteral("del"),      QStringLiteral("elif"),
        QStringLiteral("else"), QStringLiteral("except"),   QStringLiteral("False"),
        QStringLiteral("finally"), QStringLiteral("for"),   QStringLiteral("from"),
        QStringLiteral("global"), QStringLiteral("if"),     QStringLiteral("import"),
        QStringLiteral("in"),   QStringLiteral("is"),       QStringLiteral("lambda"),
        QStringLiteral("None"), QStringLiteral("nonlocal"), QStringLiteral("not"),
        QStringLiteral("or"),   QStringLiteral("pass"),     QStringLiteral("raise"),
        QStringLiteral("return"), QStringLiteral("True"),  QStringLiteral("try"),
        QStringLiteral("while"), QStringLiteral("with"),   QStringLiteral("yield"),
    };

    for (const QString &word : keywords) {
        Rule rule;
        rule.pattern = QRegularExpression(
            QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(word)));
        rule.format = keywordFormat;
        m_rules.append(rule);
    }

    QTextCharFormat builtinFormat;
    builtinFormat.setForeground(colors.builtin);
    const QStringList builtins = {
        QStringLiteral("print"), QStringLiteral("len"), QStringLiteral("range"),
        QStringLiteral("input"), QStringLiteral("int"), QStringLiteral("float"),
        QStringLiteral("str"),   QStringLiteral("list"), QStringLiteral("dict"),
    };
    for (const QString &word : builtins) {
        Rule rule;
        rule.pattern = QRegularExpression(
            QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(word)));
        rule.format = builtinFormat;
        m_rules.append(rule);
    }

    QTextCharFormat numberFormat;
    numberFormat.setForeground(colors.number);
    Rule numberRule;
    numberRule.pattern = QRegularExpression(QStringLiteral("\\b[0-9]+(\\.[0-9]+)?\\b"));
    numberRule.format = numberFormat;
    m_rules.append(numberRule);

    m_commentFormat.setForeground(colors.comment);
    m_stringFormat.setForeground(colors.stringColor);
    m_tripleStringFormat.setForeground(colors.stringColor);
}

void PythonSyntaxHighlighter::highlightBlock(const QString &text)
{
    for (const Rule &rule : m_rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    const int commentIndex = text.indexOf(QLatin1Char('#'));
    if (commentIndex >= 0) {
        setFormat(commentIndex, text.length() - commentIndex, m_commentFormat);
    }

    const QRegularExpression stringPattern(
        QStringLiteral("(\"[^\"\\\\]*(\\\\.[^\"\\\\]*)*\")|('[^'\\\\]*(\\\\.[^'\\\\]*)*')"));
    QRegularExpressionMatchIterator stringIt = stringPattern.globalMatch(text);
    while (stringIt.hasNext()) {
        const QRegularExpressionMatch match = stringIt.next();
        if (commentIndex >= 0 && match.capturedStart() > commentIndex) {
            continue;
        }
        setFormat(match.capturedStart(), match.capturedLength(), m_stringFormat);
    }
}
