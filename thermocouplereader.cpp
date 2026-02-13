#include "thermocouplereader.h"
#include <QSerialPortInfo>
#include <QDebug>
#include <QtMath>
#include <QDateTime>

ThermocoupleReader::ThermocoupleReader(QObject *parent)
    : QObject(parent)
    , m_serialPort(new QSerialPort(this))
    , m_connected(false)
    , m_simulationMode(false)
    , m_randomGen(new QRandomGenerator(QRandomGenerator::global()->generate()))
    , m_simulationStartTime(0)
{
    initSimulation();
}

ThermocoupleReader::~ThermocoupleReader()
{
    disconnectFromDevice();
    delete m_randomGen;
}

void ThermocoupleReader::initSimulation()
{
    // Initialize simulation with realistic temperature profiles
    // Different base temperatures and patterns for each channel
    m_simChannels[0] = {25.0, 1.5, 25.0, 0.0};   // Room temp, stable
    m_simChannels[1] = {45.0, 3.0, 45.0, 0.5};   // Warmer, rising trend
    m_simChannels[2] = {85.0, 2.0, 85.0, -0.3};  // Hot, cooling
    m_simChannels[3] = {120.0, 4.0, 120.0, 0.0}; // Very hot, fluctuating
    m_simChannels[4] = {35.0, 2.5, 35.0, 0.2};   // Moderate, slow rise
    m_simChannels[5] = {60.0, 5.0, 60.0, 0.0};   // Warm, high variance
    
    m_simulationStartTime = QDateTime::currentMSecsSinceEpoch();
}

void ThermocoupleReader::setSimulationMode(bool enabled)
{
    if (m_simulationMode == enabled) {
        return;
    }
    
    m_simulationMode = enabled;
    
    if (enabled) {
        // In simulation mode, we're "connected"
        if (!m_connected) {
            m_connected = true;
            emit connectionStatusChanged(true);
        }
        // Reset simulation start time
        m_simulationStartTime = QDateTime::currentMSecsSinceEpoch();
    } else {
        // When disabling simulation, disconnect if not really connected
        if (!m_serialPort->isOpen()) {
            m_connected = false;
            emit connectionStatusChanged(false);
        }
    }
}

bool ThermocoupleReader::isSimulationMode() const
{
    return m_simulationMode;
}

void ThermocoupleReader::setSimulationTemperature(int channel, double baseTemp, double variance)
{
    if (channel >= 0 && channel < 6) {
        m_simChannels[channel].baseTemp = baseTemp;
        m_simChannels[channel].variance = variance;
        m_simChannels[channel].currentTemp = baseTemp;
    }
}

double ThermocoupleReader::generateSimulatedTemp(int channel)
{
    if (channel < 0 || channel >= 6) {
        return -999.99;
    }
    
    SimChannel &ch = m_simChannels[channel];
    
    // Add some realistic variation
    double noise = (m_randomGen->generateDouble() - 0.5) * ch.variance;
    
    // Add slow trend oscillation
    qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_simulationStartTime;
    double timeFactor = elapsed / 1000.0; // seconds
    
    // Different oscillation patterns for each channel
    double oscillation = 0.0;
    switch (channel) {
    case 0: // Slow sine wave
        oscillation = qSin(timeFactor * 0.1) * 2.0;
        break;
    case 1: // Rising with small oscillation
        oscillation = qSin(timeFactor * 0.2) * 1.5 + ch.trend * timeFactor * 0.1;
        break;
    case 2: // Cooling curve
        oscillation = qSin(timeFactor * 0.15) * 2.0 - ch.trend * timeFactor * 0.2;
        break;
    case 3: // High frequency noise + slow drift
        oscillation = qSin(timeFactor * 0.05) * 5.0 + qSin(timeFactor * 0.5) * 1.0;
        break;
    case 4: // Step changes
        oscillation = ((int)(timeFactor / 10) % 3) * 3.0;
        break;
    case 5: // Random walk
        ch.trend += (m_randomGen->generateDouble() - 0.5) * 0.1;
        ch.trend = qBound(-0.5, ch.trend, 0.5);
        oscillation = ch.trend * timeFactor * 0.5;
        break;
    }
    
    // Calculate new temperature
    double newTemp = ch.baseTemp + oscillation + noise;
    
    // Smooth transition
    ch.currentTemp = ch.currentTemp * 0.7 + newTemp * 0.3;
    
    // Keep within realistic K-type thermocouple range (-200 to 1350 C)
    ch.currentTemp = qBound(-200.0, ch.currentTemp, 1350.0);
    
    return ch.currentTemp;
}

