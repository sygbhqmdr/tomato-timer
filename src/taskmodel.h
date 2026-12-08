#ifndef TASKMODEL_H
#define TASKMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QVector>

// 单个任务
struct TaskItem
{
    int id = 0;                    // 唯一 ID
    QString title;                 // 任务标题
    QString tag;                   // 标签分类：工作/学习/阅读/其他
    int estimatedPomodoros = 1;    // 预估需要的番茄数
    int actualPomodoros = 0;       // 实际完成的番茄数
    bool done = false;             // 是否已完成
    QDateTime createdAt;           // 创建时间
};

// 任务清单模型：ListView 数据源 + 业务逻辑
class TaskModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        TagRole,
        EstimatedRole,
        ActualRole,
        DoneRole,
        CreatedAtRole
    };

    explicit TaskModel(QObject *parent = nullptr);

    // QAbstractListModel 接口
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 业务操作
    int addTask(const QString &title, const QString &tag, int estimated);
    void removeTask(int id);
    void toggleDone(int id);
    void updateTask(int id, const QString &title, const QString &tag, int estimated);
    void incrementActual(int id);          // 完成一个番茄，实际+1
    void incrementInterruption(int id);    // 中断一次

    // 查询
    const TaskItem *taskById(int id) const;
    const QVector<TaskItem> &tasks() const { return m_tasks; }
    void setTasks(const QVector<TaskItem> &tasks);

    // 序列化（供 Storage 持久化）
    QJsonArray toJson() const;
    void fromJson(const QJsonArray &arr);

    int nextId() const { return m_nextId; }
    void setNextId(int id) { m_nextId = id; }

    QStringList availableTags() const;

private:
    int indexOf(int id) const;

    QVector<TaskItem> m_tasks;
    int m_nextId = 1;
};

#endif // TASKMODEL_H
