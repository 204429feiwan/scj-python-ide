#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QString>
#include <QStringList>

class SettingsManager
{
public:
    static SettingsManager &instance();

    static QString settingsFilePath();

    void load();
    void save();

    QString customPythonPath() const;
    void setCustomPythonPath(const QString &path);

    QString aiApiKey() const;
    void setAiApiKey(const QString &key);

    QString aiBaseUrl() const;
    void setAiBaseUrl(const QString &url);

    QString aiModel() const;
    void setAiModel(const QString &model);

    QString editorTabMode() const;
    void setEditorTabMode(const QString &mode);

    bool autoCompleteEnabled() const;
    void setAutoCompleteEnabled(bool enabled);

    QString defaultFileEncoding() const;
    void setDefaultFileEncoding(const QString &encoding);

    QString uiTheme() const;
    void setUiTheme(const QString &theme);

    QString uiLanguage() const;
    void setUiLanguage(const QString &language);

    QStringList sessionOpenFiles() const;
    int sessionCurrentTab() const;
    QByteArray windowGeometry() const;
    QByteArray windowState() const;
    QByteArray mainSplitterState() const;
    QByteArray centerSplitterState() const;

    void saveSession(const QStringList &openFiles,
                     int currentTab,
                     const QByteArray &geometry,
                     const QByteArray &windowState,
                     const QByteArray &mainSplitterState,
                     const QByteArray &centerSplitterState);

private:
    SettingsManager() = default;

    QString m_customPythonPath;
    QString m_aiApiKey;
    QString m_aiBaseUrl;
    QString m_aiModel;
    QString m_editorTabMode;
    bool m_autoCompleteEnabled = true;
    QString m_defaultFileEncoding = QStringLiteral("UTF-8");
    QString m_uiTheme = QStringLiteral("dark");
    QString m_uiLanguage = QStringLiteral("zh");
    QStringList m_sessionOpenFiles;
    int m_sessionCurrentTab = 0;
    QByteArray m_windowGeometry;
    QByteArray m_windowState;
    QByteArray m_mainSplitterState;
    QByteArray m_centerSplitterState;
    bool m_loaded = false;
};

#endif // SETTINGSMANAGER_H
