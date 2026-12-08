#include "settingspage.h"
#include "ui_settingspage.h"

#include <QCheckBox>
#include <QSpinBox>

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SettingsPage)
{
    ui->setupUi(this);

    // 原来写死在 buildSettingsPage() 里的样式属性，搬到这里
    // （对象名 headerTitle / card 由 .ui 保证，全局 QSS 才能命中）
    ui->hline->setStyleSheet(QStringLiteral("color: #ecebe7;"));
}

SettingsPage::~SettingsPage()
{
    delete ui;
}

QSpinBox *SettingsPage::focusSpin() const { return ui->focusSpin; }
QSpinBox *SettingsPage::shortBreakSpin() const { return ui->shortBreakSpin; }
QSpinBox *SettingsPage::longBreakSpin() const { return ui->longBreakSpin; }
QSpinBox *SettingsPage::intervalSpin() const { return ui->intervalSpin; }

QCheckBox *SettingsPage::autoStartBreak() const { return ui->autoStartBreak; }
QCheckBox *SettingsPage::autoStartFocus() const { return ui->autoStartFocus; }
QCheckBox *SettingsPage::soundOn() const { return ui->soundOn; }
QCheckBox *SettingsPage::alwaysOnTop() const { return ui->alwaysOnTop; }
