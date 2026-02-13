#include "temperaturealarm.h"

TemperatureAlarm::TemperatureAlarm(QObject *parent)
    : QObject(parent)
{
    m_alarms.resize(6);
    
    // Default alarm ranges for K-type thermocouples
    for (int i = 0; i < 6; ++i) {
        m_alarms[i].minThreshold = -50.0;
        m_alarms[i].maxThreshold = 300.0;
        m_alarms[i].enabled = false;
    }
}

void TemperatureAlarm::setThreshold(int channel, double min, double max)
{
    if (channel >= 0 && channel < 6) {
        m_alarms[channel].minThreshold = min;
        m_alarms[channel].maxThreshold = max;
    }
}

void TemperatureAlarm::enableAlarm(int channel, bool enabled)
{
    if (channel >= 0 && channel < 6) {
        m_alarms[channel].enabled = enabled;
        if (!enabled) {
            // Clear alarm when disabled
            if (m_alarms[channel].minActive || m_alarms[channel].maxActive) {
                m_alarms[channel].minActive = false;
                m_alarms[channel].maxActive = false;
                emit alarmCleared(channel);
                emit alarmStatusChanged(channel, false);
            }
        }
    }
}

void TemperatureAlarm::checkTemperatures(const QVector<double> &temperatures, const QDateTime &timestamp)
{
    for (int i = 0; i < 6 && i < temperatures.size(); ++i) {
        if (!m_alarms[i].enabled) continue;
        
        double temp = temperatures[i];
        bool wasActive = m_alarms[i].minActive || m_alarms[i].maxActive;
        
        // Check min threshold
        if (temp < m_alarms[i].minThreshold) {
            if (!m_alarms[i].minActive) {
                m_alarms[i].minActive = true;
                QString msg = QString("CH%1 LOW: %2C < %3C at %4")
                    .arg(i + 1)
                    .arg(temp, 0, 'f', 1)
                    .arg(m_alarms[i].minThreshold, 0, 'f', 1)
                    .arg(timestamp.toString("hh:mm:ss"));
                emit alarmTriggered(i, msg);
                emit alarmStatusChanged(i, true);
            }
        } else {
            if (m_alarms[i].minActive) {
                m_alarms[i].minActive = false;
                if (!m_alarms[i].maxActive) {
                    emit alarmCleared(i);
                    emit alarmStatusChanged(i, false);
                }
            }
        }
        
        // Check max threshold
        if (temp > m_alarms[i].maxThreshold) {
            if (!m_alarms[i].maxActive) {
                m_alarms[i].maxActive = true;
                QString msg = QString("CH%1 HIGH: %2C > %3C at %4")
                    .arg(i + 1)
                    .arg(temp, 0, 'f', 1)
                    .arg(m_alarms[i].maxThreshold, 0, 'f', 1)
                    .arg(timestamp.toString("hh:mm:ss"));
                emit alarmTriggered(i, msg);
                emit alarmStatusChanged(i, true);
            }
        } else {
            if (m_alarms[i].maxActive) {
                m_alarms[i].maxActive = false;
                if (!m_alarms[i].minActive) {
                    emit alarmCleared(i);
                    emit alarmStatusChanged(i, false);
                }
            }
        }
    }
}

bool TemperatureAlarm::isAlarmActive(int channel) const
{
    if (channel >= 0 && channel < 6) {
        return m_alarms[channel].minActive || m_alarms[channel].maxActive;
    }
    return false;
}

bool TemperatureAlarm::isMinAlarm(int channel) const
{
    if (channel >= 0 && channel < 6) {
        return m_alarms[channel].minActive;
    }
    return false;
}

bool TemperatureAlarm::isMaxAlarm(int channel) const
{
    if (channel >= 0 && channel < 6) {
        return m_alarms[channel].maxActive;
    }
    return false;
}

QString TemperatureAlarm::getAlarmMessage(int channel) const
{
    if (channel >= 0 && channel < 6) {
        if (m_alarms[channel].minActive) {
            return QString("CH%1: Below %2C").arg(channel + 1).arg(m_alarms[channel].minThreshold);
        } else if (m_alarms[channel].maxActive) {
            return QString("CH%1: Above %2C").arg(channel + 1).arg(m_alarms[channel].maxThreshold);
        }
    }
    return QString();
}

void TemperatureAlarm::resetAlarms()
{
    for (int i = 0; i < 6; ++i) {
        bool wasActive = m_alarms[i].minActive || m_alarms[i].maxActive;
        m_alarms[i].minActive = false;
        m_alarms[i].maxActive = false;
        if (wasActive) {
            emit alarmCleared(i);
            emit alarmStatusChanged(i, false);
        }
    }
}
