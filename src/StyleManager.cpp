#include "StyleManager.h"

#include "SettingsManager.h"

#include <QApplication>
#include <QFile>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

AppTheme StyleManager::s_currentTheme = AppTheme::Dark;

namespace {

QString themeStylesheetResource(AppTheme theme)
{
    switch (theme) {
    case AppTheme::Light:
        return QStringLiteral(":/styles/vscode_light.qss");
    case AppTheme::KidsPink:
        return QStringLiteral(":/styles/vscode_kids_pink.qss");
    case AppTheme::Dark:
    default:
        return QStringLiteral(":/styles/vscode_dark.qss");
    }
}

QString tintSvgForTheme(const QString &svg, AppTheme theme)
{
    QString tinted = svg;
    if (theme == AppTheme::Light) {
        tinted.replace(QStringLiteral("#cccccc"), QStringLiteral("#5a5a5a"), Qt::CaseInsensitive);
        return tinted;
    }
    if (theme == AppTheme::KidsPink) {
        tinted.replace(QStringLiteral("#cccccc"), QStringLiteral("#E75480"), Qt::CaseInsensitive);
        tinted.replace(QStringLiteral("#89d185"), QStringLiteral("#66BB6A"), Qt::CaseInsensitive);
        tinted.replace(QStringLiteral("#f14c4c"), QStringLiteral("#FF6B9D"), Qt::CaseInsensitive);
        return tinted;
    }
    return tinted;
}

} // namespace

EditorThemeColors StyleManager::colorsForTheme(AppTheme theme)
{
    if (theme == AppTheme::KidsPink) {
        return {
            QColor(QStringLiteral("#FFFAFC")),   // editor background
            QColor(QStringLiteral("#FFE8F2")),   // line number bg
            QColor(QStringLiteral("#D48BA8")),   // line number fg
            QColor(QStringLiteral("#FFE0EE")),   // current line
            QColor(QStringLiteral("#E91E8C")),   // keyword
            QColor(QStringLiteral("#FF8C00")),   // builtin
            QColor(QStringLiteral("#32CD32")),   // number
            QColor(QStringLiteral("#9B59B6")),   // comment
            QColor(QStringLiteral("#FF6347")),   // string
            QColor(QStringLiteral("#5C3D47")),   // output text
            QColor(QStringLiteral("#E85A7A")),   // output error
            QColor(QStringLiteral("#B87A95")),   // output log
        };
    }

    if (theme == AppTheme::Light) {
        return {
            QColor(QStringLiteral("#fafaf8")),
            QColor(QStringLiteral("#f5f5f0")),
            QColor(QStringLiteral("#9da5b4")),
            QColor(QStringLiteral("#f0f0eb")),
            QColor(QStringLiteral("#0451a5")),
            QColor(QStringLiteral("#795e26")),
            QColor(QStringLiteral("#098658")),
            QColor(QStringLiteral("#008000")),
            QColor(QStringLiteral("#a31515")),
            QColor(QStringLiteral("#3c3c3c")),
            QColor(QStringLiteral("#c2706a")),
            QColor(QStringLiteral("#6e7681")),
        };
    }

    return {
        QColor(QStringLiteral("#1e1e1e")),
        QColor(QStringLiteral("#1e1e1e")),
        QColor(QStringLiteral("#858585")),
        QColor(QStringLiteral("#2a2d2e")),
        QColor(QStringLiteral("#569cd6")),
        QColor(QStringLiteral("#dcdcaa")),
        QColor(QStringLiteral("#b5cea8")),
        QColor(QStringLiteral("#6a9955")),
        QColor(QStringLiteral("#ce9178")),
        QColor(QStringLiteral("#cccccc")),
        QColor(QStringLiteral("#f48771")),
        QColor(QStringLiteral("#858585")),
    };
}

void StyleManager::applyTheme(QApplication *app, AppTheme theme)
{
    if (!app) {
        return;
    }

    s_currentTheme = theme;

    QFile styleFile(themeStylesheetResource(theme));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app->setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }
}

void StyleManager::applyThemeFromSettings(QApplication *app)
{
    SettingsManager::instance().load();
    applyTheme(app, themeFromString(SettingsManager::instance().uiTheme()));
}

void StyleManager::applyUIFont(QApplication *app)
{
    if (!app) {
        return;
    }

    SettingsManager::instance().load();
    QFont font = app->font();
    const bool english = SettingsManager::instance().uiLanguage() == QStringLiteral("en");

    if (s_currentTheme == AppTheme::KidsPink) {
        font.setFamily(english ? QStringLiteral("Comic Sans MS")
                               : QStringLiteral("Microsoft YaHei UI"));
        font.setPointSize(11);
    } else {
        font.setFamily(english ? QStringLiteral("Segoe UI") : QStringLiteral("Microsoft YaHei UI"));
        font.setPointSize(10);
    }
    app->setFont(font);
}

