#include "temperaturechart.h"
#include <QVBoxLayout>
#include <QRandomGenerator>
#include <QtCharts/QLegendMarker>

TemperatureChart::TemperatureChart(QWidget *parent)
    : QWidget(parent)
    , m_maxDataPoints(100)
    , m_yMin(0.0)
    , m_yMax(100.0)
    , m_autoScale(true)
    , m_dataPointCount(0)
{
    m_colors << QColor(255, 99, 71)    // Red
             << QColor(30, 144, 255)   // Blue
             << QColor(50, 205, 50)    // Green
             << QColor(255, 20, 147)   // Magenta
             << QColor(0, 206, 209)    // Cyan
             << QColor(255, 165, 0);   // Orange
    
    setupChart();
}

TemperatureChart::~TemperatureChart()
{
}

void TemperatureChart::setupChart()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    
    m_chart = new QChart();
    m_chart->setTitle("Temperature History");
    m_chart->setTitleFont(QFont("Arial", 12, QFont::Bold));
    m_chart->setAnimationOptions(QChart::SeriesAnimations);
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignRight);
    m_chart->legend()->setFont(QFont("Arial", 9));
    
    // Create series for each channel
    for (int i = 0; i < 6; ++i) {
        QLineSeries *series = new QLineSeries(this);
        series->setName(QString("CH%1").arg(i + 1));
        series->setColor(m_colors[i]);
        series->setPen(QPen(m_colors[i], 2));
        series->setUseOpenGL(true);
        m_series.append(series);
        m_chart->addSeries(series);
    }
    
    // Create axes
    m_axisX = new QValueAxis(this);
    m_axisX->setTitleText("Samples");
    m_axisX->setLabelFormat("%d");
    m_axisX->setRange(0, m_maxDataPoints);
    m_axisX->setGridLineVisible(true);
    m_axisX->setMinorGridLineVisible(false);
    
    m_axisY = new QValueAxis(this);
    m_axisY->setTitleText("Temperature (C)");
    m_axisY->setLabelFormat("%.1f");
    m_axisY->setRange(m_yMin, m_yMax);
    m_axisY->setGridLineVisible(true);
    m_axisY->setMinorGridLineVisible(true);
    
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    
    // Attach axes to series
    for (int i = 0; i < 6; ++i) {
        m_series[i]->attachAxis(m_axisX);
        m_series[i]->attachAxis(m_axisY);
    }
    
    m_chartView = new QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setRubberBand(QChartView::HorizontalRubberBand);
    
    layout->addWidget(m_chartView);
}

void TemperatureChart::addDataPoint(const QVector<double> &temperatures)
{
    // Remove oldest point if exceeded max
    if (m_dataPointCount >= m_maxDataPoints) {
        for (int i = 0; i < 6; ++i) {
            if (m_series[i]->count() > 0) {
                m_series[i]->remove(0);
            }
        }
        // Shift all points left by adjusting x values
        for (int i = 0; i < 6; ++i) {
            QVector<QPointF> points = m_series[i]->pointsVector();
            for (int j = 0; j < points.size(); ++j) {
                points[j].setX(j);
            }
            m_series[i]->replace(points);
        }
    } else {
        m_dataPointCount++;
    }
    
    // Add new points
    for (int i = 0; i < 6 && i < temperatures.size(); ++i) {
        double x = m_series[i]->count();
        m_series[i]->append(x, temperatures[i]);
    }
    
    // Update axis range
    updateAxisRange();
}

void TemperatureChart::updateAxisRange()
{
    // Update X axis
    int maxPoints = 0;
    for (int i = 0; i < 6; ++i) {
        if (m_series[i]->count() > maxPoints) {
            maxPoints = m_series[i]->count();
        }
    }
    
    if (maxPoints < m_maxDataPoints) {
        m_axisX->setRange(0, m_maxDataPoints);
    } else {
        m_axisX->setRange(0, maxPoints);
    }
    
    // Auto-scale Y axis if enabled
    if (m_autoScale && maxPoints > 0) {
        double minTemp = 9999.0;
        double maxTemp = -9999.0;
        
        for (int i = 0; i < 6; ++i) {
            QVector<QPointF> points = m_series[i]->pointsVector();
            for (const QPointF &point : points) {
                if (point.y() < minTemp) minTemp = point.y();
                if (point.y() > maxTemp) maxTemp = point.y();
            }
        }
        
        // Add margin
        double range = maxTemp - minTemp;
        if (range < 10) range = 10;
        
        m_axisY->setRange(minTemp - range * 0.1, maxTemp + range * 0.1);
    }
}

void TemperatureChart::clearData()
{
    for (int i = 0; i < 6; ++i) {
        m_series[i]->clear();
    }
    m_dataPointCount = 0;
    m_axisX->setRange(0, m_maxDataPoints);
}

void TemperatureChart::setMaxDataPoints(int max)
{
    m_maxDataPoints = max;
    
    // Remove excess points if necessary
    for (int i = 0; i < 6; ++i) {
        while (m_series[i]->count() > m_maxDataPoints) {
            m_series[i]->remove(0);
        }
    }
    
    updateAxisRange();
}

void TemperatureChart::setYAxisRange(double min, double max)
{
    m_yMin = min;
    m_yMax = max;
    m_autoScale = false;
    m_axisY->setRange(m_yMin, m_yMax);
}

void TemperatureChart::setChannelVisible(int channel, bool visible)
{
    if (channel >= 0 && channel < 6) {
        m_series[channel]->setVisible(visible);
        m_chart->legend()->markers(m_series[channel])[0]->setVisible(visible);
    }
}

void TemperatureChart::setAutoScale(bool autoScale)
{
    m_autoScale = autoScale;
    if (autoScale) {
        updateAxisRange();
    }
}
