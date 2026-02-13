#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "thermocouplereader.h"
#include "datalogger.h"
#include "temperaturechart.h"
#include "temperaturestatistics.h"
#include "temperaturealarm.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QCheckBox>
#include <QDoubleSpinBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_reader(new ThermocoupleReader(this))
    , m_logger(new DataLogger(this))
    , m_chart(new TemperatureChart(this))
    , m_statistics(new TemperatureStatistics(this))
    , m_alarm(new TemperatureAlarm(this))
    , m_readTimer(new QTimer(this))
    , m_isLogging(false)
{
    ui->setupUi(this);
    setupUI();

    connect(m_readTimer, &QTimer::timeout, this, &MainWindow::updateTemperatures);
    connect(m_reader, &ThermocoupleReader::connectionStatusChanged, this, [this](bool connected) {
        ui->connectButton->setEnabled(!connected);
        ui->disconnectButton->setEnabled(connected);
        ui->startButton->setEnabled(connected && !m_savePath.isEmpty());
    });

    connect(m_reader, &ThermocoupleReader::errorOccurred, this, [this](const QString &error) {
        QMessageBox::critical(this, tr("Error"), error);
    });
    
    connect(m_statistics, &TemperatureStatistics::statisticsUpdated, this, &MainWindow::updateStatistics);
    connect(m_alarm, &TemperatureAlarm::alarmTriggered, this, &MainWindow::onAlarmTriggered);
    connect(m_alarm, &TemperatureAlarm::alarmCleared, this, &MainWindow::onAlarmCleared);
    connect(m_alarm, &TemperatureAlarm::alarmStatusChanged, this, &MainWindow::onAlarmStatusChanged);
}

MainWindow::~MainWindow()
{
    if (m_isLogging) {
        m_logger->stopLogging();
    }
    delete ui;
}

void MainWindow::setupUI()
{
    setWindowTitle(tr("K-Type Thermocouple Data Logger"));

    ui->disconnectButton->setEnabled(false);
    ui->stopButton->setEnabled(false);
    ui->startButton->setEnabled(false);

    QStringList ports = m_reader->availablePorts();
    ui->portComboBox->addItems(ports);

    m_savePath = QDir::homePath() + "/thermocouple_data.csv";
    ui->savePathLineEdit->setText(m_savePath);
    
    // Add chart to UI
    QVBoxLayout *chartLayout = new QVBoxLayout(ui->chartWidget);
    chartLayout->setContentsMargins(0, 0, 0, 0);
    chartLayout->addWidget(m_chart);
    ui->chartWidget->setLayout(chartLayout);
    
    // Connect simulation checkbox
    connect(ui->simulationCheckBox, &QCheckBox::stateChanged, this, &MainWindow::on_simulationCheckBox_stateChanged);
    
    // Connect chart controls
    connect(ui->zoomInButton, &QPushButton::clicked, this, &MainWindow::on_zoomInButton_clicked);
    connect(ui->zoomOutButton, &QPushButton::clicked, this, &MainWindow::on_zoomOutButton_clicked);
    connect(ui->resetZoomButton, &QPushButton::clicked, this, &MainWindow::on_resetZoomButton_clicked);
    connect(ui->clearChartButton, &QPushButton::clicked, this, &MainWindow::on_clearChartButton_clicked);
    connect(ui->resetStatsButton, &QPushButton::clicked, this, &MainWindow::on_resetStatsButton_clicked);
    connect(ui->clearAlarmLogButton, &QPushButton::clicked, this, &MainWindow::on_clearAlarmLogButton_clicked);
    connect(ui->resetAlarmsButton, &QPushButton::clicked, this, &MainWindow::on_resetAlarmsButton_clicked);
    
    // Setup tables
    setupStatisticsTable();
    setupAlarmsTable();
    
    // Setup status bar
    statusBar()->showMessage(tr("Ready"));
}

void MainWindow::setupStatisticsTable()
{
    ui->statisticsTable->setItem(0, 0, new QTableWidgetItem("CH1"));
    ui->statisticsTable->setItem(1, 0, new QTableWidgetItem("CH2"));
    ui->statisticsTable->setItem(2, 0, new QTableWidgetItem("CH3"));
    ui->statisticsTable->setItem(3, 0, new QTableWidgetItem("CH4"));
    ui->statisticsTable->setItem(4, 0, new QTableWidgetItem("CH5"));
    ui->statisticsTable->setItem(5, 0, new QTableWidgetItem("CH6"));
    
    for (int row = 0; row < 6; ++row) {
        for (int col = 1; col < 6; ++col) {
            ui->statisticsTable->setItem(row, col, new QTableWidgetItem("--"));
            ui->statisticsTable->item(row, col)->setTextAlignment(Qt::AlignCenter);
        }
    }
}

