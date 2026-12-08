#include "statspage.h"
#include "ui_statspage.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QStyle>
#include <QVector>
#include <algorithm>

StatsPage::StatsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::StatsPage)
{
    ui->setupUi(this);

    // 复用全局样式表：卡片 / 数字 / 标题 / 模式切换按钮
    ui->cardFocus->setObjectName(QStringLiteral("card"));
    ui->cardPomo->setObjectName(QStringLiteral("card"));
    ui->cardInterrupt->setObjectName(QStringLiteral("card"));
    ui->cardChart->setObjectName(QStringLiteral("card"));
    ui->cardTags->setObjectName(QStringLiteral("card"));

    ui->statFocusValue->setObjectName(QStringLiteral("statValue"));
    ui->statPomoValue->setObjectName(QStringLiteral("statValue"));
    ui->statInterruptValue->setObjectName(QStringLiteral("statValue"));
    ui->statFocusLabel->setObjectName(QStringLiteral("statLabel"));
    ui->statPomoLabel->setObjectName(QStringLiteral("statLabel"));
    ui->statInterruptLabel->setObjectName(QStringLiteral("statLabel"));

    ui->chartTitle->setObjectName(QStringLiteral("cardTitle"));
    ui->tagTitle->setObjectName(QStringLiteral("cardTitle"));

    ui->btnToday->setObjectName(QStringLiteral("modeBtn"));
    ui->btnWeek->setObjectName(QStringLiteral("modeBtn"));
    ui->btnMonth->setObjectName(QStringLiteral("modeBtn"));

    // 图表卡片占更多纵向空间
    ui->rootLayout->setStretch(3, 3);
    ui->rootLayout->setStretch(4, 2);

    connect(ui->btnToday, &QPushButton::clicked, this, [this]() { onRangeClicked(0); });
    connect(ui->btnWeek, &QPushButton::clicked, this, [this]() { onRangeClicked(1); });
    connect(ui->btnMonth, &QPushButton::clicked, this, [this]() { onRangeClicked(2); });

    applyRangeButtonState();
}

StatsPage::~StatsPage()
{
    delete ui;
}

void StatsPage::setStatistics(const Statistics *stats)
{
    m_stats = stats;
    refresh();
}

void StatsPage::refresh()
{
    updateCards();
    updateChart();
    updateTagBars();
}

void StatsPage::onRangeClicked(int range)
{
    if (m_range == range) {
        return;
    }
    m_range = range;
    applyRangeButtonState();
    refresh();
}

void StatsPage::applyRangeButtonState()
{
    QPushButton *buttons[3] = {ui->btnToday, ui->btnWeek, ui->btnMonth};
    for (int i = 0; i < 3; ++i) {
        buttons[i]->setProperty("active", i == m_range);
        buttons[i]->setChecked(i == m_range);
        // 动态属性变化后必须重新 polish，样式表才会重新匹配
        buttons[i]->style()->unpolish(buttons[i]);
        buttons[i]->style()->polish(buttons[i]);
    }
}

QPair<QDate, QDate> StatsPage::currentRange() const
{
    const QDate today = QDate::currentDate();
    if (m_range == 1) {
        const QDate start = today.addDays(1 - today.dayOfWeek()); // 周一
        return {start, today};
    }
    if (m_range == 2) {
        const QDate start(today.year(), today.month(), 1);
        const QDate end(today.year(), today.month(), today.daysInMonth());
        return {start, end};
    }
    return {today, today};
}

void StatsPage::updateCards()
{
    Statistics::Summary s;
    if (m_stats) {
        const auto r = currentRange();
        s = m_stats->summaryForRange(r.first, r.second);
    }

    if (s.totalFocusMinutes >= 60) {
        ui->statFocusValue->setText(QStringLiteral("%1 时 %2 分")
                                        .arg(s.totalFocusMinutes / 60)
                                        .arg(s.totalFocusMinutes % 60));
    } else {
        ui->statFocusValue->setText(QStringLiteral("%1 分钟").arg(s.totalFocusMinutes));
    }
    ui->statPomoValue->setText(QStringLiteral("%1 个").arg(s.totalPomodoros));
    ui->statInterruptValue->setText(QStringLiteral("%1 次").arg(s.interruptions));
}

void StatsPage::updateChart()
{
    QStringList labels;
    QVector<int> values;

    const QDate today = QDate::currentDate();
    for (int i = 6; i >= 0; --i) {
        const QDate d = today.addDays(-i);
        labels << QStringLiteral("%1/%2").arg(d.month()).arg(d.day());
        int minutes = 0;
        if (m_stats) {
            minutes = m_stats->summaryForRange(d, d).totalFocusMinutes;
        }
        values << minutes;
    }

    ui->barChart->setUnit(QStringLiteral("分钟"));
    ui->barChart->setData(labels, values, values.size() - 1); // 最后一根是今天
}

void StatsPage::clearTagLayout()
{
    while (QLayoutItem *item = ui->tagLayout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
}

void StatsPage::updateTagBars()
{
    clearTagLayout();

    QVector<QPair<QString, Statistics::Summary>> rows;
    if (m_stats) {
        const auto r = currentRange();
        const auto byTag = m_stats->summaryByTag(r.first, r.second);
        for (auto it = byTag.constBegin(); it != byTag.constEnd(); ++it) {
            if (it.value().totalFocusMinutes > 0) {
                rows.append({it.key(), it.value()});
            }
        }
    }

    if (rows.isEmpty()) {
        auto *empty = new QLabel(QStringLiteral("暂无专注记录"), ui->tagContainer);
        empty->setObjectName(QStringLiteral("cardSub"));
        ui->tagLayout->addWidget(empty);
        ui->tagLayout->addStretch();
        return;
    }

    std::sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) {
        return a.second.totalFocusMinutes > b.second.totalFocusMinutes;
    });

    int maxMinutes = 1;
    for (const auto &r : rows) {
        maxMinutes = qMax(maxMinutes, r.second.totalFocusMinutes);
    }

    for (const auto &r : rows) {
        auto *row = new QWidget(ui->tagContainer);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(12);

        auto *name = new QLabel(r.first, row);
        name->setMinimumWidth(56);
        name->setMaximumWidth(56);

        auto *bar = new QProgressBar(row);
        bar->setTextVisible(false);
        bar->setFixedHeight(8);
        bar->setRange(0, maxMinutes);
        bar->setValue(r.second.totalFocusMinutes);

        auto *value = new QLabel(QStringLiteral("%1 分").arg(r.second.totalFocusMinutes), row);
        value->setObjectName(QStringLiteral("cardSub"));
        value->setMinimumWidth(56);
        value->setMaximumWidth(56);
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        h->addWidget(name);
        h->addWidget(bar, 1);
        h->addWidget(value);

        ui->tagLayout->addWidget(row);
    }
    ui->tagLayout->addStretch();
}
