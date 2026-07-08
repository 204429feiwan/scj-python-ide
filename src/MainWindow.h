#ifndef MAINWINDOW_H

#define MAINWINDOW_H



#include <QList>

#include <QByteArray>
#include <QMainWindow>

class AiAssistantPanel;

class CodeEditor;

class OutputPanel;

class ProjectExplorer;

class PythonRunner;

class QMenu;

class QSplitter;

class QAction;

class QToolBar;

class QLabel;



class MainWindow : public QMainWindow

{

    Q_OBJECT



public:

    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:

    void setupUi();

    void setupMenus();

    void setupToolBar();

    void setupEditorToolBar();

    void setupRunner();

    void setupStatusBar();

    void setupEncodingMenu(QMenu *fileMenu);

    void setupAppearanceMenu(QMenu *viewMenu);



    void retranslateUi();

    void applyAppearanceSettings();

    void refreshToolbarIcons();

    void updateEncodingMenuChecks();

    void updateRunUi(bool running);

    void updateStatusBar();

    void saveSession();

    void restoreSession();

    bool tryNavigateToTraceback(const QString &text);

    void updateAutoCompleteButton(bool enabled);

    bool prepareRunTarget(QString *scriptPath);



    void onNewFile();

    void onOpenFile();

    void onSaveFile();

    void onSaveAsFile();

    void onCloseTab();

    void onRun();

    void onDebug();

    void onDebugAtLine();

    void onToggleBreakpoint();

    void startDebugSession(const QList<int> &breakLines);

    void onStop();

    void onRunFinished(int exitCode);

    void onRunnerError(const QString &text);

    void onOpenProjectFile(const QString &filePath);

    void checkPythonEnvironment();

    bool ensurePythonForRun();

    void initializeWorkspace();

    bool openWorkspaceFolder(bool promptIfCancelled = false);

    bool ensureWorkspaceForRun();

    void onOpenSettings();

    void onEncodingSelected();

    void onThemeSelected();

    void onLanguageSelected();



    ProjectExplorer *m_projectExplorer = nullptr;

    CodeEditor *m_codeEditor = nullptr;

    OutputPanel *m_outputPanel = nullptr;

    AiAssistantPanel *m_aiPanel = nullptr;

    PythonRunner *m_pythonRunner = nullptr;



    QSplitter *m_mainSplitter = nullptr;

    QSplitter *m_centerSplitter = nullptr;

    QToolBar *m_mainToolbar = nullptr;

    QToolBar *m_editorToolbar = nullptr;



    QMenu *m_fileMenu = nullptr;

    QMenu *m_editMenu = nullptr;

    QMenu *m_viewMenu = nullptr;

    QMenu *m_runMenu = nullptr;

    QMenu *m_toolsMenu = nullptr;

    QMenu *m_helpMenu = nullptr;

    QMenu *m_encodingMenu = nullptr;



    QAction *m_newAction = nullptr;

    QAction *m_openAction = nullptr;

    QAction *m_saveAction = nullptr;

    QAction *m_saveAsAction = nullptr;

    QAction *m_closeTabAction = nullptr;

    QAction *m_openProjectAction = nullptr;

    QAction *m_quitAction = nullptr;

    QAction *m_undoAction = nullptr;

    QAction *m_redoAction = nullptr;

    QAction *m_cutAction = nullptr;

    QAction *m_copyAction = nullptr;

    QAction *m_pasteAction = nullptr;

    QAction *m_findAction = nullptr;

    QAction *m_replaceAction = nullptr;

    QAction *m_sendToAiAction = nullptr;

    QAction *m_explorerAction = nullptr;

    QAction *m_outputAction = nullptr;

    QAction *m_aiPanelAction = nullptr;

    QAction *m_themeDarkAction = nullptr;

    QAction *m_themeLightAction = nullptr;

    QAction *m_themeKidsAction = nullptr;

    QAction *m_langZhAction = nullptr;

    QAction *m_langEnAction = nullptr;

    QAction *m_runAction = nullptr;

    QAction *m_stopAction = nullptr;

    QAction *m_debugAction = nullptr;

    QAction *m_debugBreakAction = nullptr;

    QAction *m_toggleBreakpointAction = nullptr;

    QAction *m_settingsAction = nullptr;

    QAction *m_aboutAction = nullptr;

    QAction *m_autoCompleteAction = nullptr;

    bool m_debugSessionActive = false;

    bool m_runStatusRunning = false;

    QList<QAction *> m_encodingActions;

    QLabel *m_statusCursorLabel = nullptr;

    QLabel *m_statusEncodingLabel = nullptr;

    QLabel *m_statusIndentLabel = nullptr;

    QLabel *m_statusFileSizeLabel = nullptr;

    QLabel *m_statusRunLabel = nullptr;

};



#endif // MAINWINDOW_H

