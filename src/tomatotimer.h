#ifndef TOMATOTIMER_H
#define TOMATOTIMER_H

#include <QObject>
#include <QTimer>

// 番茄钟核心计时器：管理专注/短休息/长休息的循环状态机
class TomatoTimer : public QObject
{
    Q_OBJECT
public:
    // 计时阶段
    enum class Phase {
        Idle,        // 空闲（未开始）
        Focus,       // 专注 25 分钟
        ShortBreak,  // 短休息 5 分钟
        LongBreak    // 长休息 15-30 分钟
    };
    Q_ENUM(Phase)

    explicit TomatoTimer(QObject *parent = nullptr);

    // 时长配置（单位：秒）
    int focusMinutes() const { return m_focusMinutes; }
    int shortBreakMinutes() const { return m_shortBreakMinutes; }
    int longBreakMinutes() const { return m_longBreakMinutes; }
    int longBreakInterval() const { return m_longBreakInterval; } // 每几个番茄后长休息

    void setFocusMinutes(int m);
    void setShortBreakMinutes(int m);
    void setLongBreakMinutes(int m);
    void setLongBreakInterval(int n);

    // 控制
    void start();      // 开始当前阶段（若空闲则开始专注）
    void pause();      // 暂停
    void resume();     // 继续
    void toggle();     // 开始/暂停切换
    void reset();      // 重置到当前阶段的起点
    void skip();       // 跳过当前阶段，进入下一阶段
    void switchTo(Phase p); // 手动切换到指定阶段（停止计时并重置剩余时间）

    // 状态查询
    Phase phase() const { return m_phase; }
    bool isRunning() const { return m_running; }
    int remainingSeconds() const { return m_remaining; }
    int totalSeconds() const { return m_total; }
    int completedPomodoros() const { return m_completedPomodoros; }
    int completedInCycle() const { return m_completedInCycle; } // 本轮已完成的番茄数

signals:
    void tick(int remainingSeconds);              // 每秒发出
    void phaseChanged(Phase newPhase);
    void phaseFinished(Phase finishedPhase);      // 一个阶段自然计时结束
    void runningChanged(bool running);
    void pomodoroCompleted(int totalCompleted);   // 一个专注番茄完成

private slots:
    void onTick();

private:
    void setPhase(Phase p);
    void applyPhaseDuration();
    QString phaseName(Phase p) const;

    QTimer m_timer;
    Phase m_phase = Phase::Idle;
    bool m_running = false;

    int m_remaining = 0;   // 剩余秒数
    int m_total = 0;       // 当前阶段总秒数

    int m_focusMinutes = 25;
    int m_shortBreakMinutes = 5;
    int m_longBreakMinutes = 15;
    int m_longBreakInterval = 4; // 每 4 个番茄后长休息

    int m_completedPomodoros = 0; // 累计完成番茄数
    int m_completedInCycle = 0;   // 本轮循环内完成番茄数
};

#endif // TOMATOTIMER_H
