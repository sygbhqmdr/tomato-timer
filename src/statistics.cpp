#include "statistics.h"

#include <QJsonObject>

Statistics::Statistics(QObject *parent)
    : QObject(parent)
{
}

void Statistics::recordCompleted(int focusMinutes, const QString &tag, int taskId)
{
    SessionRecord r;
    r.startTime = QDateTime::currentDateTime();
    r.focusMinutes = focusMinutes;
    r.tag = tag;
    r.taskId = taskId;
    r.interrupted = false;
    r.completed = true;
    m_records.append(r);
}

void Statistics::recordInterruption(const QString &tag, int taskId)
{
    SessionRecord r;
    r.startTime = QDateTime::currentDateTime();
    r.focusMinutes = 0;
    r.tag = tag;
    r.taskId = taskId;
    r.interrupted = true;
    r.completed = false;
    m_records.append(r);
}

Statistics::Summary Statistics::summaryForRange(const QDate &start, const QDate &end) const
{
    Summary s;
    for (const SessionRecord &r : m_records) {
        QDate d = r.startTime.date();
        if (d < start || d > end) {
            continue;
        }
        if (r.completed) {
            s.totalPomodoros++;
            s.totalFocusMinutes += r.focusMinutes;
        } else if (r.interrupted) {
            s.interruptions++;
        }
    }
    return s;
}

Statistics::Summary Statistics::today() const
{
    QDate d = QDate::currentDate();
    return summaryForRange(d, d);
}

Statistics::Summary Statistics::thisWeek() const
{
    QDate today = QDate::currentDate();
    // 周一作为一周的开始
    int dayOfWeek = today.dayOfWeek(); // 1=周一 ... 7=周日
    QDate monday = today.addDays(-(dayOfWeek - 1));
    return summaryForRange(monday, monday.addDays(6));
}

Statistics::Summary Statistics::thisMonth() const
{
    QDate today = QDate::currentDate();
    QDate first(today.year(), today.month(), 1);
    QDate last(today.year(), today.month(), today.daysInMonth());
    return summaryForRange(first, last);
}

QMap<QString, Statistics::Summary> Statistics::summaryByTag(const QDate &start, const QDate &end) const
{
    QMap<QString, Summary> map;
    for (const SessionRecord &r : m_records) {
        QDate d = r.startTime.date();
        if (d < start || d > end) {
            continue;
        }
        QString tag = r.tag.isEmpty() ? QStringLiteral("未分类") : r.tag;
        Summary &s = map[tag];
        if (r.completed) {
            s.totalPomodoros++;
            s.totalFocusMinutes += r.focusMinutes;
        } else if (r.interrupted) {
            s.interruptions++;
        }
    }
    return map;
}

QJsonArray Statistics::toJson() const
{
    QJsonArray arr;
    for (const SessionRecord &r : m_records) {
        QJsonObject o;
        o["startTime"] = r.startTime.toString(Qt::ISODate);
        o["focusMinutes"] = r.focusMinutes;
        o["tag"] = r.tag;
        o["taskId"] = r.taskId;
        o["interrupted"] = r.interrupted;
        o["completed"] = r.completed;
        arr.append(o);
    }
    return arr;
}

void Statistics::fromJson(const QJsonArray &arr)
{
    m_records.clear();
    for (const QJsonValue &v : arr) {
        QJsonObject o = v.toObject();
        SessionRecord r;
        r.startTime = QDateTime::fromString(o["startTime"].toString(), Qt::ISODate);
        r.focusMinutes = o["focusMinutes"].toInt();
        r.tag = o["tag"].toString();
        r.taskId = o["taskId"].toInt(-1);
        r.interrupted = o["interrupted"].toBool(false);
        r.completed = o["completed"].toBool(false);
        if (r.startTime.isValid()) {
            m_records.append(r);
        }
    }
}
