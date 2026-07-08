#ifndef COMPLETIONCONTROLLER_H
#define COMPLETIONCONTROLLER_H

#include <QString>
#include <QStringList>
#include <QSet>

#include "CompletionEngine.h"

class CompletionController
{
public:
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    void updateDocument(const QString &source);
    QStringList filteredCandidates(const QString &prefix) const;

private:
    static QStringList filterPool(const QStringList &pool, const QString &prefix, QSet<QString> *seen);

    CompletionEngine m_engine;
    bool m_enabled = true;
    quint64 m_sourceHash = 0;
    QStringList m_variables;
    QStringList m_functions;
    QStringList m_keywords;
    QStringList m_builtins;
};

#endif // COMPLETIONCONTROLLER_H
