#include "taskpage.h"
#include "ui_taskpage.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QSpinBox>

TaskPage::TaskPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TaskPage)
{
    ui->setupUi(this);

    // 复用全局样式表里已有的按钮样式（见 MainWindow::applyStylesheet）
    ui->addTaskBtn->setObjectName(QStringLiteral("ghostBtn"));
    ui->toggleDoneBtn->setObjectName(QStringLiteral("ghostBtn"));
    ui->bindCurrentBtn->setObjectName(QStringLiteral("ghostBtn"));
    ui->removeTaskBtn->setObjectName(QStringLiteral("dangerBtn"));
    ui->taskHintLabel->setObjectName(QStringLiteral("cardSub"));

    // 输入行按 3:2:2:1 分配宽度（与改造前一致），否则输入框会独占整行
    ui->addRow->setStretch(0, 3);
    ui->addRow->setStretch(1, 2);
    ui->addRow->setStretch(2, 2);
    ui->addRow->setStretch(3, 1);

    // 带 🍅 前缀的微调框需要额外宽度，否则数字被挤掉
    ui->estimateSpin->setMinimumWidth(96);
}

TaskPage::~TaskPage()
{
    delete ui;
}

QLineEdit *TaskPage::taskTitleEdit() const { return ui->taskTitleEdit; }
QComboBox *TaskPage::tagCombo() const { return ui->tagCombo; }
QSpinBox *TaskPage::estimateSpin() const { return ui->estimateSpin; }
QPushButton *TaskPage::addTaskBtn() const { return ui->addTaskBtn; }
QListView *TaskPage::taskView() const { return ui->taskView; }
QPushButton *TaskPage::toggleDoneBtn() const { return ui->toggleDoneBtn; }
QPushButton *TaskPage::bindCurrentBtn() const { return ui->bindCurrentBtn; }
QPushButton *TaskPage::removeTaskBtn() const { return ui->removeTaskBtn; }
QLabel *TaskPage::taskHintLabel() const { return ui->taskHintLabel; }
