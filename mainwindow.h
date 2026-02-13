#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QDateTime>
#include <QVector>
#include <QTableWidgetItem>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ThermocoupleReader;
class DataLogger;
class TemperatureChart;
class TemperatureStatistics;
class TemperatureAlarm;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_startButton_clicked();
    void on_stopButton_clicked();
    void on_savePathButton_clicked();
    void on_connectButton_clicked();
    void on_disconnectButton_clicked();
    void updateTemperatures();
    void on_logIntervalSpinBox_valueChanged(int value);
    void on_simulationCheckBox_stateChanged(int state);
    
    // Chart controls
    void on_zoomInButton_clicked();
    void on_zoomOutButton_clicked();
    void on_resetZoomButton_clicked();
    void on_clearChartButton_clicked();
    
    // Statistics
    void on_resetStatsButton_clicked();
    void updateStatistics();
    
    // Alarms
    void on_clearAlarmLogButton_clicked();
    void on_resetAlarmsButton_clicked();
    void onAlarmTriggered(int channel, const QString &message);
    void onAlarmCleared(int channel);
    void onAlarmStatusChanged(int channel, bool active);
    void updateAlarmTable();
    
    // Menu actions
    void on_actionExportCSV_triggered();
    void on_actionExportJSON_triggered();
    void on_actionExit_triggered();
    void on_actionAbout_triggered();
    void on_actionShowGrid_triggered(bool checked);
    void on_actionAutoScale_triggered(bool checked);

private:
    void setupUI();
    void updateChannelDisplay(int channel, double temperature);
    void setupStatisticsTable();
    void setupAlarmsTable();
    void exportData(const QString &format);

    Ui::MainWindow *ui;
    ThermocoupleReader *m_reader;
    DataLogger *m_logger;
    TemperatureChart *m_chart;
    TemperatureStatistics *m_statistics;
    TemperatureAlarm *m_alarm;
    QTimer *m_readTimer;
    bool m_isLogging;
    QString m_savePath;
    
    // Alarm table checkboxes
    QVector<QTableWidgetItem*> m_alarmMinItems;
    QVector<QTableWidgetItem*> m_alarmMaxItems;
    QVector<QTableWidgetItem*> m_alarmStatusItems;
};

#endif // MAINWINDOW_H
