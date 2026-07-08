#include "SettingsManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

namespace {

QString configFilePath()
{
    const QString configDir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("config"));
    QDir().mkpath(configDir);
    return QDir(configDir).filePath(QStringLiteral("settings.ini"));
}

QString normalizeTheme(const QString &value)
{
    if (value.compare(QStringLiteral("light"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("light");
    }
    if (value.compare(QStringLiteral("kids"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("kids");
    }
    return QStringLiteral("dark");
}

QString normalizeLanguage(const QString &value)
{
    return value.compare(QStringLiteral("en"), Qt::CaseInsensitive) == 0 ? QStringLiteral("en")
                                                                        : QStringLiteral("zh");
}

QString normalizeEncoding(const QString &value)
{
    const QString trimmed = value.trimmed();
    return trimmed.isEmpty() ? QStringLiteral("UTF-8") : trimmed;
}

} // namespace

QString SettingsManager::settingsFilePath()
{
    return configFilePath();
}

SettingsManager &SettingsManager::instance()
{
    static SettingsManager manager;
    return manager;
}

void SettingsManager::load()
{
    if (m_loaded) {
        return;
    }

    QSettings settings(configFilePath(), QSettings::IniFormat);
    m_customPythonPath = settings.value(QStringLiteral("python/customPath")).toString().trimmed();
    m_aiApiKey = settings.value(QStringLiteral("ai/apiKey")).toString().trimmed();
    m_aiBaseUrl = settings.value(QStringLiteral("ai/baseUrl"), QStringLiteral("https://api.deepseek.com"))
                      .toString()
                      .trimmed();
    m_aiModel = settings.value(QStringLiteral("ai/model"), QStringLiteral("deepseek-chat"))
                    .toString()
                    .trimmed();
    m_editorTabMode = settings.value(QStringLiteral("editor/tabMode"), QStringLiteral("indent"))
                         .toString()
                         .trimmed();
    m_autoCompleteEnabled = settings.value(QStringLiteral("editor/autoCompleteEnabled"), true).toBool();
    m_defaultFileEncoding = normalizeEncoding(
        settings.value(QStringLiteral("editor/defaultEncoding"), QStringLiteral("UTF-8")).toString());
    m_uiTheme = normalizeTheme(settings.value(QStringLiteral("ui/theme"), QStringLiteral("dark")).toString());
    m_uiLanguage = normalizeLanguage(settings.value(QStringLiteral("ui/language"), QStringLiteral("zh")).toString());
    m_sessionOpenFiles = settings.value(QStringLiteral("session/openFiles")).toStringList();
    m_sessionCurrentTab = settings.value(QStringLiteral("session/currentTab"), 0).toInt();
    m_windowGeometry = settings.value(QStringLiteral("session/geometry")).toByteArray();
    m_windowState = settings.value(QStringLiteral("session/windowState")).toByteArray();
    m_mainSplitterState = settings.value(QStringLiteral("session/mainSplitter")).toByteArray();
    m_centerSplitterState = settings.value(QStringLiteral("session/centerSplitter")).toByteArray();
    m_loaded = true;
}

void SettingsManager::save()
{
    QSettings settings(configFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("python/customPath"), m_customPythonPath);
    settings.setValue(QStringLiteral("ai/apiKey"), m_aiApiKey);
    settings.setValue(QStringLiteral("ai/baseUrl"), m_aiBaseUrl);
    settings.setValue(QStringLiteral("ai/model"), m_aiModel);
    settings.setValue(QStringLiteral("editor/tabMode"), m_editorTabMode);
    settings.setValue(QStringLiteral("editor/autoCompleteEnabled"), m_autoCompleteEnabled);
    settings.setValue(QStringLiteral("editor/defaultEncoding"), m_defaultFileEncoding);
    settings.setValue(QStringLiteral("ui/theme"), m_uiTheme);
    settings.setValue(QStringLiteral("ui/language"), m_uiLanguage);
    settings.sync();
}

QString SettingsManager::customPythonPath() const { return m_customPythonPath; }

void SettingsManager::setCustomPythonPath(const QString &path)
{
    m_customPythonPath = path.trimmed();
    save();
}

QString SettingsManager::aiApiKey() const { return m_aiApiKey; }

void SettingsManager::setAiApiKey(const QString &key)
{
    m_aiApiKey = key.trimmed();
    save();
}

QString SettingsManager::aiBaseUrl() const
{
    return m_aiBaseUrl.isEmpty() ? QStringLiteral("https://api.deepseek.com") : m_aiBaseUrl;
}

void SettingsManager::setAiBaseUrl(const QString &url)
{
    m_aiBaseUrl = url.trimmed();
    save();
}

QString SettingsManager::aiModel() const
{
    return m_aiModel.isEmpty() ? QStringLiteral("deepseek-chat") : m_aiModel;
}

void SettingsManager::setAiModel(const QString &model)
{
    m_aiModel = model.trimmed();
    save();
}

QString SettingsManager::editorTabMode() const
{
    return m_editorTabMode.isEmpty() ? QStringLiteral("indent") : m_editorTabMode;
}

void SettingsManager::setEditorTabMode(const QString &mode)
{
    m_editorTabMode = mode.trimmed().isEmpty() ? QStringLiteral("indent") : mode.trimmed();
    save();
}

bool SettingsManager::autoCompleteEnabled() const { return m_autoCompleteEnabled; }

void SettingsManager::setAutoCompleteEnabled(bool enabled)
{
    m_autoCompleteEnabled = enabled;
    save();
}

QString SettingsManager::defaultFileEncoding() const { return m_defaultFileEncoding; }

void SettingsManager::setDefaultFileEncoding(const QString &encoding)
{
    m_defaultFileEncoding = normalizeEncoding(encoding);
    save();
}

QString SettingsManager::uiTheme() const { return m_uiTheme; }

void SettingsManager::setUiTheme(const QString &theme)
{
    m_uiTheme = normalizeTheme(theme);
    save();
}

QString SettingsManager::uiLanguage() const { return m_uiLanguage; }

void SettingsManager::setUiLanguage(const QString &language)
{
    m_uiLanguage = normalizeLanguage(language);
    save();
}

QStringList SettingsManager::sessionOpenFiles() const
{
    return m_sessionOpenFiles;
}

int SettingsManager::sessionCurrentTab() const
{
    return m_sessionCurrentTab;
}

QByteArray SettingsManager::windowGeometry() const
{
    return m_windowGeometry;
}

QByteArray SettingsManager::windowState() const
{
    return m_windowState;
}

QByteArray SettingsManager::mainSplitterState() const
{
    return m_mainSplitterState;
}

QByteArray SettingsManager::centerSplitterState() const
{
    return m_centerSplitterState;
}

void SettingsManager::saveSession(const QStringList &openFiles,
                                  int currentTab,
                                  const QByteArray &geometry,
                                  const QByteArray &windowState,
                                  const QByteArray &mainSplitterState,
                                  const QByteArray &centerSplitterState)
{
    m_sessionOpenFiles = openFiles;
    m_sessionCurrentTab = currentTab;
    m_windowGeometry = geometry;
    m_windowState = windowState;
    m_mainSplitterState = mainSplitterState;
    m_centerSplitterState = centerSplitterState;

    QSettings settings(configFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("session/openFiles"), openFiles);
    settings.setValue(QStringLiteral("session/currentTab"), currentTab);
    settings.setValue(QStringLiteral("session/geometry"), geometry);
    settings.setValue(QStringLiteral("session/windowState"), windowState);
    settings.setValue(QStringLiteral("session/mainSplitter"), mainSplitterState);
    settings.setValue(QStringLiteral("session/centerSplitter"), centerSplitterState);
    settings.sync();
}
