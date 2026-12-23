#include "MeasuredAlgoWnd.h"
#include "SimPlot.h"

#include <QtWidgets>
#include <algorithm>
#include <cmath>

namespace
{

// BSS-DataStorage (same lookup as the simulator window): battery parameters
QString defaultBatteryDir()
{
    QStringList roots;
    const QString env = qEnvironmentVariable("BSS_DATA_STORAGE");
    if (!env.isEmpty()) roots << env;
    roots << QDir::homePath() + "/BSS-DataStorage";
    for (const QString &r : roots) {
        const QString dir = r + "/inputs/battery";
        if (QDir(dir).exists()) return QDir(dir).absolutePath();
    }
    return QString();
}

// Default execution period of an algorithm [bins of 10 ms], as in the
// BSS-DataStorage flags files (flags_<algo>.csv: P every N rows)
int defaultPeriodBins(const QString &name)
{
    const QString n = name.toLower();
    if (n == "adaptive") return 3;
    if (n == "k0")       return 100;
    if (n == "k2")       return 10000;
    return 1;
}

const QColor ALGO_COLORS[] = {
    QColor(31, 119, 180), QColor(255, 127, 14), QColor(44, 160, 44), QColor(214, 39, 40),
    QColor(148, 103, 189), QColor(140, 86, 75), QColor(227, 119, 194), QColor(23, 190, 207),
};
QColor algoColor(int i) { return ALGO_COLORS[i % (sizeof(ALGO_COLORS) / sizeof(ALGO_COLORS[0]))]; }

SimPlot *makePlot(QWidget *parent, const QString &title, const QString &yLabel)
{
    SimPlot *p = new SimPlot(400, 120, false, parent, true);
    p->setTitle(title);
    p->setYLabel(yLabel);
    p->setXLabel("[s]");
    p->setMinimumHeight(180);
    return p;
}

// Graph 0 always exists in SimPlot: it becomes the first series
void setSeries(SimPlot *plot, const QStringList &names, const QList<QColor> &colors)
{
    plot->clearAllGraphs();
    for (int i = 0; i < names.size(); i++) {
        if (i == 0) plot->setGraphLineStyle(0, Qt::SolidLine, colors[0], names[0]);
        else        plot->addLineGraph(colors[i], names[i]);
    }
}

enum algoColumn_e { ALGO_COL_NAME = 0, ALGO_COL_PERIOD, ALGO_COL_COUNT };
enum resultColumn_e { RES_COL_ALGO = 0, RES_COL_EXEC, RES_COL_FINAL, RES_COL_RMSE, RES_COL_MAX, RES_COL_COUNT };

} // namespace

/*******************************************************************************
 * Construction
 ******************************************************************************/
MeasuredAlgoWnd::MeasuredAlgoWnd(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Simulator - Algorithms on measured data");
    buildUi();
    fillAlgoTable();
    onSourceChanged();
    setRunning(false);
    connect(&runner, &MeasuredAlgoRunner::sigBins, this, &MeasuredAlgoWnd::onBins);
    resize(1300, 850);
}

MeasuredAlgoWnd::~MeasuredAlgoWnd()
{
    onStop();
}

void MeasuredAlgoWnd::setDeviceProvider(std::function<deviceList_t()> provider)
{
    deviceProvider = std::move(provider);
    onRefreshDevices();
}

