#ifndef OUTPUTPANEL_H
#define OUTPUTPANEL_H

#include <QColor>
#include <QWidget>

class ConsolePlainTextEdit;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTimer;

class OutputPanel : public QWidget
{
    Q_OBJECT

public:
    explicit OutputPanel(QWidget *parent = nullptr);

    void appendOutput(const QString &text);
    void appendError(const QString &text);
    void appendLog(const QString &text);
    void clearOutput();
    void clearLog();
    void clearForRun();
    void retranslateUi();
    void setRunInputEnabled(bool enabled);
    void setDebugControlsVisible(bool visible);
    void focusRunInput();
    void submitDebugCommand(const QString &command);

signals:
    void runInputSubmitted(const QString &line);

private slots:
    void onDebugContinue();
    void onDebugStepOver();
    void onDebugStepInto();
    void onDebugQuit();
    void flushBufferedText();

private:
    void appendText(QPlainTextEdit *view, const QString &text, const QColor &color);
    void queueProgramText(const QString &text, const QColor &color, bool isError);

    QTabWidget *m_tabs = nullptr;
    ConsolePlainTextEdit *m_outputView = nullptr;
    QPlainTextEdit *m_logView = nullptr;
    QWidget *m_toolBar = nullptr;
    QPushButton *m_clearOutputButton = nullptr;
    QWidget *m_debugBar = nullptr;
    QPushButton *m_debugContinueButton = nullptr;
    QPushButton *m_debugStepButton = nullptr;
    QPushButton *m_debugStepIntoButton = nullptr;
    QPushButton *m_debugQuitButton = nullptr;

    QTimer *m_flushTimer = nullptr;
    QString m_outputBuffer;
    QString m_errorBuffer;
};

#endif // OUTPUTPANEL_H
