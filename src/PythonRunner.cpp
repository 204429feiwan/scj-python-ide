#include "PythonRunner.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QTimer>
#include <algorithm>

namespace {

QString decodeProcessOutput(const QByteArray &data)
{
    if (data.isEmpty()) {
        return {};
    }

    QString text = QString::fromUtf8(data);
    if (text.contains(QChar::ReplacementCharacter)) {
        text = QString::fromLocal8Bit(data);
    }
    return text;
}

} // namespace

PythonRunner::PythonRunner(QObject *parent)
    : QObject(parent)
{
}

bool PythonRunner::isPythonAvailable()
{
    return PythonRuntime::isAvailable();
}

PythonResolveResult PythonRunner::currentPython()
{
    return PythonRuntime::resolve();
}

QString PythonRunner::formatPythonDebugInfo()
{
    return PythonRuntime::formatDebugInfo(PythonRuntime::resolve());
}

bool PythonRunner::ensurePythonReady()
{
    m_python = PythonRuntime::resolve();
    return !m_python.executable.isEmpty();
}

bool PythonRunner::isRunning() const
{
    return m_running;
}

void PythonRunner::runFile(const QString &filePath,
                          const QString &workspaceDirectory,
                          PythonRunMode mode,
                          const QList<int> &breakLines)
{
    if (m_running) {
        stop();
    }

    setDebugging(mode == PythonRunMode::Debug);

    if (!ensurePythonReady()) {
        emit errorReceived(
            QStringLiteral("未找到 Python 解释器。\n\n"
                           "请将 Windows Embeddable Python 解压到以下任一位置：\n"
                           "· 程序目录/python/python.exe\n"
                           "· 项目根目录/python/python.exe\n\n"
                           "或在 config/settings.ini 中配置 python/customPath。"));
        setDebugging(false);
        emit finished(-1);
        return;
    }

    emit outputReceived(PythonRuntime::formatDebugInfo(m_python) + QStringLiteral("\n"));

    const QFileInfo scriptInfo(filePath);
    if (!scriptInfo.exists() || !scriptInfo.isFile()) {
        emit errorReceived(QStringLiteral("无法运行：文件不存在\n%1").arg(filePath));
        setDebugging(false);
        emit finished(-1);
        return;
    }

    const QString scriptPath = QDir::toNativeSeparators(scriptInfo.absoluteFilePath());
    QStringList arguments;

    if (mode == PythonRunMode::Debug) {
        arguments << QStringLiteral("-u") << QStringLiteral("-m") << QStringLiteral("pdb");
        QList<int> lines = breakLines;
        std::sort(lines.begin(), lines.end());
        lines.erase(std::unique(lines.begin(), lines.end()), lines.end());
        for (int line : lines) {
            if (line > 0) {
                arguments << QStringLiteral("-c") << QStringLiteral("break %1").arg(line);
            }
        }
        if (!lines.isEmpty()) {
            arguments << QStringLiteral("-c") << QStringLiteral("continue");
        }
        arguments << scriptPath;
    } else {
        arguments << QStringLiteral("-u") << scriptPath;
    }

    if (!startScript(filePath, workspaceDirectory, arguments)) {
        setDebugging(false);
        emit finished(-1);
    }
}

bool PythonRunner::startScript(const QString &filePath,
                               const QString &workspaceDirectory,
                               const QStringList &arguments)
{
    Q_UNUSED(filePath)

    const QFileInfo scriptInfo(arguments.isEmpty() ? filePath : arguments.last());
    QString workingDirectory = workspaceDirectory.trimmed();
    if (workingDirectory.isEmpty()) {
        workingDirectory = scriptInfo.absolutePath();
    }

    cleanupProcess();
    m_process = new QProcess(this);
    m_process->setProcessEnvironment(PythonRuntime::buildEnvironment(m_python));
    m_process->setProgram(m_python.executable);
    m_process->setArguments(arguments);
    m_process->setWorkingDirectory(workingDirectory);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);

    connect(m_process, &QProcess::readyReadStandardOutput, this, &PythonRunner::onReadyReadStdout);
    connect(m_process, &QProcess::readyReadStandardError, this, &PythonRunner::onReadyReadStderr);
    connect(m_process, &QProcess::finished, this, &PythonRunner::onProcessFinished);

    setRunning(true);
    m_process->start();

    if (!m_process->waitForStarted(3000)) {
        emit errorReceived(QStringLiteral("启动 Python 失败：%1").arg(m_process->errorString()));
        cleanupProcess();
        setRunning(false);
        return false;
    }

    return true;
}

void PythonRunner::writeToStdin(const QString &text)
{
    if (!m_process || m_process->state() != QProcess::Running) {
        return;
    }

    QByteArray data = text.toUtf8();
    if (!data.endsWith('\n')) {
        data.append('\n');
    }
    m_process->write(data);
}

void PythonRunner::stop()
{
    if (!m_process || m_process->state() == QProcess::NotRunning) {
        setRunning(false);
        setDebugging(false);
        return;
    }

    m_process->kill();
    if (!m_process->waitForFinished(2000)) {
        m_process->terminate();
        QTimer::singleShot(500, this, [this]() {
            if (m_process && m_process->state() != QProcess::NotRunning) {
                m_process->kill();
            }
        });
    }
}

void PythonRunner::onReadyReadStdout()
{
    if (!m_process) {
        return;
    }
    const QString text = decodeProcessOutput(m_process->readAllStandardOutput());
    if (!text.isEmpty()) {
        emit outputReceived(text);
    }
}

void PythonRunner::onReadyReadStderr()
{
    if (!m_process) {
        return;
    }
    const QString text = decodeProcessOutput(m_process->readAllStandardError());
    if (!text.isEmpty()) {
        emit errorReceived(text);
    }
}

void PythonRunner::onProcessFinished(int exitCode, QProcess::ExitStatus status)
{
    Q_UNUSED(status)
    cleanupProcess();
    setRunning(false);
    setDebugging(false);
    emit finished(exitCode);
}

void PythonRunner::setRunning(bool running)
{
    if (m_running == running) {
        return;
    }
    m_running = running;
    emit runningChanged(running);
}

void PythonRunner::setDebugging(bool debugging)
{
    if (m_debugging == debugging) {
        return;
    }
    m_debugging = debugging;
    emit debuggingChanged(debugging);
}

void PythonRunner::cleanupProcess()
{
    if (!m_process) {
        return;
    }
    m_process->disconnect(this);
    m_process->deleteLater();
    m_process = nullptr;
}
