#ifndef TEMPERATURESTATISTICS_H
#define TEMPERATURESTATISTICS_H

#include <QObject>
#include <QVector>
#include <QDateTime>

class TemperatureStatistics : public QObject
{
    Q_OBJECT

public:
    explicit TemperatureStatistics(QObject *parent = nullptr);

    void reset();
    void addDataPoint(const QVector<double> &temperatures);
    
    double getMin(int channel) const;
    double getMax(int channel) const;
    double getAverage(int channel) const;
    int getSampleCount(int channel) const;
    double getCurrent(int channel) const;
    
    void getAllStats(int channel, double &current, double &min, double &max, double &avg, int &count) const;

signals:
    void statisticsUpdated();

private:
    struct ChannelStats {
        double min;
        double max;
        double sum;
        int count;
        double current;
        
        ChannelStats() : min(9999.0), max(-9999.0), sum(0.0), count(0), current(0.0) {}
    };
    
    QVector<ChannelStats> m_stats;
};

#endif // TEMPERATURESTATISTICS_H
