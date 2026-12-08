#ifndef STORAGE_H
#define STORAGE_H

#include <QObject>
#include <QJsonObject>

class TaskModel;
class Statistics;

// 数据持久化：把任务清单和统计记录保存为 JSON 文件
class Storage : public QObject
{
    Q_OBJECT
public:
    explicit Storage(QObject *parent = nullptr);

    QString filePath() const;

    bool load(TaskModel *tasks, Statistics *stats, QJsonObject *settings = nullptr);
    bool save(TaskModel *tasks, Statistics *stats, const QJsonObject &settings = QJsonObject());

private:
    QString m_dir;
    QString m_file;
};

#endif // STORAGE_H
