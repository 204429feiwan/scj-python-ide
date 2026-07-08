#include "CompletionEngine.h"

#include <QRegularExpression>
#include <QSet>
#include <algorithm>

namespace {

QStringList uniqueAppend(QStringList *target, const QStringList &items)
{
    QSet<QString> seen;
    for (const QString &existing : *target) {
        seen.insert(existing.toLower());
    }

    for (const QString &item : items) {
        const QString trimmed = item.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        const QString key = trimmed.toLower();
        if (seen.contains(key)) {
            continue;
        }
        seen.insert(key);
        target->append(trimmed);
    }

    return *target;
}

QStringList extractByRegex(const QString &source, const QRegularExpression &pattern)
{
    QStringList names;
    QRegularExpressionMatchIterator it = pattern.globalMatch(source);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QString name = match.captured(1).trimmed();
        if (!name.isEmpty()) {
            names.append(name);
        }
    }
    return names;
}

QSet<QString> reservedPythonNames()
{
    QSet<QString> reserved;
    for (const QString &keyword : CompletionEngine::pythonKeywords()) {
        reserved.insert(keyword.toLower());
    }
    for (const QString &builtin : CompletionEngine::pythonBuiltins()) {
        reserved.insert(builtin.toLower());
    }
    return reserved;
}

QStringList filterReserved(const QStringList &names)
{
    const QSet<QString> reserved = reservedPythonNames();
    QStringList filtered;
    filtered.reserve(names.size());
    for (const QString &name : names) {
        if (!reserved.contains(name.toLower())) {
            filtered.append(name);
        }
    }
    return filtered;
}

void sortCaseInsensitive(QStringList *items)
{
    std::sort(items->begin(), items->end(), [](const QString &a, const QString &b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
}

} // namespace

QStringList CompletionEngine::pythonKeywords()
{
    return {
        QStringLiteral("for"),
        QStringLiteral("while"),
        QStringLiteral("if"),
        QStringLiteral("else"),
        QStringLiteral("elif"),
        QStringLiteral("def"),
        QStringLiteral("class"),
        QStringLiteral("import"),
        QStringLiteral("from"),
        QStringLiteral("return"),
        QStringLiteral("try"),
        QStringLiteral("except"),
        QStringLiteral("pass"),
        QStringLiteral("break"),
        QStringLiteral("continue"),
        QStringLiteral("finally"),
        QStringLiteral("raise"),
        QStringLiteral("with"),
        QStringLiteral("as"),
        QStringLiteral("lambda"),
        QStringLiteral("yield"),
        QStringLiteral("global"),
        QStringLiteral("nonlocal"),
        QStringLiteral("assert"),
        QStringLiteral("del"),
        QStringLiteral("in"),
        QStringLiteral("is"),
        QStringLiteral("not"),
        QStringLiteral("and"),
        QStringLiteral("or"),
        QStringLiteral("True"),
        QStringLiteral("False"),
        QStringLiteral("None"),
    };
}

QStringList CompletionEngine::pythonBuiltins()
{
    return {
        QStringLiteral("print"),
        QStringLiteral("len"),
        QStringLiteral("range"),
        QStringLiteral("open"),
        QStringLiteral("input"),
        QStringLiteral("str"),
        QStringLiteral("int"),
        QStringLiteral("float"),
        QStringLiteral("list"),
        QStringLiteral("dict"),
        QStringLiteral("set"),
        QStringLiteral("tuple"),
        QStringLiteral("bool"),
        QStringLiteral("type"),
        QStringLiteral("abs"),
        QStringLiteral("max"),
        QStringLiteral("min"),
        QStringLiteral("sum"),
        QStringLiteral("sorted"),
        QStringLiteral("enumerate"),
        QStringLiteral("zip"),
        QStringLiteral("map"),
        QStringLiteral("filter"),
        QStringLiteral("isinstance"),
        QStringLiteral("property"),
        QStringLiteral("super"),
        QStringLiteral("round"),
        QStringLiteral("repr"),
        QStringLiteral("format"),
        QStringLiteral("any"),
        QStringLiteral("all"),
        QStringLiteral("hex"),
        QStringLiteral("oct"),
        QStringLiteral("bin"),
        QStringLiteral("chr"),
        QStringLiteral("ord"),
    };
}

QStringList CompletionEngine::defaultWordBank()
{
    static const QStringList bank = []() {
        QStringList words;
        uniqueAppend(&words, pythonKeywords());
        uniqueAppend(&words, pythonBuiltins());
        return words;
    }();
    return bank;
}

QStringList CompletionEngine::parseVariables(const QString &source) const
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(^\s*([A-Za-z_][A-Za-z0-9_]*)\s*=)"),
        QRegularExpression::MultilineOption);

    return filterReserved(extractByRegex(source, pattern));
}

QStringList CompletionEngine::parseFunctions(const QString &source) const
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(^\s*def\s+([A-Za-z_][A-Za-z0-9_]*)\s*\()"),
        QRegularExpression::MultilineOption);
    return extractByRegex(source, pattern);
}

CompletionSymbolIndex CompletionEngine::buildSymbolIndex(const QString &source) const
{
    CompletionSymbolIndex index;
    index.variables = parseVariables(source);
    index.functions = parseFunctions(source);
    index.keywords = pythonKeywords();
    index.builtins = pythonBuiltins();

    sortCaseInsensitive(&index.variables);
    sortCaseInsensitive(&index.functions);
    sortCaseInsensitive(&index.keywords);
    sortCaseInsensitive(&index.builtins);
    return index;
}

QStringList CompletionEngine::buildCandidates(const QString &source) const
{
    const CompletionSymbolIndex index = buildSymbolIndex(source);
    QStringList words;
    uniqueAppend(&words, index.variables);
    uniqueAppend(&words, index.functions);
    uniqueAppend(&words, index.keywords);
    uniqueAppend(&words, index.builtins);
    return words;
}
