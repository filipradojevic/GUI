#ifndef MEASUREDALGOWND_H
#define MEASUREDALGOWND_H

#include <QMainWindow>
#include <QPointer>
#include <QPair>
#include <functional>
#include "Processing/Simulator/MeasuredAlgoRunner.h"
#include "Processing/Simulator/MeasurementFile.h"

class QRadioButton;
class QLineEdit;
class QComboBox;
class QDoubleSpinBox;
class QSpinBox;
class QCheckBox;
class QTableWidget;
class QPushButton;
class QLabel;
class SimPlot;

/*******************************************************************************
 * MeasuredAlgoWnd - SoC algorithms on measured voltage and current.
 *
 * Part of the Simulator section of the GUI. Two sources feed the same
 * MeasuredAlgoRunner:
 *   - File:   an OpenEPT recording or a BSS-DataStorage dataset (MeasurementFile)
 *   - Device: live samples of a connected OpenEPT device, taken from its
 *             sigVoltageCurrentSamplesReceived signal (the one DeviceWnd plots)
 *
 * The window does not know the Device class: the main window hands it a list of
 * (name, QObject*) pairs with setDeviceProvider(), and the signal is connected
 * by its signature. The Simulator section therefore builds without the device
 * code, and the device code does not change.
 ******************************************************************************/
class MeasuredAlgoWnd : public QMainWindow
{
    Q_OBJECT

public:
    typedef QList<QPair<QString, QObject *>> deviceList_t;

    explicit MeasuredAlgoWnd(QWidget *parent = nullptr);
    ~MeasuredAlgoWnd() override;

    void setDeviceProvider(std::function<deviceList_t()> provider);

private slots:
    void onSourceChanged();
    void onBrowseFile();
    void onBrowseBattery();
    void onRefreshDevices();
    void onStart();
    void onStop();
    void onSaveResults();
    void onDeviceSamples(QVector<double> voltage, QVector<double> current,
                         QVector<double> voltageKeys, QVector<double> currentKeys);
    void onBins(QVector<double> timeS, QVector<double> voltageV, QVector<double> currentA,
                QVector<QVector<double>> socPct, QVector<QVector<int>> level);

private:
    void buildUi();
    void fillAlgoTable();
    bool configureRunner();
    void resetPlots();
    void runFile();
    void updateResultsTable();
    void setRunning(bool running);
    double referenceAt(double timeS) const;
    QVector<double> scaledCurrent(const QVector<double> &currentMa) const;

    // ── Widgets ──────────────────────────────────────────────────────────────
    QRadioButton   *fileRadio;
    QRadioButton   *deviceRadio;
    QLineEdit      *fileEdit;
    QPushButton    *fileBrowseBtn;
    QLabel         *fileInfoLabel;
    QComboBox      *deviceCombo;
    QPushButton    *deviceRefreshBtn;
    QLineEdit      *batteryEdit;
    QDoubleSpinBox *capacitySpin;
    QDoubleSpinBox *initialSocSpin;
    QCheckBox      *socFromRefCheck;
    QDoubleSpinBox *binSpin;
    QCheckBox      *invertCurrentCheck;
    QTableWidget   *algoTable;
    QPushButton    *startBtn;
    QPushButton    *stopBtn;
    QPushButton    *saveBtn;
    QLabel         *statusLabel;
    QTableWidget   *resultsTable;
    SimPlot        *socPlot;
    SimPlot        *voltagePlot;
    SimPlot        *currentPlot;

    // ── State ────────────────────────────────────────────────────────────────
    MeasuredAlgoRunner             runner;
    std::function<deviceList_t()>  deviceProvider;
    QPointer<QObject>              liveDevice;     // connected device while running live
    measurementData_t              fileData;
    bool                           running = false;

    // Everything the runner produced since Start (for the results table and CSV)
    QVector<double>          resT, resV, resI, resRef;
    QVector<QVector<double>> resSoc;
    QVector<QVector<int>>    resLevel;
};

#endif // MEASUREDALGOWND_H
