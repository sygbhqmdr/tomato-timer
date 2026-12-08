#ifndef STATISTICS_H
#define STATISTICS_H

#include <QObject>
#include <QDateTime>
#include <QMap>
#include <QVector>
#include <QJsonArray>

// 一次专注/中断事件记录
struct SessionRecord
{
    QDateTime startTime;
    int focusMinutes = 0;   // 专注时长（分钟，完成才记录）
    QString tag;            // 关联标签
    int taskId = -1;        // 关联任务 ID
    bool interrupted = false; // 是否中断
    bool completed = false;   // 是否完成
};

// 统计报告：日/周/月维度聚合
class Statistics : public QObject
{
    Q_OBJECT
public:
    explicit Statistics(QObject *parent = nullptr);

    // 记录
    void recordCompleted(int focusMinutes, const QString &tag, int taskId);
    void recordInterruption(const QString &tag, int taskId);

    // 聚合查询
    struct Summary {
        int totalPomodoros = 0;     // 完成番茄数
        int totalFocusMinutes = 0;  // 专注总时长（分钟）
        int interruptions = 0;      // 中断次数
    };
    Summary summaryForRange(const QDate &start, const QDate &end) const;
    Summary today() const;
    Summary thisWeek() const;
    Summary thisMonth() const;

    // 按标签分类统计（指定范围）
    QMap<QString, Summary> summaryByTag(const QDate &start, const QDate &end) const;

    // 序列化
    QJsonArray toJson() const;
    void fromJson(const QJsonArray &arr);

    const QVector<SessionRecord> &records() const { return m_records; }

private:
    QVector<SessionRecord> m_records;
};

#endif // STATISTICS_H