void MeasuredAlgoWnd::buildUi()
{
    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);

    // ── Left: configuration ──────────────────────────────────────────────────
    QWidget *left = new QWidget(central);
    left->setMaximumWidth(420);
    QVBoxLayout *leftLayout = new QVBoxLayout(left);

    QGroupBox *sourceBox = new QGroupBox("Data source", left);
    QGridLayout *sg = new QGridLayout(sourceBox);
    fileRadio   = new QRadioButton("File (recording or dataset)", sourceBox);
    deviceRadio = new QRadioButton("Device (live)", sourceBox);
    fileRadio->setChecked(true);
    fileEdit       = new QLineEdit(sourceBox);
    fileEdit->setPlaceholderText("OpenEPT recording or dataset .csv");
    fileBrowseBtn  = new QPushButton("...", sourceBox);
    fileBrowseBtn->setFixedWidth(32);
    fileInfoLabel  = new QLabel(sourceBox);
    fileInfoLabel->setWordWrap(true);
    deviceCombo      = new QComboBox(sourceBox);
    deviceRefreshBtn = new QPushButton("Refresh", sourceBox);
    sg->addWidget(fileRadio,        0, 0, 1, 2);
    sg->addWidget(fileEdit,         1, 0);
    sg->addWidget(fileBrowseBtn,    1, 1);
    sg->addWidget(fileInfoLabel,    2, 0, 1, 2);
    sg->addWidget(deviceRadio,      3, 0, 1, 2);
    sg->addWidget(deviceCombo,      4, 0);
    sg->addWidget(deviceRefreshBtn, 4, 1);
    leftLayout->addWidget(sourceBox);

    QGroupBox *batBox = new QGroupBox("Battery and processing", left);
    QFormLayout *bf = new QFormLayout(batBox);
    QHBoxLayout *batRow = new QHBoxLayout();
    batteryEdit = new QLineEdit(defaultBatteryDir(), batBox);
    batteryEdit->setPlaceholderText("BSS-DataStorage/inputs/battery (empty = built-in)");
    batteryEdit->setToolTip("Folder with parameters.csv and ocv_poly_10.csv");
    QPushButton *batBrowse = new QPushButton("...", batBox);
    batBrowse->setFixedWidth(32);
    batRow->addWidget(batteryEdit);
    batRow->addWidget(batBrowse);
    bf->addRow("Battery folder", batRow);
    capacitySpin = new QDoubleSpinBox(batBox);
    capacitySpin->setRange(1, 1000000);
    capacitySpin->setDecimals(1);
    capacitySpin->setValue(457.0);
    capacitySpin->setSuffix(" mAh");
    bf->addRow("Capacity", capacitySpin);
    initialSocSpin = new QDoubleSpinBox(batBox);
    initialSocSpin->setRange(0, 100);
    initialSocSpin->setDecimals(2);
    initialSocSpin->setValue(100.0);
    initialSocSpin->setSuffix(" %");
    bf->addRow("Initial SoC", initialSocSpin);
    socFromRefCheck = new QCheckBox("Initial SoC from the file's reference SoC", batBox);
    socFromRefCheck->setChecked(true);
    bf->addRow(socFromRefCheck);
    binSpin = new QDoubleSpinBox(batBox);
    binSpin->setRange(0.1, 10000);
    binSpin->setDecimals(1);
    binSpin->setValue(10.0);
    binSpin->setSuffix(" ms");
    binSpin->setToolTip("Samples are averaged over one bin; the algorithm period is counted in bins");
    bf->addRow("Sample bin", binSpin);
    invertCurrentCheck = new QCheckBox("Invert current sign (algorithms expect > 0 = discharge)", batBox);
    bf->addRow(invertCurrentCheck);
    leftLayout->addWidget(batBox);

    QGroupBox *algoBox = new QGroupBox("Algorithms", left);
    QVBoxLayout *al = new QVBoxLayout(algoBox);
    algoTable = new QTableWidget(0, ALGO_COL_COUNT, algoBox);
    algoTable->setHorizontalHeaderLabels({"Algorithm", "Period [bins]"});
    algoTable->horizontalHeader()->setSectionResizeMode(ALGO_COL_NAME, QHeaderView::Stretch);
    algoTable->verticalHeader()->hide();
    al->addWidget(algoTable);
    leftLayout->addWidget(algoBox, 1);

    QHBoxLayout *btnRow = new QHBoxLayout();
    startBtn = new QPushButton("Start", left);
    stopBtn  = new QPushButton("Stop", left);
    saveBtn  = new QPushButton("Save results...", left);
    btnRow->addWidget(startBtn);
    btnRow->addWidget(stopBtn);
    btnRow->addWidget(saveBtn);
    leftLayout->addLayout(btnRow);
    statusLabel = new QLabel(left);
    statusLabel->setWordWrap(true);
    leftLayout->addWidget(statusLabel);

    // ── Right: plots and results ─────────────────────────────────────────────
    QSplitter *right = new QSplitter(Qt::Vertical, central);
    socPlot     = makePlot(right, "State of charge", "[%]");
    voltagePlot = makePlot(right, "Battery voltage (measured)", "[V]");
    currentPlot = makePlot(right, "Battery current (measured)", "[A]");
    resultsTable = new QTableWidget(0, RES_COL_COUNT, right);
    resultsTable->setHorizontalHeaderLabels({"Algorithm", "Executions", "Final SoC [%]",
                                             "RMSE [%]", "Max error [%]"});
    resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    resultsTable->verticalHeader()->hide();
    resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    right->addWidget(socPlot);
    right->addWidget(voltagePlot);
    right->addWidget(currentPlot);
    right->addWidget(resultsTable);
    right->setStretchFactor(0, 3);
    right->setStretchFactor(1, 2);
    right->setStretchFactor(2, 2);
    right->setStretchFactor(3, 1);

    mainLayout->addWidget(left);
    mainLayout->addWidget(right, 1);
    setCentralWidget(central);

    connect(fileRadio,        &QRadioButton::toggled, this, &MeasuredAlgoWnd::onSourceChanged);
    connect(fileBrowseBtn,    &QPushButton::clicked,  this, &MeasuredAlgoWnd::onBrowseFile);
    connect(batBrowse,        &QPushButton::clicked,  this, &MeasuredAlgoWnd::onBrowseBattery);
    connect(deviceRefreshBtn, &QPushButton::clicked,  this, &MeasuredAlgoWnd::onRefreshDevices);
    connect(startBtn,         &QPushButton::clicked,  this, &MeasuredAlgoWnd::onStart);
    connect(stopBtn,          &QPushButton::clicked,  this, &MeasuredAlgoWnd::onStop);
    connect(saveBtn,          &QPushButton::clicked,  this, &MeasuredAlgoWnd::onSaveResults);
}

