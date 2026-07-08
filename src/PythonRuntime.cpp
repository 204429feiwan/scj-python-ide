#include "PythonRuntime.h"

#include "AppConstants.h"
#include "SettingsManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace {

QString normalizeExePath(const QString &path)
{
    return QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
}

} // namespace

PythonResolveResult PythonRuntime::s_cached {};
bool PythonRuntime::s_initialized = false;

void PythonRuntime::initialize()
{
    SettingsManager::instance().load();
    if (s_initialized) {
        return;
    }
    s_cached = resolve();
    s_initialized = true;
}

PythonResolveResult PythonRuntime::resolve()
{
    for (const auto &tryResolve : {tryBundled, trySystemPath, tryUserConfigured}) {
        const PythonResolveResult result = tryResolve();
        if (!result.executable.isEmpty()) {
            s_cached = result;
            return result;
        }
    }

    s_cached = {QString(), PythonSource::None, QStringLiteral("未找到")};
    return s_cached;
}

QString PythonRuntime::pythonExecutable()
{
    if (!s_initialized) {
        initialize();
    }
    return s_cached.executable;
}

PythonSource PythonRuntime::source()
{
    if (!s_initialized) {
        initialize();
    }
    return s_cached.source;
}

QString PythonRuntime::sourceLabel()
{
    if (!s_initialized) {
        initialize();
    }
    return s_cached.sourceLabel;
}

bool PythonRuntime::isAvailable()
{
    if (!s_initialized) {
        initialize();
    }
    return !s_cached.executable.isEmpty();
}

QString PythonRuntime::formatDebugInfo(const PythonResolveResult &resolved)
{
    if (resolved.executable.isEmpty()) {
        return QStringLiteral("[Python] 未找到可用的 Python 解释器");
    }

    const QString embeddableHint = isEmbeddableLayout(QFileInfo(resolved.executable).absolutePath())
                                       ? QStringLiteral("是（Embeddable）")
                                       : QStringLiteral("否");

    return QStringLiteral("[Python] 路径: %1\n[Python] 来源: %2\n[Python] Embeddable: %3")
        .arg(resolved.executable, resolved.sourceLabel, embeddableHint);
}

QProcessEnvironment PythonRuntime::buildEnvironment(const PythonResolveResult &resolved)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("PYTHONIOENCODING"), QStringLiteral("utf-8"));
    env.insert(QStringLiteral("PYTHONUTF8"), QStringLiteral("1"));

    if (resolved.executable.isEmpty()) {
        return env;
    }

    const QString pythonHome = QFileInfo(resolved.executable).absolutePath();
    const bool useIsolatedHome = resolved.source == PythonSource::Bundled
                                 || resolved.source == PythonSource::UserConfigured;

    if (useIsolatedHome && isEmbeddableLayout(pythonHome)) {
        env.insert(QStringLiteral("PYTHONHOME"), pythonHome);
        env.remove(QStringLiteral("PYTHONPATH"));
    }

    return env;
}

bool PythonRuntime::isValidPythonExe(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        return false;
    }

    const QString fileName = info.fileName().toLower();
    return fileName == QStringLiteral("python.exe")
           || fileName == QStringLiteral("python3.exe")
           || fileName.startsWith(QStringLiteral("python"));
}

bool PythonRuntime::isEmbeddableLayout(const QString &pythonDir)
{
    const QDir dir(pythonDir);
    const QStringList dlls = dir.entryList({QStringLiteral("python*.dll")}, QDir::Files);
    return !dlls.isEmpty();
}

QStringList PythonRuntime::bundledSearchPaths()
{
    QStringList candidates;
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString relPath = QString::fromUtf8(AppConstants::kBundledPythonRelPath);

    QDir dir(appDir);
    for (int depth = 0; depth < 5; ++depth) {
        candidates << normalizeExePath(dir.filePath(relPath));
        candidates << normalizeExePath(dir.filePath(QStringLiteral("runtime/python/python.exe")));
        if (!dir.cdUp()) {
            break;
        }
    }

    candidates.removeDuplicates();
    return candidates;
}

PythonResolveResult PythonRuntime::tryBundled()
{
    for (const QString &path : bundledSearchPaths()) {
        if (isValidPythonExe(path)) {
            return {path, PythonSource::Bundled, QStringLiteral("内置（./python/python.exe）")};
        }
    }
    return {};
}

PythonResolveResult PythonRuntime::tryUserConfigured()
{
    const QString customPath = SettingsManager::instance().customPythonPath();
    if (customPath.isEmpty()) {
        return {};
    }

    if (isValidPythonExe(customPath)) {
        return {normalizeExePath(customPath), PythonSource::UserConfigured,
                QStringLiteral("用户配置")};
    }

    const QString withExe = QDir(customPath).filePath(QStringLiteral("python.exe"));
    if (isValidPythonExe(withExe)) {
        return {normalizeExePath(withExe), PythonSource::UserConfigured,
                QStringLiteral("用户配置")};
    }

    return {};
}

PythonResolveResult PythonRuntime::trySystemPath()
{
    QString systemPython = QStandardPaths::findExecutable(QStringLiteral("python"));
    if (systemPython.isEmpty()) {
        systemPython = QStandardPaths::findExecutable(QStringLiteral("python3"));
    }

    if (isValidPythonExe(systemPython)) {
        return {normalizeExePath(systemPython), PythonSource::SystemPath,
                QStringLiteral("系统 PATH")};
    }

    return {};
}
