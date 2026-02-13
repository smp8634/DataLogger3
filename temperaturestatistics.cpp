#include "temperaturestatistics.h"

TemperatureStatistics::TemperatureStatistics(QObject *parent)
    : QObject(parent)
{
    m_stats.resize(6);
}

void TemperatureStatistics::reset()
{
    for (int i = 0; i < 6; ++i) {
        m_stats[i] = ChannelStats();
    }
    emit statisticsUpdated();
}

void TemperatureStatistics::addDataPoint(const QVector<double> &temperatures)
{
    for (int i = 0; i < 6 && i < temperatures.size(); ++i) {
        double temp = temperatures[i];
        m_stats[i].current = temp;
        m_stats[i].sum += temp;
        m_stats[i].count++;
        
        if (temp < m_stats[i].min) m_stats[i].min = temp;
        if (temp > m_stats[i].max) m_stats[i].max = temp;
    }
    emit statisticsUpdated();
}

double TemperatureStatistics::getMin(int channel) const
{
    if (channel >= 0 && channel < 6 && m_stats[channel].count > 0) {
        return m_stats[channel].min;
    }
    return 0.0;
}

double TemperatureStatistics::getMax(int channel) const
{
    if (channel >= 0 && channel < 6 && m_stats[channel].count > 0) {
        return m_stats[channel].max;
    }
    return 0.0;
}

double TemperatureStatistics::getAverage(int channel) const
{
    if (channel >= 0 && channel < 6 && m_stats[channel].count > 0) {
        return m_stats[channel].sum / m_stats[channel].count;
    }
    return 0.0;
}

int TemperatureStatistics::getSampleCount(int channel) const
{
    if (channel >= 0 && channel < 6) {
        return m_stats[channel].count;
    }
    return 0;
}

double TemperatureStatistics::getCurrent(int channel) const
{
    if (channel >= 0 && channel < 6) {
        return m_stats[channel].current;
    }
    return 0.0;
}

void TemperatureStatistics::getAllStats(int channel, double &current, double &min, double &max, double &avg, int &count) const
{
    if (channel >= 0 && channel < 6) {
        current = m_stats[channel].current;
        min = m_stats[channel].min;
        max = m_stats[channel].max;
        avg = (m_stats[channel].count > 0) ? m_stats[channel].sum / m_stats[channel].count : 0.0;
        count = m_stats[channel].count;
    } else {
        current = min = max = avg = 0.0;
        count = 0;
    }
}
