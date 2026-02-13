#ifndef TEMPERATUREALARM_H
#define TEMPERATUREALARM_H

#include <QObject>
#include <QVector>
#include <QDateTime>

class TemperatureAlarm : public QObject
{
    Q_OBJECT

public:
    struct AlarmConfig {
        double minThreshold;
        double maxThreshold;
        bool enabled;
        bool minActive;
        bool maxActive;
        
        AlarmConfig() : minThreshold(-200.0), maxThreshold(1350.0), 
                        enabled(false), minActive(false), maxActive(false) {}
    };

    explicit TemperatureAlarm(QObject *parent = nullptr);

    void setThreshold(int channel, double min, double max);
    void enableAlarm(int channel, bool enabled);
    void checkTemperatures(const QVector<double> &temperatures, const QDateTime &timestamp);
    
    bool isAlarmActive(int channel) const;
    bool isMinAlarm(int channel) const;
    bool isMaxAlarm(int channel) const;
    QString getAlarmMessage(int channel) const;
    
    void resetAlarms();

signals:
    void alarmTriggered(int channel, const QString &message);
    void alarmCleared(int channel);
    void alarmStatusChanged(int channel, bool active);

private:
    QVector<AlarmConfig> m_alarms;
};

#endif // TEMPERATUREALARM_H
