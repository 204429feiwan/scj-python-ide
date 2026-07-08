#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>

class QComboBox;
class QDialogButtonBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QTabWidget;

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);

signals:
    void appearanceSettingsChanged();

private slots:
    void onSaveClicked();
    void retranslateUi();

private:
    void loadValues();

    QTabWidget *m_tabWidget = nullptr;
    QDialogButtonBox *m_buttonBox = nullptr;
    QFormLayout *m_generalForm = nullptr;
    QComboBox *m_themeCombo = nullptr;
    QComboBox *m_languageCombo = nullptr;
    QComboBox *m_encodingCombo = nullptr;
    QLineEdit *m_aiApiKeyEdit = nullptr;
    QLineEdit *m_aiBaseUrlEdit = nullptr;
    QLineEdit *m_aiModelEdit = nullptr;
    QLabel *m_pathLabel = nullptr;
    QLabel *m_aiIntroLabel = nullptr;
};

#endif // SETTINGSDIALOG_H
