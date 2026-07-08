#include "MainWindow.h"
#include "AiAssistantPanel.h"
#include "CodeEditor.h"
#include "FileEncoding.h"
#include "OutputPanel.h"
#include "ProjectExplorer.h"
#include "PythonRunner.h"
#include "PythonRuntime.h"
#include "SettingsDialog.h"
#include "SettingsManager.h"
#include "StyleManager.h"
#include "UiStrings.h"
#include "WorkspaceManager.h"
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QRegularExpression>
#include <QSplitter>
#include <QSizePolicy>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
namespace {
QAction *makeAction(QWidget *parent, const QString &text, const QKeySequence &shortcut = {})
{
    auto *action = new QAction(text, parent);
    if (!shortcut.isEmpty()) {
        action->setShortcut(shortcut);
    }
    return action;
}
void addToolbarButton(QToolBar *toolbar, QAction *action)
{
    auto *button = new QToolButton(toolbar);
    button->setDefaultAction(action);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    toolbar->addWidget(button);
}
QString formatFileSize(int bytes)
{
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }
    if (bytes < 1024 * 1024) {
        return QStringLiteral("%1 KB").arg(bytes / 1024);
    }
    return QStringLiteral("%1 MB").arg(bytes / (1024 * 1024));
}
bool isPythonFilePath(const QString &path)
{
    return path.endsWith(QStringLiteral(".py"), Qt::CaseInsensitive);
}
} // namespace
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setAcceptDrops(true);
    resize(1280, 800);
    setupUi();
    setupStatusBar();
    setupRunner();
    setupMenus();
    setupToolBar();
    setupEditorToolBar();
    connect(m_codeEditor, &CodeEditor::fileEncodingChanged, this, &MainWindow::updateEncodingMenuChecks);
    connect(m_codeEditor, &CodeEditor::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(m_codeEditor, &CodeEditor::currentEditorChanged, this, &MainWindow::updateStatusBar);
    updateRunUi(false);
    checkPythonEnvironment();
    initializeWorkspace();
    applyAppearanceSettings();
    retranslateUi();
    restoreSession();
    updateStatusBar();
    statusBar()->showMessage(UI("status.ready"));
}
void MainWindow::setupUi()
{
    m_projectExplorer = new ProjectExplorer(this);
    m_codeEditor = new CodeEditor(this);
    m_outputPanel = new OutputPanel(this);
    m_aiPanel = new AiAssistantPanel(this);
    m_centerSplitter = new QSplitter(Qt::Vertical, this);
    m_centerSplitter->setObjectName(QStringLiteral("centerSplitter"));
    m_centerSplitter->addWidget(m_codeEditor);
    m_centerSplitter->addWidget(m_outputPanel);
    m_centerSplitter->setStretchFactor(0, 3);
    m_centerSplitter->setStretchFactor(1, 1);
    m_centerSplitter->setSizes({560, 200});
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->setObjectName(QStringLiteral("mainSplitter"));
    m_mainSplitter->addWidget(m_projectExplorer);
    m_mainSplitter->addWidget(m_centerSplitter);
    m_mainSplitter->addWidget(m_aiPanel);
    m_mainSplitter->setStretchFactor(0, 0);
    m_mainSplitter->setStretchFactor(1, 1);
    m_mainSplitter->setStretchFactor(2, 0);
    m_mainSplitter->setSizes({240, 760, 280});
    setCentralWidget(m_mainSplitter);
    connect(m_projectExplorer, &ProjectExplorer::fileOpenRequested,
            this, &MainWindow::onOpenProjectFile);
    connect(m_codeEditor, &CodeEditor::sendToAiRequested,
            m_aiPanel, &AiAssistantPanel::receiveEditorContext);
    connect(m_aiPanel, &AiAssistantPanel::refreshContextRequested, this, [this]() {
        m_codeEditor->captureAiSelectionContext();
        m_aiPanel->setCodeContext(m_codeEditor->selectedText(), m_codeEditor->currentFilePath());
    }, Qt::DirectConnection);
    connect(m_aiPanel, &AiAssistantPanel::applyModificationRequested,
            m_codeEditor, &CodeEditor::applyAiSuggestion);
}

void MainWindow::setupStatusBar()
{
    m_statusCursorLabel = new QLabel(this);
    m_statusEncodingLabel = new QLabel(this);
    m_statusIndentLabel = new QLabel(this);
    m_statusFileSizeLabel = new QLabel(this);
    m_statusRunLabel = new QLabel(this);

    for (QLabel *label : {m_statusCursorLabel, m_statusEncodingLabel, m_statusIndentLabel,
                          m_statusFileSizeLabel, m_statusRunLabel}) {
        label->setObjectName(QStringLiteral("statusBarItem"));
        label->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
        statusBar()->addPermanentWidget(label);
    }
}

