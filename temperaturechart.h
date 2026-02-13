#ifndef TEMPERATURECHART_H
#define TEMPERATURECHART_H

#include <QWidget>
#include <QVector>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QDateTime>

QT_CHARTS_USE_NAMESPACE

class TemperatureChart : public QWidget
{
    Q_OBJECT

public:
    explicit TemperatureChart(QWidget *parent = nullptr);
    ~TemperatureChart();

    void addDataPoint(const QVector<double> &temperatures);
    void clearData();
    void setMaxDataPoints(int max);
    void setYAxisRange(double min, double max);
    void setChannelVisible(int channel, bool visible);
    void setAutoScale(bool autoScale);

private:
    QChart *m_chart;
    QChartView *m_chartView;
    QVector<QLineSeries*> m_series;
    QVector<QColor> m_colors;
    
    QValueAxis *m_axisX;
    QValueAxis *m_axisY;
    
    int m_maxDataPoints;
    double m_yMin;
    double m_yMax;
    bool m_autoScale;
    int m_dataPointCount;
    
    void setupChart();
    void updateAxisRange();
};

#endif // TEMPERATURECHART_H
