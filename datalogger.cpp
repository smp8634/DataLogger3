#include "datalogger.h"
#include <QDir>

DataLogger::DataLogger(QObject *parent)
    : QObject(parent)
    , m_file(nullptr)
    , m_stream(nullptr)
    , m_isLogging(false)
    , m_bytesWritten(0)
    , m_samplesLogged(0)
{
}

DataLogger::~DataLogger()
{
    stopLogging();
}

bool DataLogger::startLogging(const QString &filePath)
{
    if (m_isLogging) {
        stopLogging();
    }

    m_file = new QFile(filePath);
    if (!m_file->open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit errorOccurred(tr("Failed to open file for writing: %1").arg(filePath));
        delete m_file;
        m_file = nullptr;
        return false;
    }

    m_stream = new QTextStream(m_file);
    m_isLogging = true;
    m_samplesLogged = 0;
    m_bytesWritten = 0;

    writeHeader();

    emit loggingStarted(filePath);
    return true;
}

void DataLogger::stopLogging()
{
    if (!m_isLogging) {
        return;
    }

    if (m_stream) {
        m_stream->flush();
        delete m_stream;
        m_stream = nullptr;
    }

    if (m_file) {
        m_file->close();
        delete m_file;
        m_file = nullptr;
    }

    m_isLogging = false;
    emit loggingStopped();
}

bool DataLogger::isLogging() const
{
    return m_isLogging;
}

void DataLogger::logData(const QDateTime &timestamp, const QVector<double> &temperatures)
{
    if (!m_isLogging || !m_stream) {
        return;
    }

    QString line = timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz");

    for (double temp : temperatures) {
        line += QString(",%1").arg(temp, 0, 'f', 2);
    }

    // Pad with empty values if less than 6 channels
    for (int i = temperatures.size(); i < 6; ++i) {
        line += ",";
    }

    line += "\n";

    *m_stream << line;
    m_bytesWritten += line.toUtf8().size();
    m_samplesLogged++;

    if (m_samplesLogged % 10 == 0) {
        m_stream->flush();
    }

    emit dataLogged(timestamp, m_samplesLogged);
}

void DataLogger::logData(const QDateTime &timestamp, double ch1, double ch2, double ch3,
                        double ch4, double ch5, double ch6)
{
    QVector<double> temps;
    temps << ch1 << ch2 << ch3 << ch4 << ch5 << ch6;
    logData(timestamp, temps);
}

qint64 DataLogger::bytesWritten() const
{
    return m_bytesWritten;
}

int DataLogger::samplesLogged() const
{
    return m_samplesLogged;
}

void DataLogger::writeHeader()
{
    if (!m_stream) {
        return;
    }

    QString header = "Timestamp,Channel_1_C,Channel_2_C,Channel_3_C,Channel_4_C,Channel_5_C,Channel_6_C\n";
    *m_stream << header;
    *m_stream << "K-Type Thermocouple Data Logger\n";
    *m_stream << QString("Started: %1\n").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    *m_stream << "\n";
    m_stream->flush();

    m_bytesWritten += header.toUtf8().size();
}