void MainWindow::updateStatusBar()
{
    if (!m_codeEditor) {
        return;
    }

    m_statusCursorLabel->setText(
        UI("status.cursor")
            .arg(m_codeEditor->currentLineNumber())
            .arg(m_codeEditor->currentColumnNumber()));
    m_statusEncodingLabel->setText(
        UI("status.encoding").arg(FileEncoding::displayName(m_codeEditor->fileEncoding())));
    m_statusIndentLabel->setText(UI("status.indent_spaces"));
    m_statusFileSizeLabel->setText(
        UI("status.file_size").arg(formatFileSize(m_codeEditor->fileSizeBytes())));
    m_statusRunLabel->setText(m_runStatusRunning ? UI("status.run_state_running")
                                                 : UI("status.run_state_idle"));
}
void MainWindow::setupRunner()
{
    m_pythonRunner = new PythonRunner(this);
    connect(m_pythonRunner, &PythonRunner::outputReceived,
            m_outputPanel, &OutputPanel::appendOutput);
    connect(m_pythonRunner, &PythonRunner::errorReceived,
            m_outputPanel, &OutputPanel::appendError);
    connect(m_pythonRunner, &PythonRunner::errorReceived,
            this, &MainWindow::onRunnerError);
    connect(m_pythonRunner, &PythonRunner::runningChanged,
            this, &MainWindow::updateRunUi);
    connect(m_pythonRunner, &PythonRunner::debuggingChanged, this, [this](bool debugging) {
        if (m_outputPanel) {
            m_outputPanel->setDebugControlsVisible(debugging && m_pythonRunner->isRunning());
        }
    });
    connect(m_pythonRunner, &PythonRunner::finished,
            this, &MainWindow::onRunFinished);
    connect(m_outputPanel, &OutputPanel::runInputSubmitted,
            m_pythonRunner, &PythonRunner::writeToStdin);
}
void MainWindow::setupEncodingMenu(QMenu *fileMenu)
{
    m_encodingMenu = fileMenu->addMenu(QString());
    for (const QString &encodingId : FileEncoding::supportedEncodingIds()) {
        auto *action = m_encodingMenu->addAction(FileEncoding::displayName(encodingId));
        action->setCheckable(true);
        action->setData(encodingId);
        connect(action, &QAction::triggered, this, &MainWindow::onEncodingSelected);
        m_encodingActions.append(action);
    }
    updateEncodingMenuChecks();
}
void MainWindow::setupAppearanceMenu(QMenu *viewMenu)
{
    auto *themeMenu = viewMenu->addMenu(QString());
    themeMenu->setObjectName(QStringLiteral("themeMenu"));
    m_themeDarkAction = themeMenu->addAction(QString());
    m_themeDarkAction->setCheckable(true);
    m_themeDarkAction->setData(QStringLiteral("dark"));
    m_themeLightAction = themeMenu->addAction(QString());
    m_themeLightAction->setCheckable(true);
    m_themeLightAction->setData(QStringLiteral("light"));
    m_themeKidsAction = themeMenu->addAction(QString());
    m_themeKidsAction->setCheckable(true);
    m_themeKidsAction->setData(QStringLiteral("kids"));
    auto *themeGroup = new QActionGroup(this);
    themeGroup->addAction(m_themeDarkAction);
    themeGroup->addAction(m_themeLightAction);
    themeGroup->addAction(m_themeKidsAction);
    connect(m_themeDarkAction, &QAction::triggered, this, &MainWindow::onThemeSelected);
    connect(m_themeLightAction, &QAction::triggered, this, &MainWindow::onThemeSelected);
    connect(m_themeKidsAction, &QAction::triggered, this, &MainWindow::onThemeSelected);
    viewMenu->addSeparator();
    auto *languageMenu = viewMenu->addMenu(QString());
    languageMenu->setObjectName(QStringLiteral("languageMenu"));
    m_langZhAction = languageMenu->addAction(QString());
    m_langZhAction->setCheckable(true);
    m_langZhAction->setData(QStringLiteral("zh"));
    m_langEnAction = languageMenu->addAction(QString());
    m_langEnAction->setCheckable(true);
    m_langEnAction->setData(QStringLiteral("en"));
    auto *languageGroup = new QActionGroup(this);
    languageGroup->addAction(m_langZhAction);
    languageGroup->addAction(m_langEnAction);
    connect(m_langZhAction, &QAction::triggered, this, &MainWindow::onLanguageSelected);
    connect(m_langEnAction, &QAction::triggered, this, &MainWindow::onLanguageSelected);
}
void MainWindow::setupMenus()
{
    m_fileMenu = menuBar()->addMenu(QString());
    m_newAction = makeAction(this, QString(), QKeySequence::New);
    m_openAction = makeAction(this, QString(), QKeySequence::Open);
    m_saveAction = makeAction(this, QString(), QKeySequence::Save);
    m_saveAsAction = makeAction(this, QString(), QKeySequence::SaveAs);
    m_closeTabAction = makeAction(this, QString(), QKeySequence::Close);
    m_openProjectAction = makeAction(this, QString());
    m_quitAction = makeAction(this, QString(), QKeySequence::Quit);
    m_fileMenu->addAction(m_newAction);
    m_fileMenu->addAction(m_openAction);
    m_fileMenu->addAction(m_saveAction);
    m_fileMenu->addAction(m_saveAsAction);
    m_fileMenu->addAction(m_closeTabAction);
    m_fileMenu->addSeparator();
    setupEncodingMenu(m_fileMenu);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_openProjectAction);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_quitAction);
    connect(m_newAction, &QAction::triggered, this, &MainWindow::onNewFile);
    connect(m_openAction, &QAction::triggered, this, &MainWindow::onOpenFile);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::onSaveFile);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::onSaveAsFile);
    connect(m_closeTabAction, &QAction::triggered, this, &MainWindow::onCloseTab);
    connect(m_openProjectAction, &QAction::triggered, this, [this]() { openWorkspaceFolder(false); });
    connect(m_quitAction, &QAction::triggered, qApp, &QApplication::quit);
    m_editMenu = menuBar()->addMenu(QString());
    m_undoAction = makeAction(this, QString(), QKeySequence::Undo);
    m_redoAction = makeAction(this, QString(), QKeySequence::Redo);
    m_cutAction = makeAction(this, QString(), QKeySequence::Cut);
    m_copyAction = makeAction(this, QString(), QKeySequence::Copy);
    m_pasteAction = makeAction(this, QString(), QKeySequence::Paste);
    m_findAction = makeAction(this, QString(), QKeySequence::Find);
    m_replaceAction = makeAction(this, QString(), QKeySequence::Replace);
    m_sendToAiAction = makeAction(this, QString(), QKeySequence(Qt::CTRL | Qt::Key_I));
    m_editMenu->addAction(m_undoAction);
    m_editMenu->addAction(m_redoAction);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_cutAction);
    m_editMenu->addAction(m_copyAction);
    m_editMenu->addAction(m_pasteAction);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_findAction);
    m_editMenu->addAction(m_replaceAction);
    m_editMenu->addAction(m_sendToAiAction);
    connect(m_undoAction, &QAction::triggered, this, [this]() { m_codeEditor->undo(); });
    connect(m_redoAction, &QAction::triggered, this, [this]() { m_codeEditor->redo(); });
    connect(m_cutAction, &QAction::triggered, this, [this]() { m_codeEditor->cut(); });
    connect(m_copyAction, &QAction::triggered, this, [this]() { m_codeEditor->copy(); });
    connect(m_pasteAction, &QAction::triggered, this, [this]() { m_codeEditor->paste(); });
    connect(m_findAction, &QAction::triggered, this, [this]() { m_codeEditor->showFind(); });
    connect(m_replaceAction, &QAction::triggered, this, [this]() { m_codeEditor->showReplace(); });
    connect(m_sendToAiAction, &QAction::triggered, m_codeEditor, &CodeEditor::requestSendToAi);
    m_viewMenu = menuBar()->addMenu(QString());
    m_explorerAction = makeAction(this, QString());
    m_outputAction = makeAction(this, QString());
    m_aiPanelAction = makeAction(this, QString());
    m_viewMenu->addAction(m_explorerAction);
    m_viewMenu->addAction(m_outputAction);
    m_viewMenu->addAction(m_aiPanelAction);
    m_viewMenu->addSeparator();
    setupAppearanceMenu(m_viewMenu);
    m_runMenu = menuBar()->addMenu(QString());
    m_runAction = makeAction(this, QString(), QKeySequence(Qt::Key_F5));
    m_stopAction = makeAction(this, QString(), QKeySequence(Qt::SHIFT | Qt::Key_F5));
    m_debugAction = makeAction(this, QString(), QKeySequence(Qt::Key_F6));
    m_debugBreakAction = makeAction(this, QString(), QKeySequence(Qt::SHIFT | Qt::Key_F6));
    m_toggleBreakpointAction = makeAction(this, QString(), QKeySequence(Qt::Key_F9));
    m_runMenu->addAction(m_runAction);
    m_runMenu->addAction(m_stopAction);
    m_runMenu->addSeparator();
    m_runMenu->addAction(m_toggleBreakpointAction);
    m_runMenu->addSeparator();
    m_runMenu->addAction(m_debugAction);
    m_runMenu->addAction(m_debugBreakAction);
    connect(m_runAction, &QAction::triggered, this, &MainWindow::onRun);
    connect(m_stopAction, &QAction::triggered, this, &MainWindow::onStop);
    connect(m_toggleBreakpointAction, &QAction::triggered, this, &MainWindow::onToggleBreakpoint);
    connect(m_debugAction, &QAction::triggered, this, &MainWindow::onDebug);
    connect(m_debugBreakAction, &QAction::triggered, this, &MainWindow::onDebugAtLine);
    m_toolsMenu = menuBar()->addMenu(QString());
    m_settingsAction = makeAction(this, QString());
    m_toolsMenu->addAction(m_settingsAction);
    connect(m_settingsAction, &QAction::triggered, this, &MainWindow::onOpenSettings);
    m_helpMenu = menuBar()->addMenu(QString());
    m_aboutAction = makeAction(this, QString());
    m_helpMenu->addAction(m_aboutAction);
}
void MainWindow::setupToolBar()
{
    m_mainToolbar = addToolBar(QString());
    m_mainToolbar->setObjectName(QStringLiteral("mainToolBar"));
    m_mainToolbar->setMovable(false);
    m_mainToolbar->setIconSize(QSize(20, 20));
    m_mainToolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    struct ToolItem {
        QString iconName;
        QString tipKey;
        QAction *action = nullptr;
    };
    ToolItem items[] = {
        {QStringLiteral("new_file"), QStringLiteral("action.new"), nullptr},
        {QStringLiteral("save"), QStringLiteral("action.save"), nullptr},
        {QStringLiteral("open_file"), QStringLiteral("action.open"), nullptr},
        {QStringLiteral("open_folder"), QStringLiteral("action.open_project"), nullptr},
        {QStringLiteral("run"), QStringLiteral("action.run"), m_runAction},
        {QStringLiteral("stop"), QStringLiteral("action.stop"), m_stopAction},
        {QStringLiteral("debug_bug"), QStringLiteral("action.debug"), m_debugAction},
    };
    for (ToolItem &item : items) {
        if (!item.action) {
            item.action = new QAction(StyleManager::icon(item.iconName), QString(), this);
        } else {
            item.action->setIcon(StyleManager::icon(item.iconName));
        }
        item.action->setObjectName(item.iconName);
        if (item.iconName == QStringLiteral("new_file")) {
            connect(item.action, &QAction::triggered, this, &MainWindow::onNewFile);
        } else if (item.iconName == QStringLiteral("save")) {
            connect(item.action, &QAction::triggered, this, &MainWindow::onSaveFile);
        } else if (item.iconName == QStringLiteral("open_file")) {
            connect(item.action, &QAction::triggered, this, &MainWindow::onOpenFile);
        } else if (item.iconName == QStringLiteral("open_folder")) {
            connect(item.action, &QAction::triggered, this, [this]() { openWorkspaceFolder(false); });
        }
        addToolbarButton(m_mainToolbar, item.action);
    }
}
void MainWindow::setupEditorToolBar()
{
    m_editorToolbar = addToolBar(QString());
    m_editorToolbar->setObjectName(QStringLiteral("editorToolBar"));
    m_editorToolbar->setMovable(false);
    m_autoCompleteAction = new QAction(this);
    auto *autoCompleteButton = new QToolButton(m_editorToolbar);
    autoCompleteButton->setDefaultAction(m_autoCompleteAction);
    autoCompleteButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_editorToolbar->addWidget(autoCompleteButton);
    connect(m_autoCompleteAction, &QAction::triggered, m_codeEditor, &CodeEditor::toggleAutoComplete);
    connect(m_codeEditor, &CodeEditor::autoCompleteEnabledChanged,
            this, &MainWindow::updateAutoCompleteButton);
    updateAutoCompleteButton(m_codeEditor->autoCompleteEnabled());
}
void MainWindow::retranslateUi()
{
    setWindowTitle(UI("app.title"));
    m_fileMenu->setTitle(UI("menu.file"));
    m_newAction->setText(UI("action.new"));
    m_openAction->setText(UI("action.open"));
    m_saveAction->setText(UI("action.save"));
    m_saveAsAction->setText(UI("action.save_as"));
    m_closeTabAction->setText(UI("action.close_tab"));
    m_openProjectAction->setText(UI("action.open_project"));
    m_quitAction->setText(UI("action.quit"));
    if (m_encodingMenu) {
        m_encodingMenu->setTitle(UI("menu.encoding"));
    }
    m_editMenu->setTitle(UI("menu.edit"));
    m_undoAction->setText(UI("action.undo"));
    m_redoAction->setText(UI("action.redo"));
    m_cutAction->setText(UI("action.cut"));
    m_copyAction->setText(UI("action.copy"));
    m_pasteAction->setText(UI("action.paste"));
    m_findAction->setText(UI("action.find"));
    m_replaceAction->setText(UI("action.replace"));
    m_sendToAiAction->setText(UI("action.send_ai"));
    m_viewMenu->setTitle(UI("menu.view"));
    m_explorerAction->setText(UI("action.explorer"));
    m_outputAction->setText(UI("action.output"));
    m_aiPanelAction->setText(UI("action.ai_panel"));
    if (auto *themeMenu = m_viewMenu->findChild<QMenu *>(QStringLiteral("themeMenu"))) {
        themeMenu->setTitle(UI("settings.theme"));
    }
    m_themeDarkAction->setText(UI("action.theme_dark"));
    m_themeLightAction->setText(UI("action.theme_light"));
    m_themeKidsAction->setText(UI("action.theme_kids"));
    if (auto *languageMenu = m_viewMenu->findChild<QMenu *>(QStringLiteral("languageMenu"))) {
        languageMenu->setTitle(UI("settings.language"));
    }
    m_langZhAction->setText(UI("action.lang_zh"));
    m_langEnAction->setText(UI("action.lang_en"));
    m_runMenu->setTitle(UI("menu.run"));
    m_runAction->setText(UI("action.run"));
    m_stopAction->setText(UI("action.stop"));
    m_debugAction->setText(UI("action.debug"));
    if (m_debugBreakAction) {
        m_debugBreakAction->setText(UI("action.debug_break"));
        m_debugBreakAction->setToolTip(UI("action.debug_break_tip"));
    }
    if (m_toggleBreakpointAction) {
        m_toggleBreakpointAction->setText(UI("action.toggle_breakpoint"));
        m_toggleBreakpointAction->setToolTip(UI("action.toggle_breakpoint_tip"));
    }
    m_toolsMenu->setTitle(UI("menu.tools"));
    m_settingsAction->setText(UI("action.settings"));
    m_helpMenu->setTitle(UI("menu.help"));
    m_aboutAction->setText(UI("action.about"));
    if (m_mainToolbar) {
        m_mainToolbar->setWindowTitle(UI("toolbar.main"));
    }
    if (m_editorToolbar) {
        m_editorToolbar->setWindowTitle(UI("toolbar.editor"));
    }
    for (QAction *action : m_mainToolbar->actions()) {
        const QString name = action->objectName();
        if (name == QStringLiteral("new_file")) {
            action->setToolTip(UI("action.new_tip"));
        } else if (name == QStringLiteral("save")) {
            action->setToolTip(UI("action.save_tip"));
        } else if (name == QStringLiteral("open_file")) {
            action->setToolTip(UI("action.open_tip"));
        } else if (name == QStringLiteral("open_folder")) {
            action->setToolTip(UI("action.open_project_tip"));
        } else if (name == QStringLiteral("run")) {
            action->setToolTip(UI("action.run_tip"));
        } else if (name == QStringLiteral("stop")) {
            action->setToolTip(UI("action.stop_tip"));
        } else if (name == QStringLiteral("debug_bug")) {
            action->setToolTip(UI("action.debug_tip"));
        }
    }
    m_runAction->setToolTip(UI("action.run_tip"));
    m_stopAction->setToolTip(UI("action.stop_tip"));
    m_debugAction->setToolTip(UI("action.debug_tip"));
    m_autoCompleteAction->setToolTip(UI("editor.autocomplete_tip"));
    m_settingsAction->setToolTip(UI("action.settings_tip"));
    updateAutoCompleteButton(m_codeEditor->autoCompleteEnabled());
    updateStatusBar();
    m_codeEditor->retranslateUi();
    m_outputPanel->retranslateUi();
    SettingsManager::instance().load();
    m_themeDarkAction->setChecked(SettingsManager::instance().uiTheme() == QStringLiteral("dark"));
    m_themeLightAction->setChecked(SettingsManager::instance().uiTheme() == QStringLiteral("light"));
    m_themeKidsAction->setChecked(SettingsManager::instance().uiTheme() == QStringLiteral("kids"));
    m_langZhAction->setChecked(SettingsManager::instance().uiLanguage() == QStringLiteral("zh"));
    m_langEnAction->setChecked(SettingsManager::instance().uiLanguage() == QStringLiteral("en"));
}
void MainWindow::applyAppearanceSettings()
{
    SettingsManager::instance().load();
    UiStrings::setLanguage(SettingsManager::instance().uiLanguage());
    StyleManager::applyTheme(qApp, StyleManager::themeFromString(SettingsManager::instance().uiTheme()));
    StyleManager::applyUIFont(qApp);
    m_codeEditor->applyTheme();
    m_outputPanel->retranslateUi();
    if (m_aiPanel) {
        m_aiPanel->refreshMessageThemeStyles();
    }
    refreshToolbarIcons();
}
void MainWindow::refreshToolbarIcons()
{
    if (m_mainToolbar) {
        for (QAction *action : m_mainToolbar->actions()) {
            const QString name = action->objectName();
            if (!name.isEmpty()) {
                action->setIcon(StyleManager::icon(name));
            }
        }
    }
}
void MainWindow::updateEncodingMenuChecks()
{
    const QString current = m_codeEditor->fileEncoding();
    for (QAction *action : m_encodingActions) {
        action->setChecked(action->data().toString() == current);
    }
}
void MainWindow::onEncodingSelected()
{
    auto *action = qobject_cast<QAction *>(sender());
    if (!action) {
        return;
    }
    const QString encodingId = action->data().toString();
    if (!m_codeEditor->reloadWithEncoding(encodingId)) {
        QMessageBox::warning(
            this,
            UI("error.open_failed"),
            UI("error.open_failed_msg").arg(m_codeEditor->currentFilePath()));
        return;
    }
    updateEncodingMenuChecks();
}
void MainWindow::onThemeSelected()
{
    auto *action = qobject_cast<QAction *>(sender());
    if (!action) {
        return;
    }
    SettingsManager::instance().setUiTheme(action->data().toString());
    applyAppearanceSettings();
    retranslateUi();
}
void MainWindow::onLanguageSelected()
{
    auto *action = qobject_cast<QAction *>(sender());
    if (!action) {
        return;
    }
    SettingsManager::instance().setUiLanguage(action->data().toString());
    applyAppearanceSettings();
    retranslateUi();
}
void MainWindow::updateAutoCompleteButton(bool enabled)
{
    if (!m_autoCompleteAction) {
        return;
    }
    m_autoCompleteAction->setText(enabled ? UI("editor.autocomplete_on") : UI("editor.autocomplete_off"));
}
void MainWindow::updateRunUi(bool running)
{
    m_runStatusRunning = running;
    if (m_runAction) {
        m_runAction->setEnabled(!running);
    }
    if (m_stopAction) {
        m_stopAction->setEnabled(running);
    }
    if (m_debugAction) {
        m_debugAction->setEnabled(!running);
    }
    if (m_debugBreakAction) {
        m_debugBreakAction->setEnabled(!running);
    }
    if (m_toggleBreakpointAction) {
        m_toggleBreakpointAction->setEnabled(!running);
    }
    if (m_outputPanel) {
        m_outputPanel->setRunInputEnabled(running);
        m_outputPanel->setDebugControlsVisible(running && m_pythonRunner && m_pythonRunner->isDebugging());
    }
    updateStatusBar();
    statusBar()->showMessage(running ? UI("status.running") : UI("status.ready"));
}
bool MainWindow::prepareRunTarget(QString *scriptPath)
{
    if (!scriptPath) {
        return false;
    }
    if (!m_codeEditor->maybeSave(this, false)) {
        return false;
    }
    if (!m_codeEditor->hasFilePath()) {
        if (!m_codeEditor->saveAs(this)) {
            return false;
        }
    }
    *scriptPath = m_codeEditor->currentFilePath();
    if (scriptPath->isEmpty()) {
        QMessageBox::warning(this, UI("error.cannot_run"), UI("error.save_before_run"));
        return false;
    }
    return true;
}
void MainWindow::onNewFile()
{
    m_codeEditor->newFile();
    updateEncodingMenuChecks();
    updateStatusBar();
}
void MainWindow::onOpenFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        UI("dialog.open_file"),
        m_projectExplorer->hasWorkspace()
            ? m_projectExplorer->workspacePath()
            : WorkspaceManager::suggestedOpenLocation(),
        UI("filter.python"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_codeEditor->openFileInTab(path)) {
        QMessageBox::warning(this, UI("error.open_failed"), UI("error.open_failed_msg").arg(path));
        return;
    }
    updateEncodingMenuChecks();
    updateStatusBar();
    m_projectExplorer->revealFile(QFileInfo(path).absoluteFilePath());
}
void MainWindow::onSaveFile()
{
    if (!m_codeEditor->save()) {
        return;
    }
    const QString fileName = QFileInfo(m_codeEditor->currentFilePath()).fileName();
    statusBar()->showMessage(UI("status.saved").arg(fileName), 3000);
    updateStatusBar();
    QMessageBox::information(this, UI("info.save_success"), UI("info.save_success_msg").arg(fileName));
}
void MainWindow::onSaveAsFile()
{
    if (m_codeEditor->saveAs(this)) {
        const QString fileName = QFileInfo(m_codeEditor->currentFilePath()).fileName();
        statusBar()->showMessage(UI("status.saved").arg(fileName), 3000);
        updateStatusBar();
        QMessageBox::information(this, UI("info.save_success"), UI("info.save_success_msg").arg(fileName));
    }
}