AppTheme StyleManager::currentTheme()
{
    return s_currentTheme;
}

AppTheme StyleManager::themeFromString(const QString &value)
{
    if (value.compare(QStringLiteral("light"), Qt::CaseInsensitive) == 0) {
        return AppTheme::Light;
    }
    if (value.compare(QStringLiteral("kids"), Qt::CaseInsensitive) == 0) {
        return AppTheme::KidsPink;
    }
    return AppTheme::Dark;
}

QString StyleManager::themeToString(AppTheme theme)
{
    switch (theme) {
    case AppTheme::Light:
        return QStringLiteral("light");
    case AppTheme::KidsPink:
        return QStringLiteral("kids");
    case AppTheme::Dark:
    default:
        return QStringLiteral("dark");
    }
}

void StyleManager::applyDarkTheme(QApplication *app)
{
    applyTheme(app, AppTheme::Dark);
}

QIcon StyleManager::icon(const QString &name)
{
    const QString resourcePath = QStringLiteral(":/icons/%1.svg").arg(name);
    if (s_currentTheme == AppTheme::Dark) {
        return QIcon(resourcePath);
    }

    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QIcon(resourcePath);
    }

    const QString svg = tintSvgForTheme(QString::fromUtf8(file.readAll()), s_currentTheme);

    QSvgRenderer renderer(svg.toUtf8());
    const int size = 24;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    renderer.render(&painter);
    return QIcon(pixmap);
}

EditorThemeColors StyleManager::editorColors()
{
    return colorsForTheme(s_currentTheme);
}

QColor StyleManager::colorBackground()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#fafaf8"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#FFFAFC"));
    case AppTheme::Dark:
    default:
        return editorColors().background;
    }
}

QColor StyleManager::colorSidebar()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#f3f3ee"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#FFE8F0"));
    case AppTheme::Dark:
    default:
        return QColor(QStringLiteral("#252526"));
    }
}

QColor StyleManager::colorAccent()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#5b9bd5"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#FF69B4"));
    case AppTheme::Dark:
    default:
        return QColor(QStringLiteral("#007acc"));
    }
}

QColor StyleManager::colorText()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#3c3c3c"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#5C3D47"));
    case AppTheme::Dark:
    default:
        return QColor(QStringLiteral("#d4d4d4"));
    }
}

QColor StyleManager::breakpointColor()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#e51400"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#FF4081"));
    case AppTheme::Dark:
    default:
        return QColor(QStringLiteral("#f14c4c"));
    }
}

QColor StyleManager::errorLineBackground()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#ffeaea"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#FFD6E8"));
    case AppTheme::Dark:
    default:
        return QColor(QStringLiteral("#5a1d1d"));
    }
}

QColor StyleManager::aiMessageBaseColor()
{
    switch (s_currentTheme) {
    case AppTheme::Light:
        return QColor(QStringLiteral("#ffffff"));
    case AppTheme::KidsPink:
        return QColor(QStringLiteral("#FFFAFC"));
    case AppTheme::Dark:
    default:
        return QColor(QStringLiteral("#252526"));
    }
}

QString StyleManager::aiMessageHtmlStyleSheet()
{
    if (s_currentTheme == AppTheme::KidsPink) {
        return QStringLiteral(
            "<style>"
            ".section{margin-bottom:10px;}"
            ".section-title{color:#FF69B4;font-weight:600;margin-bottom:4px;}"
            ".section-body{color:#5C3D47;white-space:pre-wrap;font-family:Consolas,monospace;"
            "background:#FFF0F5;padding:10px;border-radius:12px;border:2px solid #FFB8D0;}"
            ".section-note{color:#B87A95;}"
            "</style>");
    }

    if (s_currentTheme == AppTheme::Light) {
        return QStringLiteral(
            "<style>"
            ".section{margin-bottom:10px;}"
            ".section-title{color:#1a5fb4;font-weight:600;margin-bottom:4px;}"
            ".section-body{color:#3c3c3c;white-space:pre-wrap;font-family:Consolas,monospace;"
            "background:#f5f5f0;padding:8px;border-radius:4px;border:1px solid #e0e0dc;}"
            ".section-note{color:#6e7681;}"
            "</style>");
    }

    return QStringLiteral(
        "<style>"
        ".section{margin-bottom:10px;}"
        ".section-title{color:#4fc1ff;font-weight:600;margin-bottom:4px;}"
        ".section-body{color:#cccccc;white-space:pre-wrap;font-family:Consolas,monospace;"
        "background:#1e1e1e;padding:8px;border-radius:4px;border:1px solid #3c3c3c;}"
        ".section-note{color:#858585;}"
        "</style>");
}
