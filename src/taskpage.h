#ifndef TASKPAGE_H
#define TASKPAGE_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class TaskPage; }
QT_END_NAMESPACE

class QLineEdit;
class QComboBox;
class QSpinBox;
class QPushButton;
class QListView;
class QLabel;

/**
 * 任务清单页（界面由 Qt Designer 的 taskpage.ui 生成）
 *
 * 只负责把 .ui 里的控件暴露出去，业务逻辑仍在 MainWindow：
 * 添加任务、绑定番茄、删除等槽函数都在 MainWindow 里。
 */
class TaskPage : public QWidget
{
    Q_OBJECT

public:
    explicit TaskPage(QWidget *parent = nullptr);
    ~TaskPage() override;

    QLineEdit *taskTitleEdit() const;
    QComboBox *tagCombo() const;
    QSpinBox *estimateSpin() const;
    QPushButton *addTaskBtn() const;
    QListView *taskView() const;
    QPushButton *toggleDoneBtn() const;
    QPushButton *bindCurrentBtn() const;
    QPushButton *removeTaskBtn() const;
    QLabel *taskHintLabel() const;

private:
    Ui::TaskPage *ui;
};

#endif // TASKPAGE_H