void MainWindow::onCloseTab()
{
    m_codeEditor->closeCurrentTab(this);
    updateEncodingMenuChecks();
    updateStatusBar();
}
void MainWindow::onOpenSettings()
{
    SettingsDialog dialog(this);
    connect(&dialog, &SettingsDialog::appearanceSettingsChanged, this, [this]() {
        applyAppearanceSettings();
        retranslateUi();
        updateEncodingMenuChecks();
    });
    dialog.exec();
}
void MainWindow::initializeWorkspace()
{
    WorkspaceManager::instance().load();
    if (WorkspaceManager::instance().hasWorkspace()) {
        m_projectExplorer->setWorkspacePath(WorkspaceManager::instance().workspacePath());
        statusBar()->showMessage(
            UI("status.workspace").arg(m_projectExplorer->workspacePath()),
            5000);
        return;
    }
    openWorkspaceFolder(true);
}
bool MainWindow::openWorkspaceFolder(bool promptIfCancelled)
{
    const QString path = QFileDialog::getExistingDirectory(
        this,
        UI("dialog.open_project"),
        WorkspaceManager::suggestedOpenLocation());
    if (path.isEmpty()) {
        if (promptIfCancelled) {
            QMessageBox::information(this, UI("info.no_workspace"), UI("info.no_workspace_msg"));
        }
        return false;
    }
    if (WorkspaceManager::isForbiddenPath(path)) {
        QMessageBox::warning(this, UI("error.bad_workspace"), UI("error.bad_workspace_msg"));
        return false;
    }
    if (!WorkspaceManager::instance().setWorkspace(path)) {
        QMessageBox::warning(this, UI("error.open_failed"), UI("error.open_failed_msg").arg(path));
        return false;
    }
    m_projectExplorer->setWorkspacePath(path);
    statusBar()->showMessage(UI("status.workspace").arg(path), 5000);
    return true;
}
bool MainWindow::ensureWorkspaceForRun()
{
    if (m_projectExplorer->hasWorkspace()) {
        return true;
    }
    QMessageBox::information(this, UI("info.need_project"), UI("info.need_project_msg"));
    return openWorkspaceFolder(false);
}
void MainWindow::checkPythonEnvironment()
{
    PythonRuntime::initialize();
    const PythonResolveResult pythonInfo = PythonRuntime::resolve();
    m_outputPanel->appendLog(PythonRuntime::formatDebugInfo(pythonInfo));
    if (pythonInfo.executable.isEmpty()) {
        statusBar()->showMessage(UI("status.no_python"), 8000);
        return;
    }
    statusBar()->showMessage(
        UI("status.python_info").arg(pythonInfo.executable, pythonInfo.sourceLabel),
        8000);
}
bool MainWindow::ensurePythonForRun()
{
    const PythonResolveResult pythonInfo = PythonRuntime::resolve();
    m_outputPanel->appendLog(PythonRuntime::formatDebugInfo(pythonInfo));
    if (!pythonInfo.executable.isEmpty()) {
        return true;
    }
    QMessageBox::warning(this, UI("error.no_python"), UI("error.no_python_msg"));
    m_outputPanel->appendError(UI("log.run_failed_python"));
    return false;
}
void MainWindow::onRun()
{
    if (!ensureWorkspaceForRun()) {
        return;
    }
    if (!ensurePythonForRun()) {
        return;
    }
    QString scriptPath;
    if (!prepareRunTarget(&scriptPath)) {
        return;
    }
    m_codeEditor->clearErrorLine();
    m_outputPanel->clearForRun();
    m_outputPanel->appendLog(UI("log.run_start").arg(QFileInfo(scriptPath).fileName()));
    m_outputPanel->appendLog(UI("log.workdir").arg(m_projectExplorer->workspacePath()));
    m_debugSessionActive = false;
    m_pythonRunner->runFile(scriptPath, m_projectExplorer->workspacePath());
}
void MainWindow::onDebug()
{
    startDebugSession(m_codeEditor->breakpoints());
}