void MeasuredAlgoWnd::fillAlgoTable()
{
    algoTable->setRowCount(AlgoRegistry::count());
    for (algoId_t id = 0; id < AlgoRegistry::count(); id++) {
        const QString name = AlgoRegistry::name(id);
        QTableWidgetItem *item = new QTableWidgetItem(name);
        item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        item->setCheckState(AlgoRegistry::isUserAlgo(id) ? Qt::Unchecked : Qt::Checked);
        item->setData(Qt::UserRole, id);
        algoTable->setItem(id, ALGO_COL_NAME, item);

        QSpinBox *period = new QSpinBox(algoTable);
        period->setRange(1, 1000000);
        period->setValue(defaultPeriodBins(name));
        period->setToolTip("The algorithm runs once every N bins");
        algoTable->setCellWidget(id, ALGO_COL_PERIOD, period);
    }
}

/*******************************************************************************
 * Source selection
 ******************************************************************************/
void MeasuredAlgoWnd::onSourceChanged()
{
    const bool file = fileRadio->isChecked();
    fileEdit->setEnabled(file && !running);
    fileBrowseBtn->setEnabled(file && !running);
    deviceCombo->setEnabled(!file && !running);
    deviceRefreshBtn->setEnabled(!file && !running);
    socFromRefCheck->setEnabled(file && !running);
}

void MeasuredAlgoWnd::onBrowseFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Measured data", fileEdit->text(),
                                                      "CSV / text (*.csv *.txt);;All files (*)");
    if (!path.isEmpty()) fileEdit->setText(path);
}

