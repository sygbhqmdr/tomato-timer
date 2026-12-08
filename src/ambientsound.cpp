#include "ambientsound.h"

#include <QCoreApplication>
#include <QFileInfo>

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#endif

AmbientSound::AmbientSound(QObject *parent)
    : QObject(parent)
{
}

AmbientSound::~AmbientSound()
{
    stop();
}

QString AmbientSound::soundPath(const QString &name) const
{
    QString appDir = QCoreApplication::applicationDirPath();
    QStringList candidates = {
        appDir + QStringLiteral("/sounds/") + name + QStringLiteral(".mp3"),
        appDir + QStringLiteral("/sounds/") + name + QStringLiteral(".wav"),
        appDir + QStringLiteral("/") + name + QStringLiteral(".mp3"),
        appDir + QStringLiteral("/") + name + QStringLiteral(".wav"),
    };
    for (const QString &p : candidates) {
        if (QFileInfo::exists(p)) {
            return p;
        }
    }
    return {};
}

void AmbientSound::play(const QString &name)
{
    if (m_currentName == name && m_playing) {
        return;
    }
    stop();

    QString path = soundPath(name);
    if (path.isEmpty()) {
        return; // 无音频文件，无法播放
    }

#ifdef Q_OS_WIN
    // 用 mciSendString 打开并循环播放；不指定 type，由 MCI 按扩展名自动识别（mp3/wav 均可）
    QString pathForward = path;
    pathForward.replace('/', '\\');

    QString openCmd = QStringLiteral("open \"%1\" alias tomatoAmbient").arg(pathForward);
    if (mciSendStringW(reinterpret_cast<LPCWSTR>(openCmd.utf16()), nullptr, 0, nullptr) != 0) {
        return; // 打开失败（格式不支持或文件损坏）
    }
    if (mciSendStringW(L"play tomatoAmbient repeat", nullptr, 0, nullptr) != 0) {
        mciSendStringW(L"close tomatoAmbient", nullptr, 0, nullptr);
        return;
    }
    applyVolume();
    m_currentName = name;
    setPlaying(true);
#else
    Q_UNUSED(name);
#endif
}

void AmbientSound::stop()
{
#ifdef Q_OS_WIN
    mciSendStringW(L"close tomatoAmbient", nullptr, 0, nullptr);
#endif
    m_currentName.clear();
    setPlaying(false);
}

void AmbientSound::setVolume(int volume)
{
    m_volume = qBound(0, volume, 100);
    if (m_playing) {
        applyVolume();
    }
}

void AmbientSound::applyVolume()
{
#ifdef Q_OS_WIN
    // MCI 音量范围 0-1000，左右声道设为同一值
    QString cmd = QStringLiteral("setaudio tomatoAmbient volume to %1").arg(m_volume * 10);
    mciSendStringW(reinterpret_cast<LPCWSTR>(cmd.utf16()), nullptr, 0, nullptr);
#endif
}

void AmbientSound::setPlaying(bool playing)
{
    if (playing != m_playing) {
        m_playing = playing;
        emit playingChanged(playing);
    }
}

QStringList AmbientSound::availableSounds()
{
    return {QStringLiteral("雨声"), QStringLiteral("咖啡馆"), QStringLiteral("海浪"),
            QStringLiteral("森林"), QStringLiteral("白噪音")};
}
