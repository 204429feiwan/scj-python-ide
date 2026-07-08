#include "SettingsDialog.h"

#include "FileEncoding.h"
#include "SettingsManager.h"
#include "StyleManager.h"
#include "UiStrings.h"

#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("settingsDialog"));
    setModal(true);
    resize(560, 360);

    m_pathLabel = new QLabel(this);
    m_pathLabel->setObjectName(QStringLiteral("settingsPathLabel"));
    m_pathLabel->setWordWrap(true);
    m_pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto *generalTab = new QWidget(this);
    m_themeCombo = new QComboBox(generalTab);
    m_themeCombo->addItem(UI("settings.theme_dark"), QStringLiteral("dark"));
    m_themeCombo->addItem(UI("settings.theme_light"), QStringLiteral("light"));
    m_themeCombo->addItem(UI("settings.theme_kids"), QStringLiteral("kids"));

    m_languageCombo = new QComboBox(generalTab);
    m_languageCombo->addItem(UI("action.lang_zh"), QStringLiteral("zh"));
    m_languageCombo->addItem(UI("action.lang_en"), QStringLiteral("en"));

    m_encodingCombo = new QComboBox(generalTab);
    for (const QString &encodingId : FileEncoding::supportedEncodingIds()) {
        m_encodingCombo->addItem(FileEncoding::displayName(encodingId), encodingId);
    }

    m_generalForm = new QFormLayout(generalTab);
    m_generalForm->addRow(UI("settings.theme"), m_themeCombo);
    m_generalForm->addRow(UI("settings.language"), m_languageCombo);
    m_generalForm->addRow(UI("settings.default_encoding"), m_encodingCombo);

    auto *aiTab = new QWidget(this);
    m_aiIntroLabel = new QLabel(aiTab);
    m_aiIntroLabel->setWordWrap(true);

    m_aiApiKeyEdit = new QLineEdit(aiTab);
    m_aiApiKeyEdit->setPlaceholderText(QStringLiteral("DeepSeek / OpenAI API Key"));
    m_aiApiKeyEdit->setEchoMode(QLineEdit::Password);

    m_aiBaseUrlEdit = new QLineEdit(aiTab);
    m_aiBaseUrlEdit->setPlaceholderText(QStringLiteral("https://api.deepseek.com"));

    m_aiModelEdit = new QLineEdit(aiTab);
    m_aiModelEdit->setPlaceholderText(QStringLiteral("deepseek-chat"));

    auto *aiForm = new QFormLayout(aiTab);
    aiForm->addRow(m_aiIntroLabel);
    aiForm->addRow(QStringLiteral("API Key"), m_aiApiKeyEdit);
    aiForm->addRow(QStringLiteral("API URL"), m_aiBaseUrlEdit);
    aiForm->addRow(QStringLiteral("Model"), m_aiModelEdit);

    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName(QStringLiteral("settingsTabWidget"));
    m_tabWidget->addTab(generalTab, UI("settings.tab.general"));
    m_tabWidget->addTab(aiTab, UI("settings.tab.ai"));

    m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::onSaveClicked);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_pathLabel);
    layout->addWidget(m_tabWidget);
    layout->addWidget(m_buttonBox);

    retranslateUi();
    loadValues();
}

