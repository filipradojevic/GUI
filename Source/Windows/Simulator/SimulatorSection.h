#ifndef SIMULATORSECTION_H
#define SIMULATORSECTION_H

#include <QObject>
#include <QPointer>
#include <functional>
#include "MeasuredAlgoWnd.h"

class QMainWindow;
class SimulatorWnd;

/*******************************************************************************
 * SimulatorSection - the Simulator part of the OpenEPT GUI.
 *
 * The simulator is not part of the device workflow, so it lives in its own
 * "Simulator" menu of the main window:
 *   - Battery simulator...                 the BSS simulator (simulated current,
 *                                          battery model, platform, algorithms)
 *   - Algorithms on measured data...       the same algorithm block fed with
 *                                          measured V/I, from a file or live
 *                                          from a connected device
 *
 * The main window creates one SimulatorSection and gives it a function that
 * lists the connected devices; nothing else in the GUI depends on it.
 * Built only when Simulator/Simulator.pri is included (OPENEPT_SIMULATOR).
 ******************************************************************************/
class SimulatorSection : public QObject
{
    Q_OBJECT

public:
    SimulatorSection(QMainWindow *mainWindow, std::function<MeasuredAlgoWnd::deviceList_t()> devices);
    ~SimulatorSection() override;

private slots:
    void onOpenSimulator();
    void onOpenMeasured();

private:
    std::function<MeasuredAlgoWnd::deviceList_t()> deviceProvider;
    QPointer<SimulatorWnd>    simulatorWnd;
    QPointer<MeasuredAlgoWnd> measuredWnd;
};

#endif // SIMULATORSECTION_H
