#include "taskmodel.h"

#include <QJsonArray>
#include <QJsonObject>

TaskModel::TaskModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int TaskModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_tasks.size();
}

QVariant TaskModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tasks.size()) {
        return {};
    }
    const TaskItem &t = m_tasks.at(index.row());
    switch (role) {
    case IdRole:        return t.id;
    case TitleRole:     return t.title;
    case TagRole:       return t.tag;
    case EstimatedRole: return t.estimatedPomodoros;
    case ActualRole:    return t.actualPomodoros;
    case DoneRole:      return t.done;
    case CreatedAtRole: return t.createdAt;
    case Qt::DisplayRole: return t.title;
    default: return {};
    }
}

QHash<int, QByteArray> TaskModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "taskId";
    roles[TitleRole] = "title";
    roles[TagRole] = "tag";
    roles[EstimatedRole] = "estimated";
    roles[ActualRole] = "actual";
    roles[DoneRole] = "done";
    roles[CreatedAtRole] = "createdAt";
    return roles;
}

int TaskModel::addTask(const QString &title, const QString &tag, int estimated)
{
    TaskItem t;
    t.id = m_nextId++;
    t.title = title;
    t.tag = tag.isEmpty() ? QStringLiteral("其他") : tag;
    t.estimatedPomodoros = qMax(1, estimated);
    t.actualPomodoros = 0;
    t.done = false;
    t.createdAt = QDateTime::currentDateTime();

    beginInsertRows(QModelIndex(), m_tasks.size(), m_tasks.size());
    m_tasks.append(t);
    endInsertRows();
    return t.id;
}

void TaskModel::removeTask(int id)
{
    int idx = indexOf(id);
    if (idx < 0) {
        return;
    }
    beginRemoveRows(QModelIndex(), idx, idx);
    m_tasks.removeAt(idx);
    endRemoveRows();
}

void TaskModel::toggleDone(int id)
{
    int idx = indexOf(id);
    if (idx < 0) {
        return;
    }
    m_tasks[idx].done = !m_tasks[idx].done;
    emit dataChanged(index(idx), index(idx), {DoneRole});
}

void TaskModel::updateTask(int id, const QString &title, const QString &tag, int estimated)
{
    int idx = indexOf(id);
    if (idx < 0) {
        return;
    }
    m_tasks[idx].title = title;
    m_tasks[idx].tag = tag.isEmpty() ? QStringLiteral("其他") : tag;
    m_tasks[idx].estimatedPomodoros = qMax(1, estimated);
    emit dataChanged(index(idx), index(idx),
                     {TitleRole, TagRole, EstimatedRole});
}

void TaskModel::incrementActual(int id)
{
    int idx = indexOf(id);
    if (idx < 0) {
        return;
    }
    m_tasks[idx].actualPomodoros++;
    emit dataChanged(index(idx), index(idx), {ActualRole});
}

void TaskModel::incrementInterruption(int id)
{
    // 中断记录由 Statistics 统一管理；这里预留，任务级中断暂不单独计数
    Q_UNUSED(id);
}

const TaskItem *TaskModel::taskById(int id) const
{
    int idx = indexOf(id);
    return idx >= 0 ? &m_tasks.at(idx) : nullptr;
}

void TaskModel::setTasks(const QVector<TaskItem> &tasks)
{
    beginResetModel();
    m_tasks = tasks;
    endResetModel();
}

int TaskModel::indexOf(int id) const
{
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

QJsonArray TaskModel::toJson() const
{
    QJsonArray arr;
    for (const TaskItem &t : m_tasks) {
        QJsonObject o;
        o["id"] = t.id;
        o["title"] = t.title;
        o["tag"] = t.tag;
        o["estimated"] = t.estimatedPomodoros;
        o["actual"] = t.actualPomodoros;
        o["done"] = t.done;
        o["createdAt"] = t.createdAt.toString(Qt::ISODate);
        arr.append(o);
    }
    return arr;
}

void TaskModel::fromJson(const QJsonArray &arr)
{
    QVector<TaskItem> list;
    for (const QJsonValue &v : arr) {
        QJsonObject o = v.toObject();
        TaskItem t;
        t.id = o["id"].toInt();
        t.title = o["title"].toString();
        t.tag = o["tag"].toString();
        t.estimatedPomodoros = o["estimated"].toInt(1);
        t.actualPomodoros = o["actual"].toInt(0);
        t.done = o["done"].toBool(false);
        t.createdAt = QDateTime::fromString(o["createdAt"].toString(), Qt::ISODate);
        if (!t.createdAt.isValid()) {
            t.createdAt = QDateTime::currentDateTime();
        }
        list.append(t);
    }
    setTasks(list);
}

QStringList TaskModel::availableTags() const
{
    QStringList tags;
    for (const TaskItem &t : m_tasks) {
        if (!t.tag.isEmpty() && !tags.contains(t.tag)) {
            tags.append(t.tag);
        }
    }
    return tags;
}
