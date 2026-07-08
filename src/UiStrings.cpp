#include "UiStrings.h"

#include "SettingsManager.h"

#include <QHash>

namespace {

QString s_language = QStringLiteral("zh");

QString lookup(const QString &key)
{
    static const QHash<QString, QPair<QString, QString>> table = {
        {QStringLiteral("app.title"), {QStringLiteral("SCJ Python IDE"), QStringLiteral("SCJ Python IDE")}},
        {QStringLiteral("status.ready"), {QStringLiteral("就绪"), QStringLiteral("Ready")}},
        {QStringLiteral("status.running"), {QStringLiteral("正在运行…"), QStringLiteral("Running…")}},
        {QStringLiteral("status.saved"), {QStringLiteral("已保存：%1"), QStringLiteral("Saved: %1")}},
        {QStringLiteral("status.workspace"), {QStringLiteral("工作区：%1"), QStringLiteral("Workspace: %1")}},
        {QStringLiteral("status.run_done"), {QStringLiteral("运行完成"), QStringLiteral("Run finished")}},
        {QStringLiteral("status.run_error"), {QStringLiteral("运行结束（有错误）"), QStringLiteral("Run finished with errors")}},
        {QStringLiteral("status.no_python"), {QStringLiteral("未找到 Python 解释器"), QStringLiteral("Python interpreter not found")}},
        {QStringLiteral("status.python_info"), {QStringLiteral("Python: %1（%2）"), QStringLiteral("Python: %1 (%2)")}},
        {QStringLiteral("status.cursor"), {QStringLiteral("行 %1, 列 %2"), QStringLiteral("Ln %1, Col %2")}},
        {QStringLiteral("status.encoding"), {QStringLiteral("编码: %1"), QStringLiteral("Encoding: %1")}},
        {QStringLiteral("status.indent_spaces"), {QStringLiteral("空格: 4"), QStringLiteral("Spaces: 4")}},
        {QStringLiteral("status.file_size"), {QStringLiteral("大小: %1"), QStringLiteral("Size: %1")}},
        {QStringLiteral("status.run_state_running"), {QStringLiteral("运行中"), QStringLiteral("Running")}},
        {QStringLiteral("status.run_state_idle"), {QStringLiteral("空闲"), QStringLiteral("Idle")}},
        {QStringLiteral("menu.file"), {QStringLiteral("文件(&F)"), QStringLiteral("&File")}},
        {QStringLiteral("menu.edit"), {QStringLiteral("编辑(&E)"), QStringLiteral("&Edit")}},
        {QStringLiteral("menu.view"), {QStringLiteral("视图(&V)"), QStringLiteral("&View")}},
        {QStringLiteral("menu.run"), {QStringLiteral("运行(&R)"), QStringLiteral("&Run")}},
        {QStringLiteral("menu.tools"), {QStringLiteral("工具(&T)"), QStringLiteral("&Tools")}},
        {QStringLiteral("menu.help"), {QStringLiteral("帮助(&H)"), QStringLiteral("&Help")}},
        {QStringLiteral("menu.encoding"), {QStringLiteral("文件编码"), QStringLiteral("File Encoding")}},
        {QStringLiteral("action.new"), {QStringLiteral("新建文件"), QStringLiteral("New File")}},
        {QStringLiteral("action.open"), {QStringLiteral("打开文件…"), QStringLiteral("Open File…")}},
        {QStringLiteral("action.save"), {QStringLiteral("保存"), QStringLiteral("Save")}},
        {QStringLiteral("action.cancel"), {QStringLiteral("取消"), QStringLiteral("Cancel")}},
        {QStringLiteral("action.save_as"), {QStringLiteral("另存为…"), QStringLiteral("Save As…")}},
        {QStringLiteral("action.close_tab"), {QStringLiteral("关闭标签页"), QStringLiteral("Close Tab")}},
        {QStringLiteral("action.open_project"), {QStringLiteral("打开项目…"), QStringLiteral("Open Project…")}},
        {QStringLiteral("action.quit"), {QStringLiteral("退出"), QStringLiteral("Quit")}},
        {QStringLiteral("action.undo"), {QStringLiteral("撤销"), QStringLiteral("Undo")}},
        {QStringLiteral("action.redo"), {QStringLiteral("重做"), QStringLiteral("Redo")}},
        {QStringLiteral("action.cut"), {QStringLiteral("剪切"), QStringLiteral("Cut")}},
        {QStringLiteral("action.copy"), {QStringLiteral("复制"), QStringLiteral("Copy")}},
        {QStringLiteral("action.paste"), {QStringLiteral("粘贴"), QStringLiteral("Paste")}},
        {QStringLiteral("action.find"), {QStringLiteral("查找…"), QStringLiteral("Find…")}},
        {QStringLiteral("action.replace"), {QStringLiteral("替换…"), QStringLiteral("Replace…")}},
        {QStringLiteral("action.send_ai"), {QStringLiteral("发送到 AI"), QStringLiteral("Send to AI")}},
        {QStringLiteral("action.explorer"), {QStringLiteral("资源管理器"), QStringLiteral("Explorer")}},
        {QStringLiteral("action.output"), {QStringLiteral("输出面板"), QStringLiteral("Output Panel")}},
        {QStringLiteral("action.ai_panel"), {QStringLiteral("AI 助手"), QStringLiteral("AI Assistant")}},
        {QStringLiteral("action.run"), {QStringLiteral("运行"), QStringLiteral("Run")}},
        {QStringLiteral("action.stop"), {QStringLiteral("停止"), QStringLiteral("Stop")}},
        {QStringLiteral("action.debug"), {QStringLiteral("调试"), QStringLiteral("Debug")}},
        {QStringLiteral("action.debug_break"), {QStringLiteral("在光标行调试"), QStringLiteral("Debug at Cursor")}},
        {QStringLiteral("action.toggle_breakpoint"), {QStringLiteral("切换断点"), QStringLiteral("Toggle Breakpoint")}},
        {QStringLiteral("action.new_tip"), {QStringLiteral("新建文件 (Ctrl+N)"), QStringLiteral("New file (Ctrl+N)")}},
        {QStringLiteral("action.open_tip"), {QStringLiteral("打开文件 (Ctrl+O)"), QStringLiteral("Open file (Ctrl+O)")}},
        {QStringLiteral("action.save_tip"), {QStringLiteral("保存 (Ctrl+S)"), QStringLiteral("Save (Ctrl+S)")}},
        {QStringLiteral("action.open_project_tip"), {QStringLiteral("打开项目文件夹"), QStringLiteral("Open project folder")}},
        {QStringLiteral("action.run_tip"), {QStringLiteral("运行 (F5)"), QStringLiteral("Run (F5)")}},
        {QStringLiteral("action.stop_tip"), {QStringLiteral("停止运行 (Shift+F5)"), QStringLiteral("Stop (Shift+F5)")}},
        {QStringLiteral("action.debug_tip"), {QStringLiteral("调试：在已设断点处暂停；无断点则从首行开始 (F6)"),
                                              QStringLiteral("Debug: pause at breakpoints, or at first line if none (F6)")}},
        {QStringLiteral("action.debug_break_tip"), {QStringLiteral("仅在光标行设断点并调试 (Shift+F6)"),
                                                    QStringLiteral("Debug with a breakpoint at the cursor line (Shift+F6)")}},
        {QStringLiteral("action.toggle_breakpoint_tip"), {QStringLiteral("在当前行切换断点 (F9)"),
                                                          QStringLiteral("Toggle breakpoint on current line (F9)")}},
        {QStringLiteral("action.settings_tip"), {QStringLiteral("打开设置"), QStringLiteral("Open settings")}},
        {QStringLiteral("editor.breakpoint_gutter_tip"), {QStringLiteral("点击行号左侧切换断点"),
                                                          QStringLiteral("Click left of line numbers to toggle breakpoints")}},
        {QStringLiteral("action.settings"), {QStringLiteral("设置…"), QStringLiteral("Settings…")}},
        {QStringLiteral("action.about"), {QStringLiteral("关于 SCJ Python IDE"), QStringLiteral("About SCJ Python IDE")}},
        {QStringLiteral("action.theme_dark"), {QStringLiteral("深色主题"), QStringLiteral("Dark Theme")}},
        {QStringLiteral("action.theme_light"), {QStringLiteral("浅色主题"), QStringLiteral("Light Theme")}},
        {QStringLiteral("action.theme_kids"), {QStringLiteral("粉色童趣主题"), QStringLiteral("Kids Pink Theme")}},
        {QStringLiteral("action.lang_zh"), {QStringLiteral("中文"), QStringLiteral("Chinese")}},
        {QStringLiteral("action.lang_en"), {QStringLiteral("English"), QStringLiteral("English")}},
        {QStringLiteral("toolbar.main"), {QStringLiteral("主工具栏"), QStringLiteral("Main Toolbar")}},
        {QStringLiteral("toolbar.editor"), {QStringLiteral("编辑器工具栏"), QStringLiteral("Editor Toolbar")}},
        {QStringLiteral("editor.untitled"), {QStringLiteral("未命名"), QStringLiteral("Untitled")}},
        {QStringLiteral("editor.placeholder"), {QStringLiteral("# 在此编写 Python 代码"), QStringLiteral("# Write Python code here")}},
        {QStringLiteral("editor.tab_mode"), {QStringLiteral("Tab模式：%1"), QStringLiteral("Tab Mode: %1")}},
        {QStringLiteral("editor.tab_indent"), {QStringLiteral("缩进"), QStringLiteral("Indent")}},
        {QStringLiteral("editor.tab_snippet"), {QStringLiteral("片段"), QStringLiteral("Snippet")}},
        {QStringLiteral("editor.autocomplete_on"), {QStringLiteral("自动补全：开启"), QStringLiteral("Autocomplete: On")}},
        {QStringLiteral("editor.autocomplete_off"), {QStringLiteral("自动补全：关闭"), QStringLiteral("Autocomplete: Off")}},
        {QStringLiteral("editor.tab_mode_tip"), {QStringLiteral("切换 Tab 键行为：缩进（4空格）/ 片段（代码模板）"),
                                                 QStringLiteral("Toggle Tab: indent (4 spaces) / snippet templates")}},
        {QStringLiteral("editor.autocomplete_tip"), {QStringLiteral("开启/关闭自动补全"), QStringLiteral("Toggle autocomplete")}},
        {QStringLiteral("output.tab_output"), {QStringLiteral("输出"), QStringLiteral("Output")}},
        {QStringLiteral("output.tab_log"), {QStringLiteral("日志"), QStringLiteral("Log")}},
        {QStringLiteral("output.clear"), {QStringLiteral("清除输出"), QStringLiteral("Clear Output")}},
        {QStringLiteral("output.clear_tip"), {QStringLiteral("清除输出与日志"), QStringLiteral("Clear output and log")}},
        {QStringLiteral("output.placeholder"), {QStringLiteral("运行输出将显示在此处；程序等待输入时可直接在此键入并回车…"),
                                                QStringLiteral("Program output appears here. Type and press Enter when input is needed…")}},
        {QStringLiteral("output.log_placeholder"), {QStringLiteral("运行日志将显示在此处…"), QStringLiteral("Run log appears here…")}},
        {QStringLiteral("debug.continue"), {QStringLiteral("继续"), QStringLiteral("Continue")}},
        {QStringLiteral("debug.continue_tip"), {QStringLiteral("继续执行 (pdb: c)"), QStringLiteral("Continue (pdb: c)")}},
        {QStringLiteral("debug.step_over"), {QStringLiteral("单步"), QStringLiteral("Step Over")}},
        {QStringLiteral("debug.step_over_tip"), {QStringLiteral("单步跳过 (pdb: n)"), QStringLiteral("Step over (pdb: n)")}},
        {QStringLiteral("debug.step_into"), {QStringLiteral("步入"), QStringLiteral("Step Into")}},
        {QStringLiteral("debug.step_into_tip"), {QStringLiteral("单步进入 (pdb: s)"), QStringLiteral("Step into (pdb: s)")}},
        {QStringLiteral("debug.quit"), {QStringLiteral("退出调试"), QStringLiteral("Quit Debug")}},
        {QStringLiteral("debug.quit_tip"), {QStringLiteral("退出调试 (pdb: q)"), QStringLiteral("Quit debugger (pdb: q)")}},
        {QStringLiteral("settings.title"), {QStringLiteral("设置"), QStringLiteral("Settings")}},
        {QStringLiteral("settings.tab.general"), {QStringLiteral("常规"), QStringLiteral("General")}},
        {QStringLiteral("settings.tab.ai"), {QStringLiteral("AI 助手"), QStringLiteral("AI Assistant")}},
        {QStringLiteral("settings.theme"), {QStringLiteral("界面主题"), QStringLiteral("Theme")}},
        {QStringLiteral("settings.theme_dark"), {QStringLiteral("深色"), QStringLiteral("Dark")}},
        {QStringLiteral("settings.theme_light"), {QStringLiteral("浅色"), QStringLiteral("Light")}},
        {QStringLiteral("settings.theme_kids"), {QStringLiteral("粉色童趣（儿童）"), QStringLiteral("Kids Pink")}},
        {QStringLiteral("settings.language"), {QStringLiteral("界面语言"), QStringLiteral("Language")}},
        {QStringLiteral("settings.default_encoding"), {QStringLiteral("默认文件编码"), QStringLiteral("Default File Encoding")}},
        {QStringLiteral("settings.config_path"), {QStringLiteral("配置文件：%1"), QStringLiteral("Config file: %1")}},
        {QStringLiteral("settings.ai_intro"), {QStringLiteral("AI 配置会保存到本地 settings.ini，下次启动自动加载。"),
                                               QStringLiteral("AI settings are saved locally in settings.ini.")}},
        {QStringLiteral("settings.saved"), {QStringLiteral("已保存"), QStringLiteral("Saved")}},
        {QStringLiteral("settings.saved_msg"), {QStringLiteral("设置已保存到：\n%1"), QStringLiteral("Settings saved to:\n%1")}},
        {QStringLiteral("dialog.open_file"), {QStringLiteral("打开文件"), QStringLiteral("Open File")}},
        {QStringLiteral("dialog.save_as"), {QStringLiteral("另存为"), QStringLiteral("Save As")}},
        {QStringLiteral("dialog.open_project"), {QStringLiteral("选择 Python 项目文件夹"), QStringLiteral("Select Python Project Folder")}},
        {QStringLiteral("filter.python"), {QStringLiteral("Python 文件 (*.py);;所有文件 (*.*)"), QStringLiteral("Python Files (*.py);;All Files (*.*)")}},
        {QStringLiteral("error.open_failed"), {QStringLiteral("打开失败"), QStringLiteral("Open Failed")}},
        {QStringLiteral("error.open_failed_msg"), {QStringLiteral("无法打开文件：\n%1"), QStringLiteral("Cannot open file:\n%1")}},
        {QStringLiteral("error.save_failed"), {QStringLiteral("保存失败"), QStringLiteral("Save Failed")}},
        {QStringLiteral("error.save_failed_msg"), {QStringLiteral("无法写入文件：\n%1"), QStringLiteral("Cannot write file:\n%1")}},
        {QStringLiteral("error.cannot_run"), {QStringLiteral("无法运行"), QStringLiteral("Cannot Run")}},
        {QStringLiteral("error.save_before_run"), {QStringLiteral("请先保存 Python 文件后再运行。"), QStringLiteral("Save the Python file before running.")}},
        {QStringLiteral("warn.unsaved"), {QStringLiteral("未保存的更改"), QStringLiteral("Unsaved Changes")}},
        {QStringLiteral("warn.unsaved_msg"), {QStringLiteral("文件「%1」已修改，是否在运行前保存？"), QStringLiteral("File \"%1\" has changed. Save before running?")}},
        {QStringLiteral("warn.unsaved_close_msg"), {QStringLiteral("文件「%1」已修改，是否保存后再关闭？"), QStringLiteral("File \"%1\" has changed. Save before closing?")}},
        {QStringLiteral("info.save_success"), {QStringLiteral("保存成功"), QStringLiteral("Saved Successfully")}},
        {QStringLiteral("info.save_success_msg"), {QStringLiteral("文件已保存：%1"), QStringLiteral("File saved: %1")}},
        {QStringLiteral("info.run_success"), {QStringLiteral("运行成功"), QStringLiteral("Run Succeeded")}},
        {QStringLiteral("info.run_success_msg"), {QStringLiteral("脚本已成功执行。"), QStringLiteral("The script finished successfully.")}},
        {QStringLiteral("info.run_failed"), {QStringLiteral("运行失败"), QStringLiteral("Run Failed")}},
        {QStringLiteral("info.run_failed_msg"), {QStringLiteral("脚本执行失败，退出码 = %1。"), QStringLiteral("The script failed with exit code %1.")}},
        {QStringLiteral("info.no_workspace"), {QStringLiteral("未打开工作区"), QStringLiteral("No Workspace")}},
        {QStringLiteral("info.no_workspace_msg"), {QStringLiteral("请通过「文件 → 打开项目」选择你的 Python 项目文件夹。"),
                                                   QStringLiteral("Use File → Open Project to select your Python project folder.")}},
        {QStringLiteral("error.bad_workspace"), {QStringLiteral("无法作为工作区"), QStringLiteral("Invalid Workspace")}},
        {QStringLiteral("error.bad_workspace_msg"),
         {QStringLiteral("所选目录不能作为 Python 工作区。\n\n请勿选择 IDE 源码或 build 目录。\n\n请选择包含 .py 文件的项目文件夹。"),
          QStringLiteral("This folder cannot be used as a Python workspace.\n\nDo not select IDE source or build folders.\n\nChoose a folder with your .py project files.")}},
        {QStringLiteral("info.need_project"), {QStringLiteral("需要 Python 项目"), QStringLiteral("Python Project Required")}},
        {QStringLiteral("info.need_project_msg"), {QStringLiteral("请先打开一个 Python 项目文件夹，然后再运行代码。"),
                                                   QStringLiteral("Open a Python project folder before running code.")}},
        {QStringLiteral("error.no_python"), {QStringLiteral("未找到 Python"), QStringLiteral("Python Not Found")}},
        {QStringLiteral("error.no_python_msg"),
         {QStringLiteral("未找到 Python，无法运行。\n\n请将 Embeddable Python 放入 python/ 目录，或配置系统 PATH。"),
          QStringLiteral("Python not found.\n\nPlace Embeddable Python in python/ or configure PATH.")}},
        {QStringLiteral("log.run_start"), {QStringLiteral("开始运行 %1"), QStringLiteral("Running %1")}},
        {QStringLiteral("log.workdir"), {QStringLiteral("工作目录：%1"), QStringLiteral("Working directory: %1")}},
        {QStringLiteral("log.user_stop"), {QStringLiteral("用户停止运行"), QStringLiteral("Run stopped by user")}},
        {QStringLiteral("log.run_end"), {QStringLiteral("运行结束，退出码 = %1"), QStringLiteral("Run finished, exit code = %1")}},
        {QStringLiteral("log.debug_start"), {QStringLiteral("开始调试 %1（程序第一行暂停）"), QStringLiteral("Debugging %1 (pause at first line)")}},
        {QStringLiteral("log.debug_start_breaks"), {QStringLiteral("开始调试 %1（断点行：%2）"), QStringLiteral("Debugging %1 (breakpoints: %2)")}},
        {QStringLiteral("log.debug_start_break"), {QStringLiteral("开始调试 %1（断点行 %2）"), QStringLiteral("Debugging %1 (break at line %2)")}},
        {QStringLiteral("log.debug_hint"), {QStringLiteral("调试提示：点击行号可设断点；输出区可输入 pdb 命令，或使用下方按钮。"),
                                            QStringLiteral("Debug tip: click line numbers for breakpoints; type pdb commands in output or use buttons below.")}},
        {QStringLiteral("log.debug_end"), {QStringLiteral("调试结束，退出码 = %1"), QStringLiteral("Debug finished, exit code = %1")}},
        {QStringLiteral("log.run_failed_python"), {QStringLiteral("运行失败：未找到 Python 解释器。"), QStringLiteral("Run failed: Python not found.")}},
    };

    const auto it = table.constFind(key);
    if (it == table.constEnd()) {
        return key;
    }
    return s_language == QStringLiteral("en") ? it->second : it->first;
}

} // namespace

void UiStrings::loadFromSettings()
{
    SettingsManager::instance().load();
    s_language = SettingsManager::instance().uiLanguage();
    if (s_language != QStringLiteral("en")) {
        s_language = QStringLiteral("zh");
    }
}

void UiStrings::setLanguage(const QString &language)
{
    s_language = language == QStringLiteral("en") ? QStringLiteral("en") : QStringLiteral("zh");
}

QString UiStrings::language()
{
    return s_language;
}

QString UiStrings::tr(const char *key)
{
    return lookup(QString::fromUtf8(key));
}