bool ThermocoupleReader::connectToDevice(const QString &portName, int baudRate)
{
    if (m_simulationMode) {
        // In simulation mode, just mark as connected
        m_connected = true;
        emit connectionStatusChanged(true);
        return true;
    }
    
    if (m_connected) {
        disconnectFromDevice();
    }

    m_serialPort->setPortName(portName);
    m_serialPort->setBaudRate(baudRate);
    m_serialPort->setDataBits(QSerialPort::Data8);
    m_serialPort->setParity(QSerialPort::NoParity);
    m_serialPort->setStopBits(QSerialPort::OneStop);
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if (m_serialPort->open(QIODevice::ReadWrite)) {
        m_connected = true;
        emit connectionStatusChanged(true);
        return true;
    } else {
        emit errorOccurred(tr("Failed to open serial port: %1").arg(m_serialPort->errorString()));
        return false;
    }
}

void ThermocoupleReader::disconnectFromDevice()
{
    if (m_simulationMode) {
        // In simulation mode, just mark as disconnected
        m_connected = false;
        emit connectionStatusChanged(false);
        return;
    }
    
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
    }
    m_connected = false;
    emit connectionStatusChanged(false);
}

bool ThermocoupleReader::isConnected() const
{
    if (m_simulationMode) {
        return m_connected;
    }
    return m_connected && m_serialPort->isOpen();
}

QVector<double> ThermocoupleReader::readAllChannels()
{
    QVector<double> temperatures;
    temperatures.reserve(6);

    if (!isConnected()) {
        emit errorOccurred(tr("Device not connected"));
        return temperatures;
    }

    if (m_simulationMode) {
        // Generate simulated data
        for (int i = 0; i < 6; ++i) {
            temperatures.append(generateSimulatedTemp(i));
        }
        emit dataReady(temperatures);
        return temperatures;
    }

    QByteArray response = sendCommand("READALL\r\n");

    for (int i = 0; i < 6; ++i) {
        double temp = parseChannelData(response, i);
        temperatures.append(temp);
    }

    return temperatures;
}

double ThermocoupleReader::readChannel(int channel)
{
    if (channel < 0 || channel > 5) {
        emit errorOccurred(tr("Invalid channel number: %1").arg(channel));
        return -999.99;
    }

    if (!isConnected()) {
        emit errorOccurred(tr("Device not connected"));
        return -999.99;
    }

    if (m_simulationMode) {
        return generateSimulatedTemp(channel);
    }

    QByteArray command = QString("READ%1\r\n").arg(channel + 1).toUtf8();
    QByteArray response = sendCommand(command);

    return parseChannelData(response, 0);
}

QStringList ThermocoupleReader::availablePorts() const
{
    if (m_simulationMode) {
        // Return a virtual port for simulation
        return QStringList() << "SIMULATION";
    }
    
    QStringList ports;
    const auto serialPortInfos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &portInfo : serialPortInfos) {
        ports << portInfo.portName();
    }
    return ports;
}

double ThermocoupleReader::voltageToTemperature(double voltageMicroVolts)
{
    double voltageMV = voltageMicroVolts / 1000.0;

    if (voltageMV >= -5.891 && voltageMV <= 0.0) {
        return voltageMV / 0.0395;
    } else if (voltageMV > 0.0 && voltageMV <= 20.644) {
        return voltageMV / 0.0406;
    } else if (voltageMV > 20.644 && voltageMV <= 54.886) {
        return 500.0 + (voltageMV - 20.644) / 0.0390;
    }

    return -999.99;
}

QByteArray ThermocoupleReader::sendCommand(const QByteArray &command)
{
    m_serialPort->write(command);
    m_serialPort->flush();

    if (m_serialPort->waitForReadyRead(1000)) {
        QByteArray response = m_serialPort->readAll();
        while (m_serialPort->waitForReadyRead(100)) {
            response += m_serialPort->readAll();
        }
        return response;
    }

    return QByteArray();
}

double ThermocoupleReader::parseChannelData(const QByteArray &data, int channel)
{
    if (data.isEmpty()) {
        return -999.99;
    }

    QString responseStr = QString::fromUtf8(data).trimmed();
    QStringList channels = responseStr.split(',');

    if (channel < channels.size()) {
        QString chData = channels[channel];
        QStringList parts = chData.split(':');
        if (parts.size() >= 2) {
            bool ok;
            double value = parts[1].toDouble(&ok);
            if (ok) {
                return value;
            }
        }
    }

    return -999.99;
}
