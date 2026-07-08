#ifndef EDITORTABMODE_H
#define EDITORTABMODE_H

#include <QString>

#include "UiStrings.h"

enum class EditorTabMode {
    Indent,
    Snippet
};

inline QString editorTabModeLabel(EditorTabMode mode)
{
    return mode == EditorTabMode::Indent ? UI("editor.tab_indent") : UI("editor.tab_snippet");
}

inline EditorTabMode editorTabModeFromString(const QString &value)
{
    return value.compare(QStringLiteral("snippet"), Qt::CaseInsensitive) == 0
               ? EditorTabMode::Snippet
               : EditorTabMode::Indent;
}

inline QString editorTabModeToString(EditorTabMode mode)
{
    return mode == EditorTabMode::Snippet ? QStringLiteral("snippet") : QStringLiteral("indent");
}

#endif // EDITORTABMODE_H
