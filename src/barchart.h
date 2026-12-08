#ifndef BARCHART_H
#define BARCHART_H

#include <QWidget>
#include <QStringList>
#include <QVector>

/**
 * 极简柱状图：用于统计页展示「近 7 天专注时长」。
 *
 * 刻意不依赖 Qt Charts —— 整个项目只需要这一处图表，
 * 手绘更轻，也和主界面的自绘圆环风格一致。
 */
class BarChart : public QWidget
{
    Q_OBJECT

public:
    explicit BarChart(QWidget *parent = nullptr);

    // labels 与 values 长度需一致；highlightIndex 为高亮柱（一般是今天）
    void setData(const QStringList &labels, const QVector<int> &values, int highlightIndex = -1);
    void setUnit(const QString &unit);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList m_labels;
    QVector<int> m_values;
    int m_highlight = -1;
    QString m_unit = QStringLiteral("分钟");
};

#endif // BARCHART_H
