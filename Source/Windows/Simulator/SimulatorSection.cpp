#include "SimulatorSection.h"
#include "SimulatorWindow.h"

#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>

SimulatorSection::SimulatorSection(QMainWindow *mainWindow,
                                   std::function<MeasuredAlgoWnd::deviceList_t()> devices)
    : QObject(mainWindow)
    , deviceProvider(std::move(devices))
{
    // "Simulator" menu just before the last menu (About)
    QMenuBar *bar  = mainWindow->menuBar();
    QMenu    *menu = new QMenu("Simulator", bar);
    const QList<QAction *> menus = bar->actions();
    if (menus.isEmpty()) bar->addMenu(menu);
    else                 bar->insertMenu(menus.last(), menu);

    QAction *sim = menu->addAction("Battery simulator...");
    sim->setToolTip("Simulated current, battery model and SoC algorithms (BSS)");
    QAction *meas = menu->addAction("Algorithms on measured data...");
    meas->setToolTip("SoC algorithms on measured voltage/current: from a file or live from a device");

    connect(sim,  &QAction::triggered, this, &SimulatorSection::onOpenSimulator);
    connect(meas, &QAction::triggered, this, &SimulatorSection::onOpenMeasured);
}

SimulatorSection::~SimulatorSection()
{
    // Top-level windows (no parent): delete them with the section
    delete simulatorWnd;
    delete measuredWnd;
}

void SimulatorSection::onOpenSimulator()
{
    if (!simulatorWnd) simulatorWnd = new SimulatorWnd(nullptr);
    simulatorWnd->show();
    simulatorWnd->raise();
    simulatorWnd->activateWindow();
}

void SimulatorSection::onOpenMeasured()
{
    if (!measuredWnd) {
        measuredWnd = new MeasuredAlgoWnd(nullptr);
        measuredWnd->setDeviceProvider(deviceProvider);
    }
    measuredWnd->show();
    measuredWnd->raise();
    measuredWnd->activateWindow();
}
