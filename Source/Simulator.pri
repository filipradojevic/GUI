# ─────────────────────────────────────────────────────────────────────────────
# Simulator section of the OpenEPT GUI
#
# Battery Software Simulator (BSS, https://github.com/OpenEPT/BSS) and the SoC
# algorithm block on measured data. Everything the section needs is listed
# here; OpenEPT.pro only includes this file. Leave the include out (or build
# with CONFIG+=no_simulator) and the GUI builds exactly as before.
#
# Processing/Simulator and Windows/Simulator (except the files marked GUI-only
# below) are kept identical to the BSS repository, so they can be synced by
# copying them over.
# ─────────────────────────────────────────────────────────────────────────────

DEFINES += OPENEPT_SIMULATOR

# Algo (SoC estimation) is linked as a prebuilt static library; its only public
# header is libs/include/algo/openept_algo.h (opaque registry of algorithms).
# Updated by the OpenEPT/Algo CI, see libs/README_algo.md.
INCLUDEPATH += $$PWD/../libs/include/algo
DEPENDPATH  += $$PWD/../libs/include/algo
unix:!macx {
    LIBS           += $$PWD/../libs/linux/libalgo.a -lm
    PRE_TARGETDEPS += $$PWD/../libs/linux/libalgo.a
}
win32 {
    LIBS           += $$PWD/../libs/win/libalgo.a
    PRE_TARGETDEPS += $$PWD/../libs/win/libalgo.a
}

SOURCES += \
    $$PWD/Processing/Simulator/Algo.cpp \
    $$PWD/Processing/Simulator/AlgoRegistry.cpp \
    $$PWD/Processing/Simulator/UserAlgos/user_algos.c \
    $$PWD/Processing/Simulator/UserAlgos/example_cc.c \
    $$PWD/Processing/Simulator/BatteryCurrentGenerator.cpp \
    $$PWD/Processing/Simulator/BatteryModel.cpp \
    $$PWD/Processing/Simulator/NoiseGenerator.cpp \
    $$PWD/Processing/Simulator/PlatformCurrent.cpp \
    $$PWD/Processing/Simulator/SimulatorContainer.cpp \
    $$PWD/Processing/Simulator/SimulatorInputProcessing.cpp \
    $$PWD/Processing/Simulator/SocReference.cpp \
    $$PWD/Processing/Simulator/TimeTable.cpp \
    $$PWD/Processing/Simulator/VoltageEstimator.cpp \
    $$PWD/Windows/Simulator/SimulatorWindow.cpp \
    $$PWD/Windows/Simulator/DockTitleBar.cpp \
    $$PWD/Windows/Simulator/LogConsole.cpp \
    $$PWD/Windows/Simulator/SimPlot.cpp

HEADERS += \
    $$PWD/Processing/Simulator/Algo.h \
    $$PWD/Processing/Simulator/AlgoRegistry.h \
    $$PWD/Processing/Simulator/UserAlgos/user_algos.h \
    $$PWD/Processing/Simulator/BatteryCurrentGenerator.h \
    $$PWD/Processing/Simulator/BatteryModel.h \
    $$PWD/Processing/Simulator/NoiseGenerator.h \
    $$PWD/Processing/Simulator/PlatformCurrent.h \
    $$PWD/Processing/Simulator/SimulatorContainer.h \
    $$PWD/Processing/Simulator/SimulatorInputProcessing.h \
    $$PWD/Processing/Simulator/SimulatorTypes.h \
    $$PWD/Processing/Simulator/SocReference.h \
    $$PWD/Processing/Simulator/TimeTable.h \
    $$PWD/Processing/Simulator/VoltageEstimator.h \
    $$PWD/Windows/Simulator/SimulatorWindow.h \
    $$PWD/Windows/Simulator/DockTitleBar.h \
    $$PWD/Windows/Simulator/LogConsole.h \
    $$PWD/Windows/Simulator/SimPlot.h

# GUI-only: algorithm block on measured data (file or live device) and the menu
SOURCES += \
    $$PWD/Processing/Simulator/MeasurementFile.cpp \
    $$PWD/Processing/Simulator/MeasuredAlgoRunner.cpp \
    $$PWD/Windows/Simulator/MeasuredAlgoWnd.cpp \
    $$PWD/Windows/Simulator/SimulatorSection.cpp

HEADERS += \
    $$PWD/Processing/Simulator/MeasurementFile.h \
    $$PWD/Processing/Simulator/MeasuredAlgoRunner.h \
    $$PWD/Windows/Simulator/MeasuredAlgoWnd.h \
    $$PWD/Windows/Simulator/SimulatorSection.h

RESOURCES += $$PWD/simulator.qrc
