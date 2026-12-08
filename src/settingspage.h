#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class SettingsPage; }
QT_END_NAMESPACE

class QSpinBox;
class QCheckBox;

/**
 * 设置页（界面由 Qt Designer 的 settingspage.ui 生成）
 *
 * 这个类只负责「把 .ui 里的控件暴露出去」，不处理任何业务逻辑。
 * 计时、存取配置等仍然由 MainWindow 负责，所以原来 MainWindow 里
 * 对 m_focusSpin 等成员的操作完全不用改。
 */
class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;

    // 供 MainWindow 取用 .ui 里的控件
    QSpinBox *focusSpin() const;
    QSpinBox *shortBreakSpin() const;
    QSpinBox *longBreakSpin() const;
    QSpinBox *intervalSpin() const;
    QCheckBox *autoStartBreak() const;
    QCheckBox *autoStartFocus() const;
    QCheckBox *soundOn() const;
    QCheckBox *alwaysOnTop() const;

private:
    Ui::SettingsPage *ui;
};

#endif // SETTINGSPAGE_H