void MainWindow::setupAlarmsTable()
{
    QStringList channels = {"CH1", "CH2", "CH3", "CH4", "CH5", "CH6"};
    
    for (int row = 0; row < 6; ++row) {
        ui->alarmsTable->setItem(row, 0, new QTableWidgetItem(channels[row]));
        
        // Enable checkbox
        QCheckBox *enableCheck = new QCheckBox(this);
        enableCheck->setChecked(false);
        connect(enableCheck, &QCheckBox::stateChanged, [this, row](int state) {
            m_alarm->enableAlarm(row, state == Qt::Checked);
        });
        ui->alarmsTable->setCellWidget(row, 1, enableCheck);
        
        // Min threshold
        QDoubleSpinBox *minSpin = new QDoubleSpinBox(this);
        minSpin->setRange(-200, 1350);
        minSpin->setValue(-50);
        minSpin->setDecimals(1);
        connect(minSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this, row](double val) {
            double maxVal = m_alarm->isMaxAlarm(row) ? 1350 : 1350;
            m_alarm->setThreshold(row, val, maxVal);
        });
        ui->alarmsTable->setCellWidget(row, 2, minSpin);
        
        // Max threshold
        QDoubleSpinBox *maxSpin = new QDoubleSpinBox(this);
        maxSpin->setRange(-200, 1350);
        maxSpin->setValue(300);
        maxSpin->setDecimals(1);
        connect(maxSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this, row](double val) {
            QDoubleSpinBox *minSpin = qobject_cast<QDoubleSpinBox*>(ui->alarmsTable->cellWidget(row, 2));
            double minVal = minSpin ? minSpin->value() : -50;
            m_alarm->setThreshold(row, minVal, val);
        });
        ui->alarmsTable->setCellWidget(row, 3, maxSpin);
        
        // Status
        QTableWidgetItem *statusItem = new QTableWidgetItem("OK");
        statusItem->setBackground(Qt::green);
        ui->alarmsTable->setItem(row, 4, statusItem);
    }
}

void MainWindow::on_connectButton_clicked()
{
    QString portName = ui->portComboBox->currentText();
    if (m_reader->connectToDevice(portName)) {
        ui->statusLabel->setText(tr("Connected to %1").arg(portName));
        statusBar()->showMessage(tr("Connected to %1").arg(portName));
    } else {
        ui->statusLabel->setText(tr("Failed to connect"));
        statusBar()->showMessage(tr("Failed to connect"));
    }
}

void MainWindow::on_disconnectButton_clicked()
{
    if (m_isLogging) {
        on_stopButton_clicked();
    }
    m_reader->disconnectFromDevice();
    ui->statusLabel->setText(tr("Disconnected"));
    statusBar()->showMessage(tr("Disconnected"));
}

void MainWindow::on_startButton_clicked()
{
    if (!m_reader->isConnected()) {
        QMessageBox::warning(this, tr("Warning"), tr("Please connect to device first"));
        return;
    }

    if (!m_logger->startLogging(m_savePath)) {
        QMessageBox::critical(this, tr("Error"), tr("Failed to start logging"));
        return;
    }

    int interval = ui->logIntervalSpinBox->value();
    m_readTimer->start(interval);
    m_isLogging = true;

    ui->startButton->setEnabled(false);
    ui->stopButton->setEnabled(true);
    ui->statusLabel->setText(tr("Logging..."));
    statusBar()->showMessage(tr("Logging started - %1").arg(m_savePath));
}

void MainWindow::on_stopButton_clicked()
{
    m_readTimer->stop();
    m_logger->stopLogging();
    m_isLogging = false;

    ui->startButton->setEnabled(true);
    ui->stopButton->setEnabled(false);
    ui->statusLabel->setText(tr("Logging stopped"));
    statusBar()->showMessage(tr("Logging stopped"));
}

void MainWindow::on_savePathButton_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this,
        tr("Save Data"), m_savePath, tr("CSV Files (*.csv);;All Files (*)"));
    if (!fileName.isEmpty()) {
        m_savePath = fileName;
        ui->savePathLineEdit->setText(m_savePath);
        ui->startButton->setEnabled(m_reader->isConnected());
    }
}

