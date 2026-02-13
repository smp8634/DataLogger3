#ifndef THERMOCOUPLE_READER_H
#define THERMOCOUPLE_READER_H

#include <QObject>
#include <QSerialPort>
#include <QVector>
#include <QRandomGenerator>
#include <QTimer>

class ThermocoupleReader : public QObject
{
    Q_OBJECT

public:
    explicit ThermocoupleReader(QObject *parent = nullptr);
    ~ThermocoupleReader();

    bool connectToDevice(const QString &portName, int baudRate = 9600);
    void disconnectFromDevice();
    bool isConnected() const;

    QVector<double> readAllChannels();
    double readChannel(int channel);

    QStringList availablePorts() const;

    // Simulation mode
    void setSimulationMode(bool enabled);
    bool isSimulationMode() const;
    void setSimulationTemperature(int channel, double baseTemp, double variance = 2.0);

    // K-type thermocouple conversion (simplified)
    static double voltageToTemperature(double voltageMicroVolts);

signals:
    void connectionStatusChanged(bool connected);
    void errorOccurred(const QString &error);
    void dataReady(const QVector<double> &temperatures);

private:
    QSerialPort *m_serialPort;
    bool m_connected;
    bool m_simulationMode;
    QRandomGenerator *m_randomGen;
    
    // Simulation parameters for each channel
    struct SimChannel {
        double baseTemp;
        double variance;
        double currentTemp;
        double trend;
    };
    SimChannel m_simChannels[6];
    qint64 m_simulationStartTime;

    double parseChannelData(const QByteArray &data, int channel);
    QByteArray sendCommand(const QByteArray &command);
    
    // Simulation methods
    void initSimulation();
    double generateSimulatedTemp(int channel);
};

#endif // THERMOCOUPLE_READER_H
