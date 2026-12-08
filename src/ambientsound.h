#ifndef AMBIENTSOUND_H
#define AMBIENTSOUND_H

#include <QObject>

// 白噪音 / 背景音播放器：雨声、咖啡馆等，循环播放
// Windows 下使用 Win32 mciSendString 播放本地音频文件（纯 C++，无 Qt Multimedia 依赖）
class AmbientSound : public QObject
{
    Q_OBJECT
public:
    explicit AmbientSound(QObject *parent = nullptr);
    ~AmbientSound() override;

    // 音源：按名称返回本地音频文件路径（无本地文件时返回空）
    QString soundPath(const QString &name) const;

    void play(const QString &name); // 播放指定音源（循环）
    void stop();
    bool isPlaying() const { return m_playing; }
    QString currentName() const { return m_currentName; }

    void setVolume(int volume); // 0-100

    static QStringList availableSounds();

signals:
    void playingChanged(bool playing);

private:
    void setPlaying(bool playing);
    void applyVolume();

    QString m_currentName;
    bool m_playing = false;
    int m_volume = 60; // 0-100
};

#endif // AMBIENTSOUND_H