void MainWindow::updateTemperatures()
{
    QVector<double> temperatures = m_reader->readAllChannels();
    QDateTime timestamp = QDateTime::currentDateTime();

    for (int i = 0; i < 6 && i < temperatures.size(); ++i) {
        updateChannelDisplay(i, temperatures[i]);
    }

    m_logger->logData(timestamp, temperatures);
    m_chart->addDataPoint(temperatures);
    m_statistics->addDataPoint(temperatures);
    m_alarm->checkTemperatures(temperatures, timestamp);
}

void MainWindow::updateChannelDisplay(int channel, double temperature)
{
    QString tempStr = QString::number(temperature, 'f', 2) + " C";
    QString color = "#f0f0f0";
    
    // Color coding based on temperature
    if (temperature < 0) {
        color = "#cce5ff"; // Blue for cold
    } else if (temperature < 50) {
        color = "#d4edda"; // Green for normal
    } else if (temperature < 100) {
        color = "#fff3cd"; // Yellow for warm
    } else {
        color = "#f8d7da"; // Red for hot
    }
    
    QString style = QString("background-color: %1; border: 2px solid #ccc; border-radius: 5px;").arg(color);
    
    switch (channel) {
    case 0: 
        ui->ch1TempLabel->setText(tempStr);
        ui->ch1TempLabel->setStyleSheet(style);
        break;
    case 1: 
        ui->ch2TempLabel->setText(tempStr);
        ui->ch2TempLabel->setStyleSheet(style);
        break;
    case 2: 
        ui->ch3TempLabel->setText(tempStr);
        ui->ch3TempLabel->setStyleSheet(style);
        break;
    case 3: 
        ui->ch4TempLabel->setText(tempStr);
        ui->ch4TempLabel->setStyleSheet(style);
        break;
    case 4: 
        ui->ch5TempLabel->setText(tempStr);
        ui->ch5TempLabel->setStyleSheet(style);
        break;
    case 5: 
        ui->ch6TempLabel->setText(tempStr);
        ui->ch6TempLabel->setStyleSheet(style);
        break;
    }
}

void MainWindow::on_logIntervalSpinBox_valueChanged(int value)
{
    if (m_readTimer->isActive()) {
        m_readTimer->setInterval(value);
    }
}

void MainWindow::on_simulationCheckBox_stateChanged(int state)
{
    bool simulationEnabled = (state == Qt::Checked);
    
    m_reader->setSimulationMode(simulationEnabled);
    
    if (simulationEnabled) {
        ui->portComboBox->clear();
        ui->portComboBox->addItem("SIMULATION");
        ui->portComboBox->setEnabled(false);
        ui->connectButton->setEnabled(true);
        ui->statusLabel->setText(tr("Simulation mode enabled - Ready to connect"));
        statusBar()->showMessage(tr("Simulation mode enabled"));
        
        // Auto-connect in simulation mode
        on_connectButton_clicked();
    } else {
        ui->portComboBox->setEnabled(true);
        ui->portComboBox->clear();
        QStringList ports = m_reader->availablePorts();
        ui->portComboBox->addItems(ports);
        
        if (m_isLogging) {
            on_stopButton_clicked();
        }
        if (m_reader->isConnected()) {
            on_disconnectButton_clicked();
        }
        ui->statusLabel->setText(tr("Hardware mode - Select a serial port"));
        statusBar()->showMessage(tr("Hardware mode"));
    }
}

// Chart controls
void MainWindow::on_zoomInButton_clicked()
{
    // Implement zoom in
}

void MainWindow::on_zoomOutButton_clicked()
{
    // Implement zoom out
}

void MainWindow::on_resetZoomButton_clicked()
{
    // Implement reset zoom
}

void MainWindow::on_clearChartButton_clicked()
{
    m_chart->clearData();
}

// Statistics
void MainWindow::on_resetStatsButton_clicked()
{
    m_statistics->reset();
}

void MainWindow::updateStatistics()
{
    for (int i = 0; i < 6; ++i) {
        double current, min, max, avg;
        int count;
        m_statistics->getAllStats(i, current, min, max, avg, count);
        
        if (count > 0) {
            ui->statisticsTable->item(i, 1)->setText(QString::number(current, 'f', 2));
            ui->statisticsTable->item(i, 2)->setText(QString::number(min, 'f', 2));
            ui->statisticsTable->item(i, 3)->setText(QString::number(max, 'f', 2));
            ui->statisticsTable->item(i, 4)->setText(QString::number(avg, 'f', 2));
            ui->statisticsTable->item(i, 5)->setText(QString::number(count));
        }
    }
}

