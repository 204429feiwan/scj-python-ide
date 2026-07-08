#ifndef PYTHONRUNNER_H
#define PYTHONRUNNER_H

#include <QObject>
#include <QString>
#include <QList>

#include "PythonRuntime.h"

class QProcess;

enum class PythonRunMode {
    Run,
    Debug,
};

class PythonRunner : public QObject
{
    Q_OBJECT

public:
    explicit PythonRunner(QObject *parent = nullptr);

    static bool isPythonAvailable();
    static PythonResolveResult currentPython();
    static QString formatPythonDebugInfo();

    bool isRunning() const;
    bool isDebugging() const { return m_debugging; }

    void runFile(const QString &filePath,
                 const QString &workspaceDirectory = {},
                 PythonRunMode mode = PythonRunMode::Run,
                 const QList<int> &breakLines = {});
    void stop();
    void writeToStdin(const QString &text);

signals:
    void outputReceived(const QString &text);
    void errorReceived(const QString &text);
    void runningChanged(bool running);
    void debuggingChanged(bool debugging);
    void finished(int exitCode);

private slots:
    void onProcessFinished(int exitCode, QProcess::ExitStatus status);
    void onReadyReadStdout();
    void onReadyReadStderr();

private:
    void setRunning(bool running);
    void setDebugging(bool debugging);
    void cleanupProcess();
    bool ensurePythonReady();
    bool startScript(const QString &filePath, const QString &workspaceDirectory, const QStringList &arguments);

    QProcess *m_process = nullptr;
    bool m_running = false;
    bool m_debugging = false;
    PythonResolveResult m_python;
};

#endif // PYTHONRUNNER_H