void SettingsDialog::retranslateUi()
{
    setWindowTitle(UI("settings.title"));
    m_pathLabel->setText(UI("settings.config_path").arg(SettingsManager::settingsFilePath()));
    m_aiIntroLabel->setText(UI("settings.ai_intro"));

    if (m_tabWidget && m_tabWidget->count() >= 2) {
        m_tabWidget->setTabText(0, UI("settings.tab.general"));
        m_tabWidget->setTabText(1, UI("settings.tab.ai"));
    }

    if (m_generalForm) {
        if (auto *label = qobject_cast<QLabel *>(m_generalForm->labelForField(m_themeCombo))) {
            label->setText(UI("settings.theme"));
        }
        if (auto *label = qobject_cast<QLabel *>(m_generalForm->labelForField(m_languageCombo))) {
            label->setText(UI("settings.language"));
        }
        if (auto *label = qobject_cast<QLabel *>(m_generalForm->labelForField(m_encodingCombo))) {
            label->setText(UI("settings.default_encoding"));
        }
    }

    if (m_buttonBox) {
        if (auto *saveButton = m_buttonBox->button(QDialogButtonBox::Save)) {
            saveButton->setText(UI("action.save"));
        }
        if (auto *cancelButton = m_buttonBox->button(QDialogButtonBox::Cancel)) {
            cancelButton->setText(UI("action.cancel"));
        }
    }

    const QString theme = m_themeCombo->currentData().toString();
    const QString language = m_languageCombo->currentData().toString();
    const QString encoding = m_encodingCombo->currentData().toString();

    m_themeCombo->blockSignals(true);
    m_themeCombo->clear();
    m_themeCombo->addItem(UI("settings.theme_dark"), QStringLiteral("dark"));
    m_themeCombo->addItem(UI("settings.theme_light"), QStringLiteral("light"));
    m_themeCombo->addItem(UI("settings.theme_kids"), QStringLiteral("kids"));
    const int themeIndex = m_themeCombo->findData(theme.isEmpty() ? QStringLiteral("dark") : theme);
    if (themeIndex >= 0) {
        m_themeCombo->setCurrentIndex(themeIndex);
    }
    m_themeCombo->blockSignals(false);

    m_languageCombo->blockSignals(true);
    m_languageCombo->clear();
    m_languageCombo->addItem(UI("action.lang_zh"), QStringLiteral("zh"));
    m_languageCombo->addItem(UI("action.lang_en"), QStringLiteral("en"));
    const int languageIndex = m_languageCombo->findData(language.isEmpty() ? QStringLiteral("zh") : language);
    if (languageIndex >= 0) {
        m_languageCombo->setCurrentIndex(languageIndex);
    }
    m_languageCombo->blockSignals(false);

    m_encodingCombo->blockSignals(true);
    m_encodingCombo->clear();
    for (const QString &encodingId : FileEncoding::supportedEncodingIds()) {
        m_encodingCombo->addItem(FileEncoding::displayName(encodingId), encodingId);
    }
    const int encodingIndex = m_encodingCombo->findData(encoding.isEmpty() ? QStringLiteral("UTF-8") : encoding);
    if (encodingIndex >= 0) {
        m_encodingCombo->setCurrentIndex(encodingIndex);
    }
    m_encodingCombo->blockSignals(false);
}

void SettingsDialog::loadValues()
{
    SettingsManager::instance().load();
    m_aiApiKeyEdit->setText(SettingsManager::instance().aiApiKey());
    m_aiBaseUrlEdit->setText(SettingsManager::instance().aiBaseUrl());
    m_aiModelEdit->setText(SettingsManager::instance().aiModel());

    const int themeIndex = m_themeCombo->findData(SettingsManager::instance().uiTheme());
    if (themeIndex >= 0) {
        m_themeCombo->setCurrentIndex(themeIndex);
    }

    const int languageIndex = m_languageCombo->findData(SettingsManager::instance().uiLanguage());
    if (languageIndex >= 0) {
        m_languageCombo->setCurrentIndex(languageIndex);
    }

    const int encodingIndex = m_encodingCombo->findData(SettingsManager::instance().defaultFileEncoding());
    if (encodingIndex >= 0) {
        m_encodingCombo->setCurrentIndex(encodingIndex);
    }
}

void SettingsDialog::onSaveClicked()
{
    const QString previousTheme = SettingsManager::instance().uiTheme();
    const QString previousLanguage = SettingsManager::instance().uiLanguage();

    SettingsManager::instance().setUiTheme(m_themeCombo->currentData().toString());
    SettingsManager::instance().setUiLanguage(m_languageCombo->currentData().toString());
    SettingsManager::instance().setDefaultFileEncoding(m_encodingCombo->currentData().toString());

    SettingsManager::instance().setAiApiKey(m_aiApiKeyEdit->text().trimmed());
    SettingsManager::instance().setAiBaseUrl(
        m_aiBaseUrlEdit->text().trimmed().isEmpty() ? QStringLiteral("https://api.deepseek.com")
                                                    : m_aiBaseUrlEdit->text().trimmed());
    SettingsManager::instance().setAiModel(
        m_aiModelEdit->text().trimmed().isEmpty() ? QStringLiteral("deepseek-chat")
                                                  : m_aiModelEdit->text().trimmed());

    UiStrings::setLanguage(SettingsManager::instance().uiLanguage());
    StyleManager::applyTheme(qApp, StyleManager::themeFromString(SettingsManager::instance().uiTheme()));
    StyleManager::applyUIFont(qApp);
    retranslateUi();

    QMessageBox::information(
        this,
        UI("settings.saved"),
        UI("settings.saved_msg").arg(SettingsManager::settingsFilePath()));

    if (previousTheme != SettingsManager::instance().uiTheme()
        || previousLanguage != SettingsManager::instance().uiLanguage()) {
        emit appearanceSettingsChanged();
    }

    accept();
}