void MainWindow::onDebugAtLine()
{
    startDebugSession({m_codeEditor->currentLineNumber()});
}

void MainWindow::onToggleBreakpoint()
{
    m_codeEditor->toggleBreakpointAtCurrentLine();
}

void MainWindow::startDebugSession(const QList<int> &breakLines)
{
    if (!ensureWorkspaceForRun()) {
        return;
    }
    if (!ensurePythonForRun()) {
        return;
    }
    QString scriptPath;
    if (!prepareRunTarget(&scriptPath)) {
        return;
    }

    m_codeEditor->clearErrorLine();
    m_outputPanel->clearForRun();
    const QString fileName = QFileInfo(scriptPath).fileName();
    if (breakLines.isEmpty()) {
        m_outputPanel->appendLog(UI("log.debug_start").arg(fileName));
    } else {
        QStringList lineTexts;
        for (int line : breakLines) {
            lineTexts << QString::number(line);
        }
        m_outputPanel->appendLog(
            UI("log.debug_start_breaks").arg(fileName, lineTexts.join(QStringLiteral(", "))));
    }
    m_outputPanel->appendLog(UI("log.workdir").arg(m_projectExplorer->workspacePath()));
    m_outputPanel->appendLog(UI("log.debug_hint"));
    m_debugSessionActive = true;
    m_pythonRunner->runFile(scriptPath, m_projectExplorer->workspacePath(), PythonRunMode::Debug, breakLines);
}
void MainWindow::onStop()
{
    if (!m_pythonRunner->isRunning()) {
        return;
    }
    m_outputPanel->appendLog(UI("log.user_stop"));
    m_pythonRunner->stop();
}
void MainWindow::onRunFinished(int exitCode)
{
    if (m_outputPanel) {
        m_outputPanel->setDebugControlsVisible(false);
        m_outputPanel->appendLog(m_debugSessionActive ? UI("log.debug_end").arg(exitCode)
                                                      : UI("log.run_end").arg(exitCode));
    }
    m_debugSessionActive = false;
    updateStatusBar();
    statusBar()->showMessage(
        exitCode == 0 ? UI("status.run_done") : UI("status.run_error"),
        3000);

    if (exitCode == 0) {
        QMessageBox::information(this, UI("info.run_success"), UI("info.run_success_msg"));
    } else {
        QMessageBox::warning(this, UI("info.run_failed"), UI("info.run_failed_msg").arg(exitCode));
    }
}

