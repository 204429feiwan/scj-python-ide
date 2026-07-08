#ifndef PYTHONRUNTIME_H
#define PYTHONRUNTIME_H

#include <QProcessEnvironment>
#include <QString>

enum class PythonSource {
    None,
    Bundled,
    SystemPath,
    UserConfigured,
};

struct PythonResolveResult {
    QString executable;
    PythonSource source = PythonSource::None;
    QString sourceLabel;
};

class PythonRuntime
{
public:
    static void initialize();

    static PythonResolveResult resolve();
    static QString pythonExecutable();
    static PythonSource source();
    static QString sourceLabel();
    static bool isAvailable();

    static QProcessEnvironment buildEnvironment(const PythonResolveResult &resolved);

    static QString formatDebugInfo(const PythonResolveResult &resolved);

private:
    PythonRuntime() = delete;

    static bool isValidPythonExe(const QString &path);
    static bool isEmbeddableLayout(const QString &pythonDir);
    static QStringList bundledSearchPaths();
    static PythonResolveResult tryBundled();
    static PythonResolveResult tryUserConfigured();
    static PythonResolveResult trySystemPath();

    static PythonResolveResult s_cached;
    static bool s_initialized;
};

#endif // PYTHONRUNTIME_H
