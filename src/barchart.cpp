#include "barchart.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPaintEvent>
#include <QtMath>

namespace {
const QColor COLOR_BAR     = QColor("#3f7d5c"); // 常规柱：绿色
const QColor COLOR_BAR_HI  = QColor("#e8553a"); // 今天：番茄红
const QColor COLOR_TEXT    = QColor("#2b2b2b");
const QColor COLOR_MUTED   = QColor("#8a8a8a");
const QColor COLOR_TRACK   = QColor("#f2f1ee");
const QColor COLOR_BASELINE = QColor("#e2e0db");
} // namespace

BarChart::BarChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(180);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BarChart::setData(const QStringList &labels, const QVector<int> &values, int highlightIndex)
{
    m_labels = labels;
    m_values = values;
    m_highlight = highlightIndex;
    update();
}

void BarChart::setUnit(const QString &unit)
{
    m_unit = unit;
    update();
}

void BarChart::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area = rect().adjusted(6, 6, -6, -6);
    const qreal topPad = 26.0;    // 顶部留出数值文字的位置
    const qreal bottomPad = 24.0; // 底部留出星期/日期标签

    // 无数据时的空状态
    int maxValue = 0;
    for (int v : m_values) {
        maxValue = qMax(maxValue, v);
    }
    if (m_values.isEmpty() || maxValue <= 0) {
        p.setPen(COLOR_MUTED);
        QFont f = font();
        f.setPointSize(10);
        p.setFont(f);
        p.drawText(area, Qt::AlignCenter, QStringLiteral("暂无专注记录，完成一个番茄后这里就会有数据"));
        return;
    }

    const qreal plotTop = area.top() + topPad;
    const qreal plotBottom = area.bottom() - bottomPad;
    const qreal plotHeight = plotBottom - plotTop;
    const int n = m_values.size();
    const qreal slotWidth = area.width() / n;
    const qreal barWidth = qMin<qreal>(46.0, slotWidth * 0.52);

    // 基线
    p.setPen(QPen(COLOR_BASELINE, 1));
    p.drawLine(QPointF(area.left(), plotBottom), QPointF(area.right(), plotBottom));

    QFont valueFont = font();
    valueFont.setPointSize(9);
    valueFont.setBold(true);
    QFont labelFont = font();
    labelFont.setPointSize(9);

    for (int i = 0; i < n; ++i) {
        const qreal cx = area.left() + slotWidth * (i + 0.5);
        const int value = m_values.at(i);
        const qreal h = plotHeight * (qreal(value) / qreal(maxValue));
        const QRectF barRect(cx - barWidth / 2.0, plotBottom - h, barWidth, h);

        // 背景轨道，让空柱也有视觉体积
        QRectF trackRect(cx - barWidth / 2.0, plotTop, barWidth, plotHeight);
        p.setPen(Qt::NoPen);
        p.setBrush(COLOR_TRACK);
        p.drawRoundedRect(trackRect, barWidth / 2.4, barWidth / 2.4);

        if (value > 0) {
            p.setBrush(i == m_highlight ? COLOR_BAR_HI : COLOR_BAR);
            p.drawRoundedRect(barRect, barWidth / 2.4, barWidth / 2.4);

            p.setFont(valueFont);
            p.setPen(i == m_highlight ? COLOR_BAR_HI : COLOR_TEXT);
            p.drawText(QRectF(cx - slotWidth / 2.0, barRect.top() - 18.0, slotWidth, 16.0),
                       Qt::AlignCenter, QString::number(value));
        }

        // 底部标签
        p.setFont(labelFont);
        p.setPen(i == m_highlight ? COLOR_BAR_HI : COLOR_MUTED);
        p.drawText(QRectF(cx - slotWidth / 2.0, plotBottom + 4.0, slotWidth, 18.0),
                   Qt::AlignCenter, m_labels.value(i));
    }

    // 右上角单位说明
    p.setFont(labelFont);
    p.setPen(COLOR_MUTED);
    p.drawText(QRectF(area.left(), area.top(), area.width(), 16.0),
               Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("单位：%1").arg(m_unit));
}