void MeasuredAlgoWnd::onBrowseBattery()
{
    const QString dir = QFileDialog::getExistingDirectory(this, "Battery parameters folder",
                                                          batteryEdit->text());
    if (!dir.isEmpty()) batteryEdit->setText(dir);
}

void MeasuredAlgoWnd::onRefreshDevices()
{
    const QString previous = deviceCombo->currentText();
    deviceCombo->clear();
    if (!deviceProvider) return;
    for (const auto &d : deviceProvider())
        deviceCombo->addItem(d.first, QVariant::fromValue(d.second));
    const int idx = deviceCombo->findText(previous);
    if (idx >= 0) deviceCombo->setCurrentIndex(idx);
    if (deviceCombo->count() == 0) deviceCombo->addItem("(no connected device)");
}

/*******************************************************************************
 * Run
 ******************************************************************************/
bool MeasuredAlgoWnd::configureRunner()
{
    MeasuredAlgoRunner::config_t cfg;
    for (int row = 0; row < algoTable->rowCount(); row++) {
        QTableWidgetItem *item = algoTable->item(row, ALGO_COL_NAME);
        if (!item || item->checkState() != Qt::Checked) continue;
        cfg.algos      << item->data(Qt::UserRole).toInt();
        cfg.periodBins << qobject_cast<QSpinBox *>(algoTable->cellWidget(row, ALGO_COL_PERIOD))->value();
    }
    const QString batDir = batteryEdit->text().trimmed();
    if (!batDir.isEmpty()) {
        cfg.parametersCsv = batDir + "/parameters.csv";
        cfg.ocvPolyCsv    = batDir + "/ocv_poly_10.csv";
    }
    cfg.capacityMah = capacitySpin->value();
    cfg.binMs       = binSpin->value();
    cfg.initialSoc  = initialSocSpin->value() / 100.0;
    if (fileRadio->isChecked() && socFromRefCheck->isChecked() && !fileData.socTruePct.isEmpty())
        cfg.initialSoc = fileData.socTruePct.first() / 100.0;

    QString error;
    if (!runner.configure(cfg, &error)) {
        statusLabel->setText("Error: " + error);
        return false;
    }
    return true;
}

void MeasuredAlgoWnd::resetPlots()
{
    QStringList names = runner.algoNames();
    QList<QColor> colors;
    for (int i = 0; i < names.size(); i++) colors << algoColor(i);
    const bool haveRef = fileRadio->isChecked() && !fileData.socTruePct.isEmpty();
    if (haveRef) { names << "Reference"; colors << Qt::black; }
    setSeries(socPlot, names, colors);
    setSeries(voltagePlot, {"V"}, {QColor(31, 119, 180)});
    setSeries(currentPlot, {"I"}, {QColor(214, 39, 40)});

    resT.clear(); resV.clear(); resI.clear(); resRef.clear();
    resSoc   = QVector<QVector<double>>(runner.algoNames().size());
    resLevel = QVector<QVector<int>>(runner.algoNames().size());
    resultsTable->setRowCount(0);
}

void MeasuredAlgoWnd::onStart()
{
    if (running) return;

    if (fileRadio->isChecked()) {
        QString info;
        fileData = measurementData_t{};
        if (!MeasurementFile::load(fileEdit->text().trimmed(), &fileData, &info)) {
            statusLabel->setText("Error: " + info);
            return;
        }
        fileInfoLabel->setText(QString("%1, %2 samples, %3 s%4%5")
                               .arg(fileData.format).arg(fileData.keysMs.size())
                               .arg((fileData.keysMs.last() - fileData.keysMs.first()) / 1000.0, 0, 'f', 1)
                               .arg(fileData.socTruePct.isEmpty() ? "" : ", with reference SoC")
                               .arg(info.isEmpty() ? "" : "\n" + info));
    }

    if (!configureRunner()) return;
    resetPlots();

    if (fileRadio->isChecked()) {
        runFile();
        return;
    }

    QObject *dev = deviceCombo->currentData().value<QObject *>();
    if (!dev) {
        statusLabel->setText("Error: no connected device. Add a device and press Refresh.");
        return;
    }
    const bool ok = connect(dev, SIGNAL(sigVoltageCurrentSamplesReceived(QVector<double>,QVector<double>,QVector<double>,QVector<double>)),
                            this, SLOT(onDeviceSamples(QVector<double>,QVector<double>,QVector<double>,QVector<double>)));
    if (!ok) {
        statusLabel->setText("Error: the selected device has no voltage/current sample signal");
        return;
    }
    liveDevice = dev;
    setRunning(true);
    statusLabel->setText(QString("Live: waiting for samples from %1 (start the acquisition in the device window)")
                         .arg(deviceCombo->currentText()));
}

