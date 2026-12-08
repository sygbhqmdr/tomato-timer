#include "storage.h"
#include "taskmodel.h"
#include "statistics.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>

Storage::Storage(QObject *parent)
    : QObject(parent)
{
    m_dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (m_dir.isEmpty()) {
        m_dir = QDir::homePath() + QStringLiteral("/.focus_tomato");
    }
    m_file = m_dir + QStringLiteral("/data.json");
}

QString Storage::filePath() const
{
    return m_file;
}

bool Storage::load(TaskModel *tasks, Statistics *stats, QJsonObject *settings)
{
    QFile f(m_file);
    if (!f.exists()) {
        return false; // 首次运行，无数据
    }
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    QByteArray data = f.readAll();
    f.close();

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    QJsonObject root = doc.object();
    if (tasks) {
        tasks->fromJson(root["tasks"].toArray());
        tasks->setNextId(root["nextTaskId"].toInt(1));
    }
    if (stats) {
        stats->fromJson(root["records"].toArray());
    }
    if (settings) {
        *settings = root["settings"].toObject();
    }
    return true;
}

bool Storage::save(TaskModel *tasks, Statistics *stats, const QJsonObject &settings)
{
    QDir d;
    if (!d.mkpath(m_dir)) {
        return false;
    }

    QJsonObject root;
    if (tasks) {
        root["tasks"] = tasks->toJson();
        root["nextTaskId"] = tasks->nextId();
    }
    if (stats) {
        root["records"] = stats->toJson();
    }
    if (!settings.isEmpty()) {
        root["settings"] = settings;
    }

    QFile f(m_file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}
