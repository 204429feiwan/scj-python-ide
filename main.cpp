#include <QApplication>
#include <QFont>

#include "AppConstants.h"
#include "MainWindow.h"
#include "PythonRuntime.h"
#include "SettingsManager.h"
#include "StyleManager.h"
#include "UiStrings.h"
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QString::fromUtf8(AppConstants::kAppName));
    app.setOrganizationName(QString::fromUtf8(AppConstants::kOrganization));

    SettingsManager::instance().load();
    UiStrings::loadFromSettings();
    StyleManager::applyThemeFromSettings(&app);
    StyleManager::applyUIFont(&app);

    PythonRuntime::initialize();

    MainWindow window;
    window.show();

    return QApplication::exec();
}