void MainWindow::onRunnerError(const QString &text)
{
    tryNavigateToTraceback(text);
}

bool MainWindow::tryNavigateToTraceback(const QString &text)
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(File \"([^\"]+)\", line (\d+))"));
    const QRegularExpressionMatch match = pattern.match(text);
    if (!match.hasMatch()) {
        return false;
    }

    const QString filePath = match.captured(1);
    const int lineNumber = match.captured(2).toInt();
    if (lineNumber <= 0) {
        return false;
    }

    m_codeEditor->navigateToError(QFileInfo(filePath).absoluteFilePath(), lineNumber);
    updateStatusBar();
    return true;
}
void MainWindow::onOpenProjectFile(const QString &filePath)
{
    if (!m_codeEditor->openFileInTab(filePath)) {
        QMessageBox::warning(this, UI("error.open_failed"), UI("error.open_failed_msg").arg(filePath));
        return;
    }
    updateEncodingMenuChecks();
    updateStatusBar();
    m_projectExplorer->revealFile(filePath);
}

void MainWindow::saveSession()
{
    SettingsManager::instance().saveSession(
        m_codeEditor->openFilePaths(),
        m_codeEditor->currentTabIndex(),
        saveGeometry(),
        saveState(),
        m_mainSplitter->saveState(),
        m_centerSplitter->saveState());
}

