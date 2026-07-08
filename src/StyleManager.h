#ifndef STYLEMANAGER_H
#define STYLEMANAGER_H

#include <QColor>
#include <QIcon>
#include <QString>

class QApplication;

enum class AppTheme {
    Dark,
    Light,
    KidsPink,
};

struct EditorThemeColors {
    QColor background;
    QColor lineNumberBackground;
    QColor lineNumberForeground;
    QColor currentLineBackground;
    QColor keyword;
    QColor builtin;
    QColor number;
    QColor comment;
    QColor stringColor;
    QColor outputText;
    QColor outputError;
    QColor outputLog;
};

class StyleManager
{
public:
    static void applyTheme(QApplication *app, AppTheme theme);
    static void applyThemeFromSettings(QApplication *app);
    static AppTheme currentTheme();
    static AppTheme themeFromString(const QString &value);
    static QString themeToString(AppTheme theme);

    static void applyDarkTheme(QApplication *app);
    static void applyUIFont(QApplication *app);

    static QIcon icon(const QString &name);
    static EditorThemeColors editorColors();
    static QColor colorBackground();
    static QColor colorSidebar();
    static QColor colorAccent();
    static QColor colorText();
    static QColor breakpointColor();
    static QColor errorLineBackground();
    static QColor aiMessageBaseColor();

    /** Inline &lt;style&gt; block for AI assistant QTextBrowser HTML (theme-aware). */
    static QString aiMessageHtmlStyleSheet();

private:
    StyleManager() = delete;

    static EditorThemeColors colorsForTheme(AppTheme theme);
    static AppTheme s_currentTheme;
};

#endif // STYLEMANAGER_H
