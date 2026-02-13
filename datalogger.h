#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QVector>

class DataLogger : public QObject
{
    Q_OBJECT

public:
    explicit DataLogger(QObject *parent = nullptr);
    ~DataLogger();

    bool startLogging(const QString &filePath);
    void stopLogging();
    bool isLogging() const;

    void logData(const QDateTime &timestamp, const QVector<double> &temperatures);
    void logData(const QDateTime &timestamp, double ch1, double ch2, double ch3,
                 double ch4, double ch5, double ch6);

    qint64 bytesWritten() const;
    int samplesLogged() const;

signals:
    void loggingStarted(const QString &filePath);
    void loggingStopped();
    void dataLogged(const QDateTime &timestamp, int sampleCount);
    void errorOccurred(const QString &error);

private:
    QFile *m_file;
    QTextStream *m_stream;
    bool m_isLogging;
    qint64 m_bytesWritten;
    int m_samplesLogged;

    void writeHeader();
};

#endif // DATA_LOGGER_H
