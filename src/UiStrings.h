#ifndef UISTRINGS_H
#define UISTRINGS_H

#include <QString>

class UiStrings
{
public:
    static void loadFromSettings();
    static void setLanguage(const QString &language);
    static QString language();

    static QString tr(const char *key);

private:
    UiStrings() = delete;
};

#define UI(key) UiStrings::tr(key)

#endif // UISTRINGS_H