void MainWindow::restoreSession()
{
    SettingsManager::instance().load();
    const QByteArray geometry = SettingsManager::instance().windowGeometry();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    const QByteArray windowState = SettingsManager::instance().windowState();
    if (!windowState.isEmpty()) {
        restoreState(windowState);
    }
    const QByteArray mainSplitter = SettingsManager::instance().mainSplitterState();
    if (!mainSplitter.isEmpty()) {
        m_mainSplitter->restoreState(mainSplitter);
    }
    const QByteArray centerSplitter = SettingsManager::instance().centerSplitterState();
    if (!centerSplitter.isEmpty()) {
        m_centerSplitter->restoreState(centerSplitter);
    }

    const QStringList openFiles = SettingsManager::instance().sessionOpenFiles();
    if (!openFiles.isEmpty()) {
        m_codeEditor->restoreSession(openFiles, SettingsManager::instance().sessionCurrentTab());
        updateEncodingMenuChecks();
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_codeEditor->maybeSaveAll(this)) {
        event->ignore();
        return;
    }
    saveSession();
    event->accept();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        return;
    }

    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile() && isPythonFilePath(url.toLocalFile())) {
            event->acceptProposedAction();
            return;
        }
    }
}

void MainWindow::dropEvent(QDropEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        return;
    }

    bool opened = false;
    for (const QUrl &url : event->mimeData()->urls()) {
        if (!url.isLocalFile()) {
            continue;
        }
        const QString path = url.toLocalFile();
        if (!isPythonFilePath(path)) {
            continue;
        }
        if (m_codeEditor->openFileInTab(path)) {
            opened = true;
        }
    }

    if (opened) {
        event->acceptProposedAction();
        updateEncodingMenuChecks();
        updateStatusBar();
    }
}