// Alarms
void MainWindow::on_clearAlarmLogButton_clicked()
{
    ui->alarmLogText->clear();
}

void MainWindow::on_resetAlarmsButton_clicked()
{
    m_alarm->resetAlarms();
}

void MainWindow::onAlarmTriggered(int channel, const QString &message)
{
    ui->alarmLogText->append(QString("<span style='color:red;'>ALARM: %1</span>").arg(message));
    updateAlarmTable();
    
    // Flash status bar
    statusBar()->showMessage(tr("ALARM: %1").arg(message), 5000);
}

void MainWindow::onAlarmCleared(int channel)
{
    ui->alarmLogText->append(QString("<span style='color:green;'>CLEARED: CH%1</span>").arg(channel + 1));
    updateAlarmTable();
}

void MainWindow::onAlarmStatusChanged(int channel, bool active)
{
    updateAlarmTable();
}

void MainWindow::updateAlarmTable()
{
    for (int i = 0; i < 6; ++i) {
        QTableWidgetItem *statusItem = ui->alarmsTable->item(i, 4);
        if (m_alarm->isAlarmActive(i)) {
            if (m_alarm->isMinAlarm(i)) {
                statusItem->setText("LOW");
                statusItem->setBackground(Qt::cyan);
            } else {
                statusItem->setText("HIGH");
                statusItem->setBackground(Qt::red);
            }
        } else {
            statusItem->setText("OK");
            statusItem->setBackground(Qt::green);
        }
    }
}

// Menu actions
void MainWindow::on_actionExportCSV_triggered()
{
    exportData("csv");
}

void MainWindow::on_actionExportJSON_triggered()
{
    exportData("json");
}

void MainWindow::exportData(const QString &format)
{
    QString fileName = QFileDialog::getSaveFileName(this,
        tr("Export Data"), QDir::homePath() + "/export." + format,
        format == "csv" ? tr("CSV Files (*.csv)") : tr("JSON Files (*.json)"));
    
    if (fileName.isEmpty()) return;
    
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, tr("Error"), tr("Failed to open file for writing"));
        return;
    }
    
    if (format == "json") {
        QJsonObject root;
        QJsonArray channels;
        
        for (int i = 0; i < 6; ++i) {
            double current, min, max, avg;
            int count;
            m_statistics->getAllStats(i, current, min, max, avg, count);
            
            QJsonObject channel;
            channel["channel"] = i + 1;
            channel["current"] = current;
            channel["min"] = min;
            channel["max"] = max;
            channel["average"] = avg;
            channel["samples"] = count;
            channels.append(channel);
        }
        
        root["channels"] = channels;
        root["export_time"] = QDateTime::currentDateTime().toString(Qt::ISODate);
        
        QJsonDocument doc(root);
        file.write(doc.toJson());
    } else {
        QTextStream stream(&file);
        stream << "Channel,Current,Min,Max,Average,Samples\n";
        
        for (int i = 0; i < 6; ++i) {
            double current, min, max, avg;
            int count;
            m_statistics->getAllStats(i, current, min, max, avg, count);
            stream << (i + 1) << "," << current << "," << min << "," 
                   << max << "," << avg << "," << count << "\n";
        }
    }
    
    file.close();
    statusBar()->showMessage(tr("Exported to %1").arg(fileName), 5000);
}

void MainWindow::on_actionExit_triggered()
{
    close();
}

void MainWindow::on_actionAbout_triggered()
{
    QMessageBox::about(this, tr("About Thermocouple Data Logger"),
        tr("<h2>K-Type Thermocouple Data Logger</h2>"
           "<p>Version 1.1</p>"
           "<p>A Qt-based application for logging temperature data from 6 channels of K-type thermocouples.</p>"
           "<p>Features:</p>"
           "<ul>"
           "<li>Real-time temperature monitoring</li>"
           "<li>Data logging to CSV files</li>"
           "<li>Interactive charts with Qt Charts</li>"
           "<li>Statistical analysis (min/max/avg)</li>"
           "<li>Alarm system with configurable thresholds</li>"
           "<li>Simulation mode for testing</li>"
           "</ul>"));
}

void MainWindow::on_actionShowGrid_triggered(bool checked)
{
    // Implement grid toggle
}

void MainWindow::on_actionAutoScale_triggered(bool checked)
{
    m_chart->setAutoScale(checked);
}
