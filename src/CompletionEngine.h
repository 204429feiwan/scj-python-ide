#ifndef COMPLETIONENGINE_H
#define COMPLETIONENGINE_H

#include <QString>
#include <QStringList>

struct CompletionSymbolIndex {
    QStringList variables;
    QStringList functions;
    QStringList keywords;
    QStringList builtins;
};

class CompletionEngine
{
public:
    static QStringList pythonKeywords();
    static QStringList pythonBuiltins();
    static QStringList defaultWordBank();

    QStringList parseVariables(const QString &source) const;
    QStringList parseFunctions(const QString &source) const;
    QStringList buildCandidates(const QString &source) const;
    CompletionSymbolIndex buildSymbolIndex(const QString &source) const;
};

#endif // COMPLETIONENGINE_H
