#include "WorkspaceManager.h"

#include "SettingsManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace {

QString settingsFilePath()
{
    const QString configDir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("config"));
    QDir().mkpath(configDir);
    return QDir(configDir).filePath(QStringLiteral("settings.ini"));
}

bool looksLikeIdeSourceTree(const QString &absolutePath)
{
    const QDir dir(absolutePath);
    return QFileInfo(dir.filePath(QStringLiteral("CMakeLists.txt"))).isFile()
           && QFileInfo(dir.filePath(QStringLiteral("src/MainWindow.cpp"))).isFile();
}

QString findIdeSourceRootFrom(const QString &startPath)
{
    QDir dir(QDir(startPath).absolutePath());
    for (int depth = 0; depth < 8; ++depth) {
        if (looksLikeIdeSourceTree(dir.absolutePath())) {
            return dir.absolutePath();
        }
        if (!dir.cdUp()) {
            break;
        }
    }
    return {};
}

bool isUnderProjectsFolder(const QString &absolutePath)
{
    QDir dir(absolutePath);
    for (int depth = 0; depth < 8; ++depth) {
        if (dir.dirName().compare(QStringLiteral("projects"), Qt::CaseInsensitive) == 0) {
            return true;
        }
        if (!dir.cdUp()) {
            break;
        }
    }
    return false;
}

bool isBuildOutputDirectory(const QString &absolutePath)
{
    const QString lowerPath = absolutePath.toLower();
    const QString dirName = QFileInfo(absolutePath).fileName().toLower();
    return lowerPath.contains(QStringLiteral("cmake-build"))
           || dirName.startsWith(QStringLiteral("cmake-build"))
           || dirName == QStringLiteral("build")
           || dirName == QStringLiteral("out");
}

} // namespace

WorkspaceManager &WorkspaceManager::instance()
{
    static WorkspaceManager manager;
    return manager;
}

void WorkspaceManager::load()
{
    if (m_loaded) {
        return;
    }

    SettingsManager::instance().load();

    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    const QString saved = settings.value(QStringLiteral("workspace/lastPath")).toString().trimmed();
    if (isValidWorkspacePath(saved)) {
        m_workspacePath = QDir(saved).absolutePath();
    }

    m_loaded = true;
}

void WorkspaceManager::save()
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("workspace/lastPath"), m_workspacePath);
    settings.sync();
}

QString WorkspaceManager::workspacePath() const
{
    return m_workspacePath;
}

bool WorkspaceManager::hasWorkspace() const
{
    return !m_workspacePath.isEmpty() && isValidWorkspacePath(m_workspacePath);
}

bool WorkspaceManager::setWorkspace(const QString &path)
{
    if (path.isEmpty() || !isValidWorkspacePath(path)) {
        return false;
    }

    m_workspacePath = QDir(path).absolutePath();
    save();
    return true;
}

void WorkspaceManager::clear()
{
    m_workspacePath.clear();
    save();
}

bool WorkspaceManager::isForbiddenPath(const QString &path)
{
    if (path.isEmpty()) {
        return true;
    }

    const QString absolutePath = QDir(path).absolutePath();

    if (isBuildOutputDirectory(absolutePath)) {
        return true;
    }

    if (looksLikeIdeSourceTree(absolutePath)) {
        return true;
    }

    if (QFileInfo(QDir(absolutePath).filePath(QStringLiteral("CMakeLists.txt"))).isFile()) {
        return true;
    }

    const QString ideRoot = findIdeSourceRootFrom(QCoreApplication::applicationDirPath());
    if (!ideRoot.isEmpty()
        && absolutePath.startsWith(ideRoot, Qt::CaseInsensitive)
        && !isUnderProjectsFolder(absolutePath)) {
        return true;
    }

    return false;
}

bool WorkspaceManager::isValidWorkspacePath(const QString &path)
{
    if (path.isEmpty() || isForbiddenPath(path)) {
        return false;
    }

    const QFileInfo info(path);
    return info.exists() && info.isDir();
}

QString WorkspaceManager::suggestedOpenLocation()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir(appDir).filePath(QStringLiteral("../projects")),
        QDir(appDir).filePath(QStringLiteral("projects")),
        QDir::homePath(),
    };

    for (const QString &candidate : candidates) {
        const QString normalized = QDir(candidate).absolutePath();
        if (isValidWorkspacePath(normalized)) {
            return normalized;
        }
        if (QDir().mkpath(normalized)) {
            return normalized;
        }
    }

    return QDir::homePath();
}
