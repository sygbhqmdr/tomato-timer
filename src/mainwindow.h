#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "tomatotimer.h"
#include "taskmodel.h"
#include "statistics.h"
#include "storage.h"
#include "ambientsound.h"

class QLabel;
class QPushButton;
class QListView;
class QLineEdit;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QSlider;
class QTabWidget;
class QTextBrowser;
class QStackedWidget;
class QButtonGroup;
class SettingsPage;

// 自定义圆形计时器：绘制番茄红进度环 + 中心倒计时
class TomatoDial : public QWidget
{
    Q_OBJECT
public:
    explicit TomatoDial(QWidget *parent = nullptr);

    void setPhaseText(const QString &text);
    void setTimeText(const QString &text);
    void setProgress(int percent); // 0-100

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_phaseText;
    QString m_timeText;
    int m_progress = 0;
};

// 主窗口：参考「番茄专注」设计稿，深色侧边栏 + 圆形计时器 + 右侧卡片
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // 导航
    void switchPage(int index);

    // 计时控制
    void onStartPause();
    void onReset();
    void onSkip();
    void onTick(int remaining);
    void onPhaseChanged(TomatoTimer::Phase phase);
    void onPhaseFinished(TomatoTimer::Phase phase);
    void onPomodoroCompleted(int total);
    void onSelectMode(TomatoTimer::Phase phase);

    // 任务
    void onAddTask();
    void onRemoveSelectedTask();
    void onToggleSelectedTask();
    void onTaskSelected(const QModelIndex &current);

    // 统计
    void refreshStatistics();

    // 白噪音
    void onVolumeChanged(int value);

    // 设置
    void onSettingsChanged();
    void onAlwaysOnTopToggled(bool checked);

    // 快捷键
    void keyPressEvent(QKeyEvent *event) override;

private:
    void buildUi();
    QWidget *buildSidebar();
    QWidget *buildTimerPage();
    QWidget *buildTaskPage();
    QWidget *buildStatsPage();
    // 设置页已改为 Designer 的 settingspage.ui，不再在代码里构建

    void updateTimerLabel();
    void updateButtons();
    void updateSidebarSummary();
    void playAlarm();
    void showNotification(const QString &title, const QString &body);
    void persist();
    void applyStylesheet();
    void setAmbientByIndex(int index);          // 切换声景 chip（0=安静）
    void applySettings(const QJsonObject &settings); // 启动时恢复设置
    QJsonObject collectSettings() const;        // 收集当前设置用于保存

    // 核心
    TomatoTimer m_timer;
    TaskModel m_taskModel;
    Statistics m_statistics;
    Storage m_storage;
    AmbientSound m_ambient;

    // 导航
    QStackedWidget *m_stack = nullptr;
    QList<QPushButton *> m_navButtons;
    QLabel *m_sidebarSummary = nullptr;
    QLabel *m_sidebarDetail = nullptr;

    // 计时面板控件
    TomatoDial *m_dial = nullptr;
    QLabel *m_phaseLabel = nullptr;
    QLabel *m_hintLabel = nullptr;
    QLabel *m_cycleLabel = nullptr;
    QLabel *m_currentTaskLabel = nullptr;
    QPushButton *m_startPauseBtn = nullptr;
    QPushButton *m_resetBtn = nullptr;
    QPushButton *m_skipBtn = nullptr;
    QButtonGroup *m_modeGroup = nullptr;
    QList<QPushButton *> m_modeButtons;

    // 右侧信息卡片
    QLabel *m_todayRhythmPomo = nullptr;
    QLabel *m_todayRhythmMin = nullptr;
    QLabel *m_todayRhythmInt = nullptr;
    QLabel *m_soundSceneLabel = nullptr;

    // 任务面板控件
    QListView *m_taskView = nullptr;
    QLineEdit *m_taskTitleEdit = nullptr;
    QComboBox *m_tagCombo = nullptr;
    QSpinBox *m_estimateSpin = nullptr;
    QPushButton *m_addTaskBtn = nullptr;
    QPushButton *m_removeTaskBtn = nullptr;
    QPushButton *m_toggleDoneBtn = nullptr;
    QPushButton *m_bindCurrentBtn = nullptr;
    QLabel *m_taskHintLabel = nullptr;

    // 统计面板
    QTabWidget *m_statsTabs = nullptr;
    QTextBrowser *m_todayText = nullptr;
    QTextBrowser *m_weekText = nullptr;
    QTextBrowser *m_monthText = nullptr;
    QTextBrowser *m_tagText = nullptr;

    // 设置面板（控件来自 settingspage.ui，这里只是引用）
    SettingsPage *m_settingsPage = nullptr;
    QSpinBox *m_focusSpin = nullptr;
    QSpinBox *m_shortBreakSpin = nullptr;
    QSpinBox *m_longBreakSpin = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QCheckBox *m_autoStartBreak = nullptr;
    QCheckBox *m_autoStartFocus = nullptr;
    QCheckBox *m_soundOn = nullptr;
    QCheckBox *m_alwaysOnTop = nullptr;

    // 白噪音
    QList<QPushButton *> m_chipButtons;
    QSlider *m_volumeSlider = nullptr;
    QString m_ambientName = QStringLiteral("安静");

    // 当前绑定到计时器的任务
    int m_boundTaskId = -1;
};

#endif // MAINWINDOW_H
