#include "CompletionController.h"

#include <QSet>
#include <algorithm>

namespace {

void sortMatches(QStringList *matches, const QString &prefix)
{
    std::sort(matches->begin(), matches->end(), [&prefix](const QString &a, const QString &b) {
        const bool aExact = a.compare(prefix, Qt::CaseInsensitive) == 0;
        const bool bExact = b.compare(prefix, Qt::CaseInsensitive) == 0;
        if (aExact != bExact) {
            return aExact > bExact;
        }

        const int aLen = a.length();
        const int bLen = b.length();
        if (aLen != bLen) {
            return aLen < bLen;
        }

        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
}

} // namespace

void CompletionController::setEnabled(bool enabled)
{
    m_enabled = enabled;
}

void CompletionController::updateDocument(const QString &source)
{
    const quint64 hash = qHash(source);
    if (hash == m_sourceHash) {
        return;
    }

    m_sourceHash = hash;
    const CompletionSymbolIndex index = m_engine.buildSymbolIndex(source);
    m_variables = index.variables;
    m_functions = index.functions;
    m_keywords = index.keywords;
    m_builtins = index.builtins;
}

QStringList CompletionController::filterPool(const QStringList &pool,
                                           const QString &prefix,
                                           QSet<QString> *seen)
{
    QStringList matches;
    matches.reserve(pool.size());
    for (const QString &candidate : pool) {
        if (!candidate.startsWith(prefix, Qt::CaseInsensitive)) {
            continue;
        }
        const QString key = candidate.toLower();
        if (seen->contains(key)) {
            continue;
        }
        seen->insert(key);
        matches.append(candidate);
    }
    sortMatches(&matches, prefix);
    return matches;
}

QStringList CompletionController::filteredCandidates(const QString &prefix) const
{
    if (!m_enabled || prefix.isEmpty()) {
        return {};
    }

    QSet<QString> seen;
    QStringList results;
    results.reserve(32);

    const auto appendPool = [&](const QStringList &pool) {
        results.append(filterPool(pool, prefix, &seen));
    };

    appendPool(m_variables);
    appendPool(m_functions);
    appendPool(m_keywords);
    appendPool(m_builtins);

    return results;
}