void MeasuredAlgoWnd::runFile()
{
    setRunning(true);
    socPlot->setReplotActive(false);
    voltagePlot->setReplotActive(false);
    currentPlot->setReplotActive(false);

    const QVector<double> current = scaledCurrent(fileData.currentMa);
    const int total = fileData.keysMs.size();
    const int chunk = 50000;
    for (int k = 0; k < total && running; k += chunk) {
        const int n = std::min(chunk, total - k);
        runner.onVoltageCurrentSamples(fileData.voltageV.mid(k, n), current.mid(k, n),
                                       fileData.keysMs.mid(k, n), fileData.keysMs.mid(k, n));
        statusLabel->setText(QString("Processing %1 %").arg(100 * (k + n) / total));
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    runner.flush();

    // One full redraw at the end (much faster than appending per chunk)
    for (int a = 0; a < resSoc.size(); a++) socPlot->setGraphDataOnly(a, resSoc[a], resT);
    if (!resRef.isEmpty()) socPlot->setGraphDataOnly(resSoc.size(), resRef, resT);
    voltagePlot->setGraphDataOnly(0, resV, resT);
    currentPlot->setGraphDataOnly(0, resI, resT);
    for (SimPlot *p : {socPlot, voltagePlot, currentPlot}) {
        p->setReplotActive(true);
        p->replotOnly();
    }
    updateResultsTable();
    statusLabel->setText(QString("Done: %1 bins of %2 ms").arg(resT.size()).arg(binSpin->value()));
    setRunning(false);
}

void MeasuredAlgoWnd::onStop()
{
    if (liveDevice) {
        disconnect(liveDevice, nullptr, this, nullptr);
        liveDevice = nullptr;
        updateResultsTable();
        statusLabel->setText(QString("Stopped after %1 bins").arg(resT.size()));
    }
    setRunning(false);
}

void MeasuredAlgoWnd::setRunning(bool r)
{
    running = r;
    startBtn->setEnabled(!r);
    stopBtn->setEnabled(r);
    saveBtn->setEnabled(!r && !resT.isEmpty());
    fileRadio->setEnabled(!r);
    deviceRadio->setEnabled(!r);
    algoTable->setEnabled(!r);
    batteryEdit->setEnabled(!r);
    onSourceChanged();
}

QVector<double> MeasuredAlgoWnd::scaledCurrent(const QVector<double> &currentMa) const
{
    if (!invertCurrentCheck->isChecked()) return currentMa;
    QVector<double> out(currentMa.size());
    for (int i = 0; i < currentMa.size(); i++) out[i] = -currentMa[i];
    return out;
}

void MeasuredAlgoWnd::onDeviceSamples(QVector<double> voltage, QVector<double> current,
                                      QVector<double> voltageKeys, QVector<double> currentKeys)
{
    runner.onVoltageCurrentSamples(voltage, scaledCurrent(current), voltageKeys, currentKeys);
}

/*******************************************************************************
 * Results
 ******************************************************************************/
double MeasuredAlgoWnd::referenceAt(double timeS) const
{
    // Last file sample at or before the end of the bin
    const auto &keys = fileData.keysMs;
    auto it = std::upper_bound(keys.begin(), keys.end(), timeS * 1000.0 - 1e-6);
    int idx = int(it - keys.begin()) - 1;
    idx = std::clamp(idx, 0, int(fileData.socTruePct.size()) - 1);
    return fileData.socTruePct[idx];
}

void MeasuredAlgoWnd::onBins(QVector<double> timeS, QVector<double> voltageV, QVector<double> currentA,
                             QVector<QVector<double>> socPct, QVector<QVector<int>> level)
{
    const bool haveRef = fileRadio->isChecked() && !fileData.socTruePct.isEmpty();
    resT += timeS;
    resV += voltageV;
    resI += currentA;
    for (int a = 0; a < socPct.size() && a < resSoc.size(); a++) {
        resSoc[a]   += socPct[a];
        resLevel[a] += level[a];
    }
    if (haveRef)
        for (double t : timeS) resRef.append(referenceAt(t));

    if (!liveDevice) return;   // file: drawn once at the end

    for (int a = 0; a < socPct.size(); a++) socPlot->appendGraphDataOnly(a, socPct[a], timeS);
    voltagePlot->appendGraphDataOnly(0, voltageV, timeS);
    currentPlot->appendGraphDataOnly(0, currentA, timeS);
    socPlot->refreshLive();
    voltagePlot->refreshLive();
    currentPlot->refreshLive();
    statusLabel->setText(QString("Live: %1 s, %2 bins").arg(timeS.last(), 0, 'f', 1).arg(resT.size()));
    updateResultsTable();
}

void MeasuredAlgoWnd::updateResultsTable()
{
    const QStringList names = runner.algoNames();
    resultsTable->setRowCount(names.size());
    for (int a = 0; a < names.size() && a < resSoc.size(); a++) {
        QString rmse = "-", maxErr = "-";
        if (!resRef.isEmpty() && resRef.size() == resSoc[a].size()) {
            double s2 = 0.0, mx = 0.0;
            for (int k = 0; k < resRef.size(); k++) {
                const double e = resSoc[a][k] - resRef[k];
                s2 += e * e;
                mx  = std::max(mx, std::fabs(e));
            }
            rmse   = QString::number(std::sqrt(s2 / resRef.size()), 'f', 3);
            maxErr = QString::number(mx, 'f', 3);
        }
        const QString fin = resSoc[a].isEmpty() ? "-" : QString::number(resSoc[a].last(), 'f', 3);
        const QStringList cells = {names[a], QString::number(runner.executions(a)), fin, rmse, maxErr};
        for (int c = 0; c < RES_COL_COUNT; c++) {
            QTableWidgetItem *item = new QTableWidgetItem(cells[c]);
            if (c == RES_COL_ALGO) item->setForeground(algoColor(a));
            resultsTable->setItem(a, c, item);
        }
    }
}

void MeasuredAlgoWnd::onSaveResults()
{
    const QString path = QFileDialog::getSaveFileName(this, "Save results", "algo_results.csv",
                                                      "CSV (*.csv)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        statusLabel->setText("Error: cannot write " + path);
        return;
    }
    QTextStream out(&f);
    const QStringList names = runner.algoNames();
    out << "time_s,v_V,i_A";
    if (!resRef.isEmpty()) out << ",soc_ref_pct";
    for (const QString &n : names) out << ",soc_" << n << "_pct,level_" << n;
    out << "\n";
    for (int k = 0; k < resT.size(); k++) {
        out << QString::number(resT[k], 'f', 3) << ',' << QString::number(resV[k], 'f', 5) << ','
            << QString::number(resI[k], 'f', 6);
        if (!resRef.isEmpty()) out << ',' << QString::number(resRef[k], 'f', 4);
        for (int a = 0; a < resSoc.size(); a++)
            out << ',' << QString::number(resSoc[a][k], 'f', 4) << ',' << resLevel[a][k];
        out << "\n";
    }
    statusLabel->setText("Saved " + path);
}
