#include "tomatotimer.h"

TomatoTimer::TomatoTimer(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(1000);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &TomatoTimer::onTick);
}

void TomatoTimer::setFocusMinutes(int m)
{
    m_focusMinutes = qMax(1, m);
    if (m_phase == Phase::Focus && !m_running) {
        applyPhaseDuration();
    }
}

void TomatoTimer::setShortBreakMinutes(int m)
{
    m_shortBreakMinutes = qMax(1, m);
    if (m_phase == Phase::ShortBreak && !m_running) {
        applyPhaseDuration();
    }
}

void TomatoTimer::setLongBreakMinutes(int m)
{
    m_longBreakMinutes = qMax(1, m);
    if (m_phase == Phase::LongBreak && !m_running) {
        applyPhaseDuration();
    }
}

void TomatoTimer::setLongBreakInterval(int n)
{
    m_longBreakInterval = qMax(1, n);
}

void TomatoTimer::start()
{
    if (m_phase == Phase::Idle) {
        setPhase(Phase::Focus);
    }
    if (!m_running) {
        m_running = true;
        m_timer.start();
        emit runningChanged(true);
    }
}

void TomatoTimer::pause()
{
    if (m_running) {
        m_running = false;
        m_timer.stop();
        emit runningChanged(false);
    }
}

void TomatoTimer::resume()
{
    start();
}

void TomatoTimer::toggle()
{
    if (m_phase == Phase::Idle) {
        start();
        return;
    }
    if (m_running) {
        pause();
    } else {
        resume();
    }
}

void TomatoTimer::reset()
{
    if (m_phase == Phase::Idle) {
        return;
    }
    m_timer.stop();
    m_running = false;
    applyPhaseDuration();
    emit runningChanged(false);
    emit tick(m_remaining);
}

void TomatoTimer::skip()
{
    m_timer.stop();
    bool wasRunning = m_running;
    m_running = false;

    Phase next = m_phase;
    if (m_phase == Phase::Focus) {
        // 跳过专注：视为一次中断，不累计完成番茄，进短休息
        next = Phase::ShortBreak;
    } else {
        // 跳过休息：回到专注；跳过长休息视为本轮结束，重置循环计数
        if (m_phase == Phase::LongBreak) {
            m_completedInCycle = 0;
        }
        next = Phase::Focus;
    }

    setPhase(next);
    emit runningChanged(false);
    if (wasRunning) {
        start();
    }
}

void TomatoTimer::switchTo(Phase p)
{
    if (p == Phase::Idle || p == m_phase) {
        return;
    }
    m_timer.stop();
    m_running = false;
    // 手动离开长休息同样视为本轮结束
    if (m_phase == Phase::LongBreak) {
        m_completedInCycle = 0;
    }
    setPhase(p);
    emit runningChanged(false);
    emit tick(m_remaining);
}

void TomatoTimer::onTick()
{
    if (!m_running) {
        return;
    }
    m_remaining--;
    emit tick(m_remaining);

    if (m_remaining <= 0) {
        m_timer.stop();
        m_running = false;
        emit runningChanged(false);

        Phase finished = m_phase;
        emit phaseFinished(finished);

        if (finished == Phase::Focus) {
            // 完成一个专注番茄
            m_completedPomodoros++;
            m_completedInCycle++;
            emit pomodoroCompleted(m_completedPomodoros);
            // 决定下一个阶段：长休息 or 短休息
            if (m_completedInCycle >= m_longBreakInterval) {
                setPhase(Phase::LongBreak);
            } else {
                setPhase(Phase::ShortBreak);
            }
        } else {
            // 休息结束，回到专注
            if (finished == Phase::LongBreak) {
                m_completedInCycle = 0; // 长休息后重新开始循环
            }
            setPhase(Phase::Focus);
        }
    }
}

void TomatoTimer::setPhase(Phase p)
{
    if (m_phase == p) {
        return;
    }
    m_phase = p;
    applyPhaseDuration();
    emit phaseChanged(p);
}

void TomatoTimer::applyPhaseDuration()
{
    switch (m_phase) {
    case Phase::Focus:
        m_total = m_focusMinutes * 60;
        break;
    case Phase::ShortBreak:
        m_total = m_shortBreakMinutes * 60;
        break;
    case Phase::LongBreak:
        m_total = m_longBreakMinutes * 60;
        break;
    case Phase::Idle:
    default:
        m_total = 0;
        break;
    }
    m_remaining = m_total;
}

QString TomatoTimer::phaseName(Phase p) const
{
    switch (p) {
    case Phase::Focus:      return QStringLiteral("专注");
    case Phase::ShortBreak: return QStringLiteral("短休息");
    case Phase::LongBreak:  return QStringLiteral("长休息");
    case Phase::Idle:
    default:                return QStringLiteral("空闲");
    }
}
