#ifndef STATSPAGE_H
#define STATSPAGE_H

#include <QWidget>

#include "statistics.h"

QT_BEGIN_NAMESPACE
namespace Ui { class StatsPage; }
QT_END_NAMESPACE

/**
 * 统计报告页（界面由 Designer 的 statspage.ui 生成）
 *
 * 顶部三张数字卡随「今日 / 本周 / 本月」切换，
 * 中间固定显示近 7 天柱状图，底部按标签显示专注时长占比。
 */
class StatsPage : public QWidget
{
    Q_OBJECT

public:
    explicit StatsPage(QWidget *parent = nullptr);
    ~StatsPage() override;

    void setStatistics(const Statistics *stats);
    void refresh();

private:
    void onRangeClicked(int range);
    void applyRangeButtonState();
    void updateCards();
    void updateChart();
    void updateTagBars();
    QPair<QDate, QDate> currentRange() const;
    void clearTagLayout();

    Ui::StatsPage *ui;
    const Statistics *m_stats = nullptr;
    int m_range = 0; // 0=今日 1=本周 2=本月
};

#endif // STATSPAGE_H
